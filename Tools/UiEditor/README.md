# UiEditor

Web editor for the compiled client UI, `Game/TClientCmd.tif` (**v2 format only**; convert old v1 files with
`Tools/TifDedupe` first).

```sh
npm install
npm run sprites     # once (and whenever Game/Data/Img changes): bakes the UI sprite pool into public/sprites/
npm run dev         # http://localhost:5173
npm run roundtrip   # parse + rewrite the .tif, must be byte-identical
```

- The dev server reads and **saves `Game/TClientCmd.tif` in place** (`GAME_DIR` overrides the Game folder).
  It is tracked in git (LFS), so `git restore Game/TClientCmd.tif` undoes a save.
- Names come from `Client/History Files/TClientID.h` (`ID_FRAME_*`, `ID_CTRLINST_*`).
- `?frame=<id>` opens a frame directly.
- Editing: click to select, drag to move, corner handle to resize, arrows nudge (Shift = 10px),
  Ctrl+Z / Ctrl+Y, Ctrl+S saves. The properties panel edits layout, images, text/tooltip (CP949), fonts,
  align/display flags, style, colour, sound and the 11 command (menu) ids.
- Nodes inside **shared image lists** (v2 dedupe) are read-only: one list is reused by many slots.
- An image list draws only its first child, as the game shows one at a time.

| Path | What |
|------|------|
| `src/tif/tif.ts` | v2 reader/writer (mirrors `TCMLParser::Load`) |
| `src/tif/cp949.ts` | CP949 encode/decode |
| `scripts/extract-sprites.ts` | `TClientI.IDX` + `*Img.TIM` + `*Src.TIS` → PNG pages + `sprites.json` |
| `vite.config.ts` | `/api/tif` (GET/PUT) and `/api/ids` |

## Easypanel

The [hosted editor](https://web-services-osiris-uieditor.ljvlqh.easypanel.host/) runs as
`web_services / osiris_uieditor`. Sign in as `osiris` with the app's `UIEDITOR_PASSWORD`
from **Environment**. The production server requires authentication for all routes.

The app uses a Dockerfile build from an uploaded ZIP, HTTPS to container port 8080,
and one replica with the persistent volume `ui-data` mounted at `/data`.
The first launch copies the bundled UI into the empty volume. Ctrl+S updates
`/data/TClientCmd.tif` for all users. Redeploying preserves edits. To retrieve
the current file, open [the TIF endpoint](https://web-services-osiris-uieditor.ljvlqh.easypanel.host/api/tif)
while signed in. Changes do not sync to Git or the local game.

To update the upload, run these commands from `Tools/UiEditor` on Windows with Node 24+
and the game data available, then upload `uieditor.zip` in the app's **Source** section and deploy.

```powershell
npm ci
npm run sprites
npm run seed
npm run build
tar.exe -a -cf uieditor.zip Dockerfile .dockerignore package.json package-lock.json tsconfig.json vite.config.ts index.html server.ts scripts src public/sprites seed
```
