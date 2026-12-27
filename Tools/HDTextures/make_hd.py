"""Makes finer versions of the game's textures (Game/Data/HD/<ID in hex>.dds).

The game loads them in place of its own ones (CT3DTexture::LoadHD, 64 bit client). Its own files
stay as they are: deleting Data/HD, or HighResTextures=0 in GraphicsPoC.ini, brings them back.

    python make_hd.py SOURCE OUT --esrgan realesrgan-ncnn-vulkan.exe [--ids FILE] [--size 1024]

SOURCE holds the textures of the game as <ID in hex>.dds. What is in OUT already is left alone,
so it can be stopped and started again. Needs numpy, Pillow and Real-ESRGAN (ncnn, Vulkan):
https://github.com/xinntao/Real-ESRGAN/releases
"""
import argparse, os, shutil, struct, subprocess, sys, tempfile, time
from concurrent.futures import ProcessPoolExecutor

import numpy as np
from PIL import Image


def to565(c):
    q = np.rint(np.clip(c, 0, 255) * np.array([31, 63, 31]) / 255).astype(np.uint32)
    return (q[:, 0] << 11) | (q[:, 1] << 5) | q[:, 2]


def from565(v):
    r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
    return np.stack([(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)], 1).astype(np.float32)


def blocks(a):
    h, w = a.shape[:2]
    a = np.pad(a, ((0, -h % 4), (0, -w % 4)) + ((0, 0),) * (a.ndim - 2), mode="edge")
    h, w = a.shape[:2]
    a = a.reshape(h // 4, 4, w // 4, 4, -1).swapaxes(1, 2)
    return a.reshape(-1, 16, a.shape[-1])


def encode_color(rgb):
    """BC1: the two end colors on the main axis of each block, then fitted to what uses them."""
    p = blocks(rgb).astype(np.float32)
    mean = p.mean(1, keepdims=True)
    d = p - mean
    cov = np.einsum("nij,nik->njk", d, d)
    axis = np.ones((len(p), 3), np.float32)
    for _ in range(6):
        axis = np.einsum("njk,nk->nj", cov, axis)
        axis /= np.maximum(np.linalg.norm(axis, axis=1, keepdims=True), 1e-6)
    t = np.einsum("nij,nj->ni", d, axis)
    lo = mean[:, 0] + axis * t.min(1, keepdims=True)
    hi = mean[:, 0] + axis * t.max(1, keepdims=True)

    best = None
    for step in range(3):
        c0, c1 = to565(hi), to565(lo)
        swap = c0 < c1
        c0, c1 = np.where(swap, c1, c0), np.where(swap, c0, c1)
        e0, e1 = from565(c0), from565(c1)
        pal = np.stack([e0, e1, (2 * e0 + e1) / 3, (e0 + 2 * e1) / 3], 1)
        err = ((p[:, :, None] - pal[:, None]) ** 2).sum(3)
        idx = err.argmin(2)
        idx[c0 == c1] = 0
        total = np.take_along_axis(err, idx[..., None], 2)[..., 0].sum(1)
        if best is None:
            best = [total, c0, c1, idx]
        else:
            ok = total < best[0]
            best = [np.where(ok, total, best[0]), np.where(ok, c0, best[1]), np.where(ok, c1, best[2]), np.where(ok[:, None], idx, best[3])]
        if step == 2:
            break
        w = np.array([1, 0, 2 / 3, 1 / 3], np.float32)[idx]
        aa, bb, ab = (w * w).sum(1), ((1 - w) ** 2).sum(1), (w * (1 - w)).sum(1)
        ap, bp = np.einsum("ni,nij->nj", w, p), np.einsum("ni,nij->nj", 1 - w, p)
        det = aa * bb - ab * ab
        ok = np.abs(det) > 1e-3
        det = np.where(ok, det, 1)[:, None]
        hi = np.where(ok[:, None], (ap * bb[:, None] - bp * ab[:, None]) / det, e0)
        lo = np.where(ok[:, None], (bp * aa[:, None] - ap * ab[:, None]) / det, e1)

    _, c0, c1, idx = best
    bits = (idx.astype(np.uint32) << (2 * np.arange(16, dtype=np.uint32))).sum(1).astype(np.uint32)
    return np.stack([(c0 | (c1 << 16)).astype(np.uint32), bits], 1).astype("<u4")


def encode_alpha(alpha):
    """The alpha block of BC3, eight steps between the smallest and the largest."""
    p = blocks(alpha[..., None])[..., 0].astype(np.int32)
    a0, a1 = p.max(1), p.min(1)
    steps = np.stack([a0, a1] + [((7 - i) * a0 + i * a1) // 7 for i in range(1, 7)], 1)
    idx = np.abs(p[:, :, None] - steps[:, None]).argmin(2).astype(np.uint64)
    idx[a0 == a1] = 0
    v = a0.astype(np.uint64) | (a1.astype(np.uint64) << np.uint64(8))
    for i in range(16):
        v |= idx[:, i] << np.uint64(16 + 3 * i)
    return v.astype("<u8").view("<u4").reshape(-1, 2)


def write_dds(path, im):
    alpha = np.asarray(im)[..., 3]
    solid = alpha.min() >= 250
    levels = []
    size = im.size
    level = im
    while True:
        a = np.asarray(level)
        color = encode_color(a[..., :3])
        levels.append((color if solid else np.concatenate([encode_alpha(a[..., 3]), color], 1)).tobytes())
        if max(level.size) <= 4:
            break
        n = (max(1, level.width // 2), max(1, level.height // 2))
        rgb = level.convert("RGB").resize(n, Image.BOX)
        rgb.putalpha(level.getchannel("A").resize(n, Image.BOX))
        level = rgb
    pf = struct.pack("<II4sIIIII", 32, 4, b"DXT1" if solid else b"DXT5", 0, 0, 0, 0, 0)
    head = b"DDS " + struct.pack("<IIIIIII", 124, 0xA1007, size[1], size[0], len(levels[0]), 0, len(levels)) + b"\0" * 44 + pf + struct.pack("<IIIII", 0x401008, 0, 0, 0, 0)
    with open(path + ".part", "wb") as f:
        f.write(head + b"".join(levels))
    os.replace(path + ".part", path)


def load(path):
    im = Image.open(path)
    im.load()
    return im.convert("RGBA")


PAD = 16


def wrap(im):
    """The texture with a margin of its own other side, so that walls and ground still meet
    without a seam where they repeat."""
    a = np.asarray(im)
    y = np.arange(-PAD, im.height + PAD) % im.height
    x = np.arange(-PAD, im.width + PAD) % im.width
    return Image.fromarray(a[y][:, x], im.mode)


def finish(job):
    src, big, out, size = job
    try:
        o = load(src)
        f = min(4, max(1, size // max(o.size)))
        o = wrap(o)
        u = Image.open(big).convert("RGB")
        n = (o.width * f, o.height * f)
        u = u.resize(n, Image.LANCZOS)

        # The colors of the original, and a little of the grain the network takes for noise.
        a = np.asarray(o.convert("RGB")).astype(np.float32)
        diff = a - np.asarray(u.resize(o.size, Image.BOX)).astype(np.float32)
        small = (max(1, o.width // 8), max(1, o.height // 8))
        fix = np.empty((n[1], n[0], 3), np.float32)
        for c in range(3):
            d = Image.fromarray(diff[..., c])
            low = d.resize(small, Image.BOX).resize(n, Image.BICUBIC)
            fix[..., c] = 0.5 * np.asarray(low) + 0.5 * np.asarray(d.resize(n, Image.BICUBIC))
        rgb = np.clip(np.asarray(u).astype(np.float32) + fix, 0, 255)

        # The edge of what is cut out stays as sharp, seen in texels of the original.
        al = np.asarray(o.getchannel("A"))
        if al.min() >= 250:
            alpha = np.full((n[1], n[0]), 255, np.float32)
        else:
            alpha = np.asarray(Image.fromarray(al.astype(np.float32)).resize(n, Image.BICUBIC))
            if np.isin(al, (0, 255)).mean() > 0.97:
                alpha = (alpha - 127.5) * 2 + 127.5
            alpha = np.clip(alpha, 0, 255)
        rgba = np.dstack([rgb, alpha]).round().astype(np.uint8)[f * PAD : -f * PAD, f * PAD : -f * PAD]
        write_dds(out, Image.fromarray(rgba.copy(), "RGBA"))
        return None
    except Exception as e:
        return f"{src}: {e}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("source")
    ap.add_argument("out")
    ap.add_argument("--esrgan", required=True)
    ap.add_argument("--ids", help="only these, one ID in hex per line")
    ap.add_argument("--size", type=int, default=1024, help="longest side of the result")
    ap.add_argument("--batch", type=int, default=40)
    ap.add_argument("--workers", type=int, default=6)
    ap.add_argument("--jobs", default="1:1:2", help="threads of Real-ESRGAN; more is faster and slows the PC")
    a = ap.parse_args()

    os.makedirs(a.out, exist_ok=True)
    ids = open(a.ids).read().split() if a.ids else [f[:-4] for f in sorted(os.listdir(a.source)) if f.endswith(".dds")]
    todo = [i for i in ids if not os.path.exists(os.path.join(a.out, i + ".dds"))]
    print(len(todo), "to do", flush=True)
    bad = done = 0
    start = time.time()
    with ProcessPoolExecutor(a.workers) as pool:
        for at in range(0, len(todo), a.batch):
            work = tempfile.mkdtemp(prefix="hd_")
            try:
                os.mkdir(work + "/in")
                os.mkdir(work + "/out")
                jobs = []
                for i in todo[at : at + a.batch]:
                    src = os.path.join(a.source, i + ".dds")
                    try:
                        im = load(src)
                    except Exception as e:
                        print(src, e, flush=True)
                        bad += 1
                        continue
                    if max(im.size) * 2 > a.size or min(im.size) < 32:
                        continue
                    wrap(im.convert("RGB")).save(f"{work}/in/{i}.png", compress_level=1)
                    jobs.append((src, f"{work}/out/{i}.png", os.path.join(a.out, i + ".dds"), a.size))
                if not jobs:
                    continue
                models = os.path.join(os.path.dirname(os.path.abspath(a.esrgan)), "models")
                subprocess.run([a.esrgan, "-i", work + "/in", "-o", work + "/out", "-n", "realesrgan-x4plus", "-s", "4", "-m", models, "-j", a.jobs], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                for r in pool.map(finish, jobs):
                    if r:
                        print(r, flush=True)
                        bad += 1
                    else:
                        done += 1
            finally:
                shutil.rmtree(work, ignore_errors=True)
            print(f"{at + a.batch}/{len(todo)}  made {done}, failed {bad}, {time.time() - start:.0f} s", flush=True)


if __name__ == "__main__":
    main()
