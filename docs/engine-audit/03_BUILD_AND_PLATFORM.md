# B · Build und Plattform

## MEASURED · Vorliegender Stand

`build/msvc-x86/CMakeCache.txt` enthält Release, Ninja, cl, TCLIENT_NO_D3D9=OFF, BGFX_CONFIG_MULTITHREADED=OFF und **TCLIENT_DEPLOY_TO_GAME=ON**. `build/msvc-x86/CMakeFiles/4.3.1-msvc1/CMakeCXXCompiler.cmake:4–7,24` nennt 19.51.36260.0, Default C++14, X86. `build/msvc-x86/build.ninja:1375,8207` bestätigt bgfx-Limits sowie den Link mit D3D9. SHA-256 von `build/msvc-x86/bin/TClient.exe` und `Game/TClient.exe` identisch, `D02BA4E7C10B64FDE0E24F836B8C7749B3D38C596F24F609B375CF93A031F74A`. Dies belegt weder den Erstellungscommit noch Startfähigkeit. Ein direktes Bauen im alten Cache kann das Spiel überschreiben.

## VERIFIED · Rezepte

- `Client/build.ps1:9–39` nutzt vswhere, die passende x86/amd64-Entwicklerumgebung und ein Ninja-Preset, setzt Deployment ohne -Deploy explizit OFF. CMake ab 3.25. `Client/CMakePresets.json` enthält msvc-x86/x64, clang-x86/x64, clang-nod3d9-x64, linux-clang und vs-x86 (VS 18 2026). VS 2026 gilt für diesen Generator. `.vsconfig` wählt SDK 26100, ATL/MFC, CMake und LLVM. `C/TClient.vcxproj:1–75` nennt SDK 10.0.22621.0, v143, Win32/x64 und Debug, Release, Test Release. Die Skripte und Generatoren setzen also unterschiedliche Werkzeuge voraus.
- `Client/cmake/TClientCommon.cmake:13–46,52–108` wählt über Zeigergröße die Bibliotheken, _MBCS, TCLIENT_NO_MFC, /MT bzw. /MTd, /EHsc, /W3, /fp:precise, /Oy-, Release /O2 und Debug /Od /RTC1. UTF-8-Quellen, MSVC-Ausführungszeichensatz 949. `E/CMakeLists.txt:49–75` setzt TRenderBGFX auf C++20 und EngineLib auf NDEBUG, TCLIENT_BGFX und unter Windows /GS-. Debug bedeutet hier nicht automatisch aktive Assertions. `C/CMakeLists.txt:269,300–330` setzt NEW_IF, /DEBUG, /MAP, /OPT:REF, /OPT:NOICF, /LARGEADDRESSAWARE, x86 /SAFESEH:NO und Admin-Manifest. Cursor werden eingebettet, Fonts nach bin/Fonts kopiert. Kein genereller AVX-Schalter ersichtlich. `Client/CMakeLists.txt:30–35` schaltet ASTCENC_POPCNT ab. SIMD-Nutzen im Eigenpfad ungemessen.
- Statisch SDL3 (Video/Ereignisse), bgfx, bx, bimg_decode, EngineLib, TRenderBGFX, zlibstatic unter Windows. Betriebssystembibliotheken u. a. imm32, dbghelp, psapi, gdiplus, optional d3d9 und d3dx9. Game enthält dbghelp.dll und GdiPlus.dll. Exakte aufgelöste Laufzeitimporte UNKNOWN. `Client/build-shaderc.ps1:20–37` ist ein separater x64-Werkzeugbau, -Compile schreibt den Header neu. Siehe [06 · Shaderinventar und Funktionsmatrix](06_SHADER_AUDIT.md).
- `E/TAfx.h:1–12,365`, TString.h, TTypes.h und TTime.h bilden MFC-/ATL-Semantik selbst nach. `E/TSocket.h:42` verwendet unter Windows Winsock, `E/TThread.h:37–111,155` Standardbibliotheks-Threads und Locks. `E/TWindow.cpp:121–156,307` und `E/D3DSound.cpp:15–159` zeigen SDL und miniaudio. Keine aktive DirectInput- oder DirectSound-Erzeugung im geprüften Pfad gefunden. COM/WMI, RC, HWND, Dateizugriffe und Windows-Typen bleiben. Die vorhandenen ATL-Buildkomponenten belegen keine allgemeine ATL-Laufzeitpflicht.
- 36 Projekte net10.0, WPF net10.0-windows. `Servers/TMapSvr.Net/TMap.Server/TMap.Server.csproj:3–23` ist ein Worker mit win-x64/linux-x64, Hosting, Serilog, Data und Protocol. Der SDK- und Paketbestand wurde nicht restauriert.

