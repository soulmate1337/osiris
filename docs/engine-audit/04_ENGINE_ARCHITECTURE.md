# C · Vom Prozesseinstieg zum Frame

## VERIFIED · Verantwortlichkeiten

```mermaid
flowchart TD
  A[CTClientApp und CTachyonApp] --> B[CTClientWnd]
  B --> C[CTClientGame]
  B --> D[CTClientNET und TComp]
  A --> E[CTachyonSession PollAll]
  E --> B
  A --> F[Ladebefehle und Event]
  F --> G[CTClientWnd LoadThread]
  G --> H[CTachyonRes und CTChart]
  G --> B
  C --> I[CTClientMAP und Objektlisten]
  C --> J[Figuren und SFX]
  H --> I
  H --> J
  I --> K[CD3DDevice]
  J --> K
  D --> K
  K --> L[TRenderBGFX oder TRenderD3D9]
  B --> M[CTWindow und SDL3]
```

1. `C/TClient.cpp:139–173` führt _tWinMain bzw. main in `E/TachyonApp.cpp:41–71` CTachyonApp::Main. Globales App-Objekt, CTWindow::InitPlatform, virtuelles InitInstance, dann Run oder bei Fehler ExitInstance und QuitPlatform. SDL_INIT_VIDEO und Eingabe in `E/TWindow.cpp:121–134`.
2. `C/TClient.cpp:274–398` lädt Sprachdaten, unter Windows COM, initialisiert die Session-Map und g_Config, erzeugt CTClientWnd, liest das Profil, startet Prefetch und ruft Create und InitDevices. `E/TachyonWnd.cpp:60–74` reicht an `E/TWindow.cpp:297–307` durch. `E/TachyonWnd.cpp:122–164` richtet Gerät, Licht, Material, Fonts, Eingabe, globale Mesh-Puffer, Medien, Ressourcen-Gerätezeiger und SFX ein. Gerätewahl in [05 · Renderpipeline](05_RENDERING_PIPELINE.md).
3. `C/TClient.cpp:511–528,716–743` startet einen Lade-Thread, stellt TLOADCMD_RES ein und signalisiert m_vLoadEvent. `C/TClientWnd.cpp:6866–6924` nimmt unter m_cs Befehle aus m_qTLOADCMD, entsperrt vor ProcLoadCMD, wartet bei leerer Queue. InitResource lädt die Gruppe TClient, aktiviert das Fenster und stellt GM_START_4STORY ein. TLOADCMD_OBJ führt in die Spielwelt. `C/TClientWnd.cpp:1508,4136–4184` bindet Engine-Ressourcen und liest die Tabellen. `E/TachyonSession.cpp:46–56` initialisiert nur das Register. Verbindungsaufbau separat über Start ab 215, Rückmeldung `C/TClientWnd.cpp:268`.
4. `C/TClient.cpp:1202–1345` CTClientApp::Run ruft MainProc, bearbeitet Geräte-Reset und endet über ExitInstance. `E/TachyonSession.cpp:56–151` PollAll kopiert Socket-IDs vor verändernden Callbacks und begrenzt Lesevorgänge pro Poll. Netzwerk und SDL kommen im Hauptthread an. Inaktivität führt zu WaitEvent, Film und Fensterzustand beeinflussen Render. Nach dem Zweig laufen OnCommand und Entfernen der vordersten Einträge. Keine unabhängige Simulationsschleife nachgewiesen.
5. `C/TClientWnd.cpp:4617–4679` OnDestroy hat einen frühen Abbruchpfad und einen normalen Weg mit ReleaseGame, ExitLoadThread, statischen Texturen, SFX und Cursor. `C/TClient.cpp:729–743` signalisiert und joint. `E/TachyonWnd.cpp:92–110` löscht MainFrame, globale Puffer und Fonts vor ReleaseDevice. `C/TClient.cpp:572–666` räumt u. a. bei m_bLoaded die Sessions auf. Abbruch während Ladens separat testen.

## VERIFIED · Hauptzweig im Spiel

