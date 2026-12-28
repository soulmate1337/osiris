import { timingSafeEqual } from 'node:crypto';
import fs from 'node:fs';
import { createServer } from 'node:http';
import path from 'node:path';
import { parseTif } from './src/tif/tif.ts';

const password = process.env.UIEDITOR_PASSWORD;
if (!password || !process.env.GAME_DIR) throw new Error('Set UIEDITOR_PASSWORD and GAME_DIR');
const auth = Buffer.from('Basic ' + Buffer.from('osiris:' + password).toString('base64'));
const tif = path.resolve(process.env.GAME_DIR, 'TClientCmd.tif');
if (!fs.existsSync(tif)) fs.copyFileSync('seed/TClientCmd.tif', tif, fs.constants.COPYFILE_EXCL);
parseTif(new Uint8Array(fs.readFileSync(tif)));

const types: Record<string, string> = {
  '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.css': 'text/css',
  '.json': 'application/json', '.png': 'image/png', '.txt': 'text/plain; charset=utf-8',
};
const files = new Map([['/', 'dist/index.html'], ['/api/ids', 'seed/ids.txt'], ['/api/tif', tif]]);
for (const name of fs.readdirSync('dist', { recursive: true, encoding: 'utf8' })) {
  if (Object.hasOwn(types, path.extname(name))) files.set('/' + name.replaceAll('\\', '/'), path.join('dist', name));
}

createServer(async (req, res) => {
  res.setHeader('Cache-Control', 'private, no-cache');
  res.setHeader('X-Content-Type-Options', 'nosniff');
  res.setHeader('X-Frame-Options', 'DENY');
  const provided = Buffer.from(req.headers.authorization ?? '');
  if (provided.length !== auth.length || !timingSafeEqual(auth, provided)) {
    res.writeHead(401, { 'WWW-Authenticate': 'Basic realm="Osiris UI Editor"' }).end();
    return;
  }
  const route = req.url?.split('?')[0] ?? '';
  const file = files.get(route);
  if (!file) return res.writeHead(404).end();
  if (req.method === 'GET' || req.method === 'HEAD') {
    const stream = fs.createReadStream(file);
    stream.on('error', () => res.headersSent ? res.destroy() : res.writeHead(500).end());
    res.setHeader('Content-Type', types[path.extname(file)] ?? 'application/octet-stream');
    stream.pipe(res);
    return;
  }
  if (req.method !== 'PUT' || route !== '/api/tif') return res.writeHead(405).end();
  try {
    const chunks: Buffer[] = [];
    let size = 0;
    for await (const chunk of req) {
      size += chunk.length;
      if (size > 16 * 1024 * 1024) return res.writeHead(413).end('File too large');
      chunks.push(chunk);
    }
    const body = Buffer.concat(chunks);
    try {
      const doc = parseTif(new Uint8Array(body));
      if (!doc.frames.length) throw new Error('Missing frames');
    } catch {
      return res.writeHead(400).end('Invalid v2 UI file');
    }
    // Replace the file atomically so concurrent readers always get a complete document.
    fs.writeFileSync(tif + '.tmp', body, { flush: true });
    fs.renameSync(tif + '.tmp', tif);
    res.writeHead(200, { 'Content-Type': 'application/json' }).end(JSON.stringify({ path: tif, bytes: size }));
  } catch (error) {
    console.error(error);
    res.writeHead(500).end('Could not save UI file');
  }
}).listen(8080);