## PROPOSED · Portierungsversuche in Personentagen

Vorstudien eines erfahrenen Entwicklers, keine Freigabeschätzungen. Jeweils getrennte Buildverzeichnisse.

Ziel|Ansatz und Beleg|Spanne|Abbruchkriterium
---|---|---:|---
Windows x64|msvc-x64 und clang-x64 mit TCLIENT_WARN_SHORTEN, CArchive, Pointer, DWORD, binäre Mesh-/Paketlayouts mit x86 vergleichen|8–25|abweichende IDs, Pose oder Dateioffsets
C++20, danach 23|ein Ziel je Schritt, TCML-Generatoren und _HAS_AUTO_PTR_ETC in TComp beachten|12–35 plus 5–15|ABI- oder Zeichensatzabweichung
Bestehende bgfx-APIs|gleiche Szene und Shaderbindung je Treiber, `E/TRenderBGFX.cpp:1990–2020`|4–12|fehlender Variantensatz oder falsches Tiefenbild
Linux x64|`Client/build-linux.sh:27–40`, clang/libc++, lld, ZLIB, X11/Wayland, `E/Linux/TWinCompat.h:1144`, Großschreibung, Timer, IME und Text prüfen|10–35|Loader-, Eingabe- oder Netzparität fehlt
macOS und Metal|eigener Generator, native Fensterübergabe und Shaderprofil, Plattformshim, Frameworks, Retina, Dateisystem und Audio validieren|45–110|kein korrekter Viewer-Frame nach erster Portierungsstufe

Linux hat einen eigenen Buildpfad. Die Nicht-Windows-Optionen in TClientCommon.cmake:109–132 und die Shaderauswahl setzen für macOS zusätzliche Arbeit voraus. Kein Build, Deployment oder Plattformtest in Phase 0. Sichere spätere Isolation in [25 · Erster Implementierungsauftrag](25_FIRST_IMPLEMENTATION_PROMPT.md).

### Gegenprüfung der Buildwege

MEASURED · Beide PE-Dateien haben 8.298.496 Bytes, Machine 0x014C, Characteristics 0x0122 (x86 mit LARGE_ADDRESS_AWARE). Die vorkompilierten D3D9-, D3DX9- und zlib-Bibliotheken existieren für x86 und x64. `E/TachyonRes.cpp:1290,1942,1952,2254–2273` nutzt vier Byte breite IDs vorübergehend in Pointerfeldern. Die Auflösung und Initialisierung der oberen Bytes auf x64 prüfen, kein belegter Adressverlust.

VERIFIED · `E/Engine Lib.vcxproj:385–406` führt TWindow.cpp und TRenderD3D9.cpp, die neuere Quellliste aus CMake enthält zusätzlich TFile.cpp, TTextRaster.cpp und TRenderBGFX.cpp. `E/TachyonApp.cpp:133` ruft SetRenderDeviceBGFXType auf, dessen Definition im Eigenbestand nur in `E/TRenderBGFX.cpp:4413` gefunden wurde. INFERRED · Linkrisiko des alten Projekts. `C/TClient.vcxproj:121` zielt zudem auf Game. MSBuild nicht als geprüften Ersatz verwenden. `E/TSocket.h:57–90` hat einen BSD-Zweig. `E/Linux/TWinCompat.h:1513–1538` enthält Ersatzwerte. Plattformparität auch bei Tastatur, Schrift und Ressourcenzugriff testen.

[Übersicht und Pfadschlüssel](README.md)