```mermaid
flowchart TD
  A[Run und MainProc] --> B[PollAll]
  B --> C{SDL Ereignis anstehend und Zeitbudget frei}
  C -->|ja| D[Verarbeiten oder Beenden]
  C -->|nein| E{Aktiv und kein Film}
  E -->|nein| F[Warten oder aussetzen]
  E -->|ja| G[CTClientWnd Render und Tickdelta]
  G --> H[Clear und BeginScene]
  H --> I[Hauptframe Render im Spiel CTClientGame]
  I --> J[UI Timer und Kartenvisibilität]
  J --> K{Restzeit vorhanden}
  K -->|ja| L[CalcSCENE bis 200 ms]
  L --> K
  K -->|nein| M[SFX Kamera Objektsicht]
  M --> N[Welt Figuren Effekte UI]
  N --> O[Optionale Anzeigen und EndScene]
  O --> P[Present falls sichtbar und kein Reset]
  P --> Q[Befehle und Reset]
  D --> Q
  F --> Q
  Q --> A
```

`C/TClientWnd.cpp:839–977,5681–5684` ermittelt GetTickCount minus App-Start, setzt ggf. die Vorzeit zurück und begrenzt das Hauptframe-Delta auf 1.000 ms. `C/TClientGame.cpp:1390–1464` zerlegt nur CalcSCENE in Schritte von höchstens 200 ms mit variablem Rest (`C/TClientType.h:420,446`). SFX, Kamera und viele Timer bekommen das ganze Delta. `C/TClientGame.cpp:925–1210` aktualisiert darin Steuerung, Kollision, Höhen und Figuren. Dadurch können eine Pause und mehrere kurze Frames andere Rundung und Ereignisverteilung ergeben. Die UI-Hierarchie wählt auch Login/Ladeframes, dort gilt die Spielsequenz nicht.

## INFERRED · sichere Trennung

CTClientGame besitzt Beziehungen zu UI, Kamera, Session, Entitätslisten und CTClientMAP. CTachyonRes::m_pDEVICE, statische Medien, SFX-Register, die globale App und die wiederverwendeten Animationspuffer erschweren parallele Berechnung. `E/TThread.h:37–155` bietet rekursive Sperren, Events und std::thread, `Client/CMakeLists.txt:25–29` deaktiviert den separaten bgfx-Renderthread. Weder Sperrfreiheit noch eine konkrete Race Condition sind belegt. Zuerst Befehlsübergaben, Wartezeiten und Objektgenerationen bei Reset protokollieren.

PROPOSED · Erst Leseansicht pro Frame nach dem bisherigen Tick erzeugen. Marker, Netzversand, Picking und Objektbesitz im bisherigen Thread belassen. Nur daraus abgeleitete sichtbare Posen und Drawdaten als unveränderliche Kopien weiterreichen. Erst nach Replay-Gleichheit Jobgrenzen öffnen. Siehe [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md), [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md), [14 · Performance und Speicher](14_PERFORMANCE_ANALYSIS.md).

### Präzisierung der Threadgrenzen · VERIFIED

`C/TClient.cpp:1265,1324–1343` hält m_cs um MainProc einschließlich Polling und regulärem Rendern mit Freigabe für Wartezustände. `E/TachyonRes.cpp:98–302,307–410` erlaubt Present aus RenderBACK im Loader und nutzt zwei weitere Leser für Prefetch mit Stop und Join. Der Präsentationspfad ist damit auch für Ladebilder relevant. `C/TClientMAP.cpp:956–970,4761–4819` erlaubt einen erzwungenen Join und Neustart sowie Übergaben unter Sperre. `C/TClientWnd.cpp:5776–5785` wartet beim Reset auf ein Event. `E/TThread.h:131–190` trennt noch laufende Threads im Destruktor ab, IsRunning prüft joinable. Lebenszeit daher nur bei nachgewiesenem Join voraussetzen. `E/TachyonSession.cpp:160–197` liefert fertige Pakete synchron an OnSessionMsg. Lock-Wartezeit, Ladebild-Presents und normale Weltframes separat auswerten.

[Übersicht und Pfadschlüssel](README.md)
