# D · Renderpfad und Zustandsmodell

**VERIFIED · Forward-Rendering mit shaderbasierter Fixed-Function-Emulation.** Die Engine zeichnet sichtbare Geometrie unmittelbar mit Zuständen, Material und Licht. bgfx erhält sequenzielle Draws. Im untersuchten Weltpfad fehlen ein Geometriepuffer mit später Lichtauflösung und eine kachel- oder clusterbasierte Lichtliste. Es gibt echte Modernisierungen bei Ressourcen, Caches und Plattformen. Die öffentliche Schnittstelle orientiert sich weiterhin an D3D9.

## Gerät und Präsentation

- `E/TachyonApp.cpp:126–164` wählt Renderer=BGFX und BGFXRenderer=Auto als Standard. `E/D3DDevice.cpp:180–195,409–568` unterscheidet SDK-freien Betrieb mit Ersatz-Caps, D3D9-Geräteinformationen unter Windows und den eigentlichen Renderer. Ohne TCLIENT_BGFX wird die Wahl auf D3D9 gesetzt. Im CMake-bgfx-Zweig erzeugt CreateRenderDeviceBGFX das Gerät und deaktiviert die alten Shader. `E/TRenderDevice.h` ist die gemeinsame Grenze. Ein D3D-Bezeichner im Client beweist keinen D3D9-Draw.
- In diesem Kapitel steht **R** für `E/TRenderBGFX.cpp`. R:1926–2020 übernimmt Fensterhandle (Windows, Wayland oder X11), BackBufferWidth/Height und Callback. ChooseRenderer priorisiert TCLIENT_RENDERER, dann BGFXRenderer, prüft D3D11, D3D12, Vulkan, OpenGL gegen getSupportedRenderers und überlässt die Auswahl sonst bgfx. WSL-Auto kann GL bevorzugen. `Game/config.ini:8–13` fordert lokal 1600 × 1200 im Fenster und IMMEDIATE an, keine Renderer-Schlüssel gefunden. **UNKNOWN** · effektive API, Größe, Monitor, HDR-Modus und Treiber. Zur Kontrolle R:2097 getRendererName und einen Capture verwenden.
- R:2075–2089,2867 Reset aktualisiert Swapchain und Zustände. MAXANISOTROPY und VSync außer bei IMMEDIATE, kein MSAA-Flag dort. R:588,839,1273,2246 Farbe BGRA8, D24S8 als Write-only-Tiefe für diesen Zielpfad, Framebuffer aus Handles, nur RT0. `C/TClientWnd.cpp:906–946` erzeugt u. a. Minimap- und RSCS-Ziele bedarfsweise. Sampling der Tiefe für AO oder Soft Particles benötigt eigene Unterstützung.
- R:3245–3300 öffnet bei Ziel-, Rechteck- oder Clear-Bedarf dynamische Sequential-Views. Y-Flip bei originBottomLeft und Texturziel. Start 0, MAX_VIEWS 256, bei Index 255 keine weitere Erhöhung. Keine festen IDs für Terrain oder UI. INFERRED · Wiederverwendung des letzten Slots kann Zustände vermischen. Zuerst Überlaufversuche zählen.
- R:2094–2124 schreibt Debugtext, touch(0), GL-Kontext, bgfx::frame, UpdatePerf, FlushDestroy, dann Zählerreset. R:397–445,2027–2064 sammelt Freigaben generationsbezogen und zerstört Programme, Shader und Uniforms vor shutdown. Lastspitzen beim Zonenwechsel messen.

## Reihenfolge im Weltframe

```mermaid
flowchart TD
  A[Clear und BeginScene] --> B[Szene und optionaler Ghost Pfad]
  B --> C[Sky und Farimage]
  C --> D[Nebel Silhouetten und BSP]
  D --> E[Terrain bei sichtbarem Außenraum]
  E --> F[BSP Listen und Weltliste]
  F --> G[Billboards Pfeile Pointer]
  G --> H[Wasser Lava Slash]
  H --> I[SFX und Nebel aus]
  I --> J[Namen Zahlen Flash Szene]
  J --> K[TFrame und Drag]
  K --> L[FPS oder Ladetext und EndScene]
  L --> M[Present und bgfx frame]
```

`C/TClientGame.cpp:1482–1649` bestimmt die Aufrufreihenfolge. `C/TClientWnd.cpp:948–977` rahmt sie ein. Bedingungen wie Außenraum, Ziel, Ghost, UI-Sichtbarkeit und Reset können Schritte auslassen. Programme unten folgen der Layout-/Stage-Auswahl in [06 · Shaderinventar und Funktionsmatrix](06_SHADER_AUDIT.md). Ohne Draw-Capture ist die konkrete Programmkombination eines Assets offen.

