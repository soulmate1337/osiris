# A · Welche Teile gehören zusammen?

MEASURED · 9.231 versionierte Pfade, davon Lib 4.874, Game 2.279, Servers 911, Client 618, Tools 386, WEB 121, Database 25, Rest 17. Die Quellcodeauswahl ergibt 1.968 Dateien mit 727.681 physischen Zeilen. Definition, Aufteilung und sämtliche Projektdateien im [Register](26_PROJECT_REGISTER.md). Die Größe von Lib allein überschätzt die eigene Engine deutlich.

## VERIFIED · Bau- und Laufzeitgrenzen

```mermaid
flowchart LR
  A[Client CMake] --> B[TClient]
  B --> C[EngineLib]
  B --> D[TComp]
  D --> C
  D --> F[TCML]
  C --> F
  B --> H[TChart]
  B --> I[HwidLib Windows]
  C --> J[SDL3 static]
  C --> K[TRenderBGFX]
  K --> L[bgfx bx bimg_decode]
  C --> M[TRenderD3D9 optional]
  B --> N[Game Daten]
  B --> O[Login und Map]
  P[Compose] --> O
  P --> Q[World Control Patch]
  O --> R[Data und Protocol]
  R --> S[SQL Server]
```

Pfeile bezeichnen Nutzung oder Auswahl, keine Startreihenfolge. `Client/CMakeLists.txt:15–59` und `C/CMakeLists.txt:263–320` wählen die statischen Eigenbibliotheken und GameConfig.cpp. `Lib/Own/TComp/TComp/CMakeLists.txt` bindet EngineLib, die Engine inkludiert wiederum TComp-Header. TChart liefert Daten, TCML die UI-Grammatik. HwidLib ist Windows-spezifisch. Der Client ist außerhalb von `osiris.slnx`. `Client/TClient.sln:6–23` benennt sechs Projekte, liefert über `E/Engine Lib.vcxproj:406` den separaten D3D9-Pfad. Keine eigene native DLL als ConfigurationType im erfassten XML. Externe DLLs und .NET-Assemblies davon getrennt behandeln.

- `osiris.slnx` umfasst 37 C#-Projekte mit Server-, Protocol-, Data- und Testprojekten, TBot, drei Port-Werkzeugen und drei Launcher-Projekten. `Tools/TLauncher.slnx:2–5` zieht zusätzlich TPatch.Protocol ein. `Game` enthält u. a. TClient.exe, 4Story.exe, TLauncher.Wpf.exe und Uninstall.exe. Vorhandensein belegt keine Nutzung.
- `docker-compose.yml:21–56,76,98,125,155` wählt SQL Server 2022, Importer und fünf .Net-Kontexte. `Database/restore.sql`, `Database/run-migrations.sh`, migrations und zwei BAK-Dateien sind Betriebsmittel. Keine Ausführung oder Inhaltsauswertung der Sicherungen. `Servers/TServer.sln:6–40` vereint sieben native Dienste einschließlich TBoWSvr und TBRSvr plus TNetLib und TProtocol. Separater 4SLogServer. Für den geprüften Compose-Pfad Referenzen, kein Beleg für ihre Abschaltung in fremden Installationen.
- `Lib/Own` enthält daneben TServerSystem, TachyonControl und die native Netzwerkfamilie. Keine Einbindung als Ziele im Client-CMake. `Tools/Happy`, `Tools/TCMLParser`, nativer Launcher und TBot sind gesonderte Hilfsprojekte. Port-Werkzeuge siehe [11 · Assets und Werkzeuge](11_ASSET_PIPELINE.md). `WEB/package.json:11–35` und `WEB/prisma/schema.prisma` belegen Vite/React und Prisma/MSSQL, außerhalb des Framepfads.
- `Lib/3rdParty` enthält laut VERSION-Dateien SDL 3.4.18 und bgfx.cmake v1.161.9510-579 mit lokalen Anpassungen, außerdem DirectX9 (June 2010), HShield, miniaudio, zlib, SimpleIni, LiberationFonts und stb_image_write. Verzeichnisinhalt allein ist kein Linknachweis. `E/TRenderShaders.h` und Bison/Lex-Ausgaben in TCML getrennt von editierbaren Quellen behandeln. `.gitattributes:1–5` markiert TClientCmd.tif und Character.TMH für LFS. Vor Viewer-Tests echte Nutzdaten prüfen.
- `scripts/build-all.ps1:69–114` und `scripts/build-client.ps1:47–82` nutzen MSBuild, `scripts/install-build-deps.ps1:72` kann installieren. Client/ enthält den davon getrennten CMake-Weg. `.vscode` und `.vsconfig` sind Entwicklerhilfen. Kein versioniertes AGENTS.md oder Directory.Build.props im Eigenbestand gefunden.

## Dokumentationsabgleich

`README.md:12` trifft auf die CMake-Voreinstellung zu. `INSTALLATION.md:96–179` nennt den Linux-Weg und Backendwahl, im Code vorhanden, Laufzeitparität offen. Die Aussagen in `CLAUDE.md:14–16,37,117` zu ausschließlich x86, v141, MFC und nativen Servern sind für diesen Stand überholt. Für Reproduktionen immer Ziel, Generator, Cache, Backend und Konfiguration nennen. Siehe [03 · Build und Plattformen](03_BUILD_AND_PLATFORM.md) und [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md).

[Übersicht und Pfadschlüssel](README.md)
