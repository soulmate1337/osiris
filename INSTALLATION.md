# 4Dev — Installation

Get 4Dev running on one Windows PC in **4 steps**: install the tools, get the files, start the
servers, build and launch the game.

- The **servers** all run in **Docker**, so you don't build them yourself.
- The **game client** is built on your machine: with Visual Studio on Windows, or with clang on Linux.

---

## Step 1 — Install the tools

| Tool | Why you need it |
|---|---|
| **Windows 10/11 (x64)** | Runs the servers (Docker) and the game client. The client also runs on Linux: see Step 4. |
| **[Docker Desktop](https://www.docker.com/products/docker-desktop/)** | Runs the database and every game server. |
| **[Git](https://git-scm.com/) + [Git LFS](https://git-lfs.com/)** | Downloads the project, including the big game files. |
| **Visual Studio 2022 or newer** (Community or Build Tools) with **Desktop development with C++** | Builds the game client. CMake and Ninja come with it. |

> Tip: from an **administrator** PowerShell, `scripts\install-build-deps.ps1` installs the Visual Studio
> part for you.

Everything else (DirectX SDK, SDL3, bgfx, zlib…) is already included in the repo.

---

## Step 2 — Get the files

```powershell
git clone git@github.com:Pi-Bouf/4ever-private.git
cd 4ever-private
git lfs install
git lfs pull
```

**Don't skip `git lfs pull`.** Without it, some game files are just tiny placeholders and the game
crashes as soon as it starts. To check, look at this file's size. It should be around **146 MB**, not
a few bytes:

```powershell
(Get-Item "Game\Data\Mesh\Character.TMH").Length
```

---

## Step 3 — Start the servers

1. **Choose a database password.** Copy **`.env.example`** to **`.env`** at the root of the project
   (next to `docker-compose.yml`) and set:

   ```
   SA_PASSWORD=YourStrong!Passw0rd
   ```

   SQL Server needs a strong password (8+ characters, with upper case, lower case, digits and symbols).
   This file is private, so never commit it.

2. **Set your IP address.** In the same `.env`, set `PUBLIC_IP` to:
   - `127.0.0.1` if you play on this same PC (the default), or
   - this PC's LAN IP (e.g. `192.168.1.20`) if other PCs on your network will connect, or
   - the server's public IP if players connect over the internet.

   It is written into the database on every start: after changing it, run `docker compose up -d`.

3. **Start everything:**

   ```powershell
   docker compose up -d --build
   ```

   The first start takes a few minutes. Docker creates the databases, sets them up, then starts the
   five game servers.

4. **Check that everything is up:**

   ```powershell
   docker compose ps
   ```

   `mssql-importer` should say **Exited (0)**. That's normal: it only runs once. All the other
   containers should say **Up**.

### What's running

| Server | Service | Port |
|---|---|---|
| Database (SQL Server 2022) | `mssql` | 11433 |
| Login (the game connects here first) | `loginsvr` | 4816 |
| World | `worldsvr` | 3816 |
| Map (the game world itself) | `mapsvr` | 5816 |
| Patch | `patchsvr` | 3716 |
| Control | `controlsvr` | 3615 |

---

## Step 4 — Build and launch the game

The game client runs on **Windows** and on **Linux**. Pick your section.

### Windows

1. **Build the client** (from the project root):

   ```powershell
   .\Client\build.ps1 -Deploy
   ```

   This builds the game and copies `TClient.exe` into the `Game\` folder.

2. **Launch it.** The game needs the server address and port:

   ```powershell
   cd Game
   .\TClient.exe 127.0.0.1 4816
   ```

   Windows asks for **administrator** permission. Accept it.

3. **Log in** with the test account: **`test`** / **`test123`** 🎉

> The window size is set in `Game\config.ini` (`ScreenX` / `ScreenY`, 1600×1200 by default).

### Linux

Tested on Ubuntu 24.04 (and in WSL). Debian 13 works the same way; on Debian 12, add the
[apt.llvm.org](https://apt.llvm.org/) repository first, since its own clang is too old.

1. **Install the build tools** (clang 18, CMake, Ninja and the SDL3 headers). This uses `sudo`:

   ```bash
   ./Client/build-linux.sh --deps
   ```

2. **Build the client:**

   ```bash
   ./Client/build-linux.sh
   ```

   The game is built in `~/build/tclient-linux/bin/TClient`. To use another clang version, prefix
   both commands with it, e.g. `LLVM=19 ./Client/build-linux.sh`.

3. **Launch it** from the `Game` folder, with a `config.ini` next to the binary:

   ```bash
   cp Game/config.ini ~/build/tclient-linux/bin/
   cd Game
   ~/build/tclient-linux/bin/TClient 127.0.0.1 4816
   ```

   Use the IP of the PC running the servers if it's another machine.

4. **Log in** with **`test`** / **`test123`** 🐧

> In WSL the game runs on your GPU through Windows, and picks the right settings by itself. It is
> slower than native Linux, and turning the camera with the mouse is limited.

### Choosing the renderer (`BGFXRenderer`)

The game draws through **bgfx**, which can talk to your graphics card in several ways. You choose
in `config.ini`, in the `[Settings]` section:

```ini
BGFXRenderer=Auto
```

| Value | What it uses |
|---|---|
| `Auto` (default) | The best one for your system. Keep this unless something looks wrong. |
| `D3D11` / `D3D12` | Direct3D (Windows only). |
| `Vulkan` | Vulkan (Windows and Linux). |
| `OpenGL` | OpenGL 4.3 or newer (Windows and Linux; used in WSL). |

If the value isn't available on your PC, the game falls back to `Auto`. For a quick test without
touching the file, set the `TCLIENT_RENDERER` environment variable to one of these values.

---

## Working in VS Code (instead of Visual Studio)

You don't need the Visual Studio IDE: the **Visual Studio Build Tools** (compiler only) and the
**.NET 10 SDK** are enough. From an administrator PowerShell:

```powershell
winget install --id Microsoft.DotNet.SDK.10 -e
winget install --id Microsoft.VisualStudio.BuildTools -e --override "--quiet --wait --norestart --config $PWD\.vsconfig --add Microsoft.VisualStudio.Workload.VCTools"
```

Then open the repo root in VS Code and install the recommended extensions it offers
(`.vscode/extensions.json`: C/C++, CMake Tools, C# Dev Kit…).

| I want to… | In VS Code |
|---|---|
| Build the client | `Ctrl+Shift+B` (task *Client: Build (msvc-x86)*, runs `Client\build.ps1`) |
| Build the client and copy it into `Game\` | Task *Client: Build + Deploy to Game (msvc-x86)* |
| Build all .NET servers, TBot and tools | Task *Servers: Build all (.NET, Debug)* (`osiris.slnx`) |
| Run the tests | Task *Servers: Test all (.NET)* or the Testing panel |
| Debug the client | Run and Debug → *Client: TClient (msvc-x86)* |
| Debug a server | Run and Debug → *Server: Login* / *World* / *Map*… or *All servers* (needs the database: task *Docker: Start database only*) |

CMake Tools also works directly with `Client/CMakePresets.json` (pick the `msvc-x86` preset in the
status bar); it enters the Visual Studio developer environment by itself.

---

## Running the servers on a Linux server (Easypanel)

The stack runs the same way on a Linux server with Docker, for example as an
[Easypanel](https://easypanel.io) **Compose** service. The server images build from the sources
alone: Git LFS is not needed on the server.

1. **Put the database baselines outside the checkout.** Easypanel replaces the checkout on each
   deploy, so copy `TGLOBAL_RAGEZONE.bak` and `TGAME_RAGEZONE.bak` to a folder of their own, e.g.:

   ```bash
   scp TGLOBAL_RAGEZONE.bak TGAME_RAGEZONE.bak user@server:/opt/osiris/backups/
   ```

2. **Create a Compose service** from this Git repository, with `docker-compose.yml` as the compose file.
3. **Set the environment** (Easypanel writes it to the service's `.env`):

   ```
   SA_PASSWORD=<a new strong password for this server>
   PUBLIC_IP=<the server's public IP>
   BACKUP_DIR=/opt/osiris/backups
   ```

4. **Deploy**, then open the game ports in the server's firewall (and the provider's, if it has one):
   **4816, 5816, 3716** (TCP: login, map, patch). They are plain TCP, not HTTP: no Easypanel domain is needed.
5. **Connect** from Windows: `TClient.exe <the server's IP> 4816`.

The database (11433), world (3816) and control (3615) ports only listen on the server itself, and every container restarts after a
reboot. Easypanel's own ports (80, 443, 3000) don't clash with the game.

---

## Everyday use

| I want to… | Command |
|---|---|
| Start the servers | `docker compose up -d` |
| Stop the servers | `docker compose down` |
| See a server's logs | `docker compose logs mapsvr` (or any service name) |
| Rebuild the servers after a code change | `docker compose up -d --build` |
| Reset the databases to a clean state | `docker compose down -v` then `docker compose up -d` |

> `down -v` **deletes all game data** (characters, items…) and rebuilds the databases from scratch.

---

## Something's wrong?

| Problem | Fix |
|---|---|
| The game crashes right at startup | The big files are missing. Run `git lfs pull` (Step 2). |
| The game opens then closes | Launch it with the address: `TClient.exe 127.0.0.1 4816`. |
| Login works but the game hangs or can't enter the world | `PUBLIC_IP` in `.env` is wrong (Step 3.2). Fix it, then `docker compose up -d`. |
| Servers don't start | Check the database setup: `docker compose logs mssql-importer`. Usually fixed by `docker compose down -v` and `docker compose up -d`. |
| Nothing works after a reboot | Docker Desktop isn't running, or the containers are stopped. Start Docker, then `docker compose up -d`. |
| Can't log in | Wait 1–2 minutes after `docker compose up`, since the servers load game data at boot. Check with `docker compose logs loginsvr`. |

---

Thanks Zemi, thanks Araz <3