Kategorie|Quelle und Funktion|Material, Zustand und Programmfamilie|Risiko und nächster Schritt
---|---|---|---
Himmel|`C/TClientGame.cpp:1499–1509,24103` CalcTSKY|Sky und Farimage, unbeleuchtete Objektstufen vor Weltnebel|Übergang zeichnet beide Sätze, Farbbänder prüfen
Bauten und Innenräume|RenderBSP, `E/TachyonBSPMAP.cpp:30–121,141–216`|Basis und Lightmap über Stages, BSP-Sichtmenge|Wechsel je Gruppe, nur opake Gruppen sortieren
Terrain|`E/TachyonHUGEMAP.cpp:569–843` Render|Positions-/Farb-/UV-Layout, Modulate, Alpha und Depth Bias, optionale Schattenauflage|Übergangsdurchläufe zählen, [10 · Terrain und Welt](10_TERRAIN_AND_WORLD.md)
Statische Objekte, Bäume und Gras|`C/TClientMAP.cpp:3484,4040`, `C/TClientGame.cpp:2605–2625` RenderTOBJ|Objektmaterial, Z und Alpha nach Daten. Separater Vegetationspass unbelegt|Assettypen klassifizieren, gleiche opake Meshes zusammenfassen
Spieler, Monster, NPC|`C/TClientGame.cpp:2718–2795`, `C/TClientObjBase.cpp:6566`, `E/TachyonObject.cpp:1675–2058`|Beleuchtetes Objekt, bis zwei Materialtexturen, XYZ oder B4, ggf. Highlight|Hauptfigur am Listenende, Zahl der Aufrufe je Sichtliste prüfen
Waffen und Ausrüstung|`E/TachyonObject.cpp:2058–2066` Render|rekursiv an Knochen, eigenes Material und eigener Draw|Teile und identische Bindungen zählen
Schatten und Bodenmarker|`C/TClientGame.cpp:2627–2718,2739`|m_pTSHADOW, RenderTSQUARE, Textur/Depth Bias und PtInSHADOW, keine Lichttiefenkarte|Marker von späterem Schattenpass trennen
Transparenz|`C/TClientGame.cpp:2780–2795`|bei reduzierter Objektalpha erst Farbschreibmaske 0, dann Farbe ohne ZWrite|zusätzliche Posen und Overdraw, Reihenfolge erhalten
Wasser und Lava|`C/TClientMAP.cpp:4022–4038` RenderWATER und RenderLAVA|normale Objekte, ZWrite und Blend aus Objekt und Material|Tiefentest prüfen, eigener Wasserpass erst danach
Trails, Skills und Partikel|`C/TClientGame.cpp:1599–1607`, `E/TachyonSFX.cpp:1219–1329`|Strip bzw. Objekt, Modulate mit TFACTOR, konfigurierbares Blend/Z|Überzeichnung und visuelle Priorität, [12 · Partikel und Effekte](12_PARTICLES_AND_EFFECTS.md)
Namen und Text|`E/D3DFont.cpp:121–204,450–653` MakeText und TextOut|Rastertexturen, Alpha, Strips, 2D ohne Z und 3D mit Z|viele Handles und Umrandungen, Cachetreffer zählen
UI|`C/TClientGame.cpp:1626–1647` TFrame::Render, Drag|2D-Layout und Alpha, Stage-Fastpath wenn geeignet|DPI, Clipping und Schärfe außerhalb des Welt-Postprocess prüfen

## Daten bis zum Draw

`E/TachyonMesh.cpp:719–745` setzt Indexed Blend und ruft DrawIndexedPrimitive. R:1544,2496–2589,3141,3371–3425 übersetzt FVF oder Deklaration in VertexLayout, bindet Streams und Indizes, expandiert Fans und nutzt transiente Puffer bei Sofortdaten. R:1309–1521 hält CPU-Spiegel, statische Handles je Layout, dynamische Updates und zusammengefasste Schreibbereiche. R:1974–1975 reserviert Limits von 64/16 MiB für transiente VB/IB. Limits sind keine Belegungsmessung.

R:455–568,627–727 verwaltet Mips, lädt Texturen verzögert hoch und verwendet BC1/2/3 bzw. BGRA8. `E/TachyonRes.cpp:1942–1973` liest OBJTEX mit Texturen, Operation, Reihenfolge, Blend, Z, Alpha, Doppelseitigkeit und Licht. R:3428–3560 hält Uniformgruppen mit Änderungsprüfung. R:3718–3862 übersetzt Sampler, Tiefe, Culling und Blending. R:3932–3985 SubmitDraw prüft Texturen, holt das Programm, bindet Stages, Uniforms und Zustand und ruft submit. Skip in R:3306–3316 verwirft den Draw und meldet D3D_OK. Fehlende Geometrie deshalb über Gründe und Bilder prüfen.

**INFERRED** · Die wertvollste Grenze für einen neuen Materialpfad liegt vor der Übersetzung in Renderstates. Neue opake Materialien dort explizit kennzeichnen. UI und alte Effekte zunächst vollständig über den alten Pfad führen. Kein globales Neusortieren der Sequential-Views.

[Übersicht und Pfadschlüssel](README.md)
