# H · Welt, Terrain und Sichtweite

## VERIFIED · Datenweg und Darstellung

`C/TClientMAP.cpp:714–756` LoadMAP holt CTChart::GetTMAPINFO, koordiniert den Loader und ruft `E/TachyonRes.cpp:447–508` LockMAP für Typ, Raster- und Detailparameter. `C/TClientMAP.cpp:2972,3015–3091,3100–3288` ResetTMAP, ResetVB und CheckVB verschieben ein 3×3-Fenster aus Units. Kleine Änderungen unter drei Einheiten je Pivotachse und π/6 Drehung können Neuaufbau vermeiden. Enable/Joint und Projektionsrichtung beeinflussen die Auswahl. Das Netzraster in [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md) ist ein eigenständiges System.

`E/TachyonHUGEMAP.cpp:2406–2489,2605` LoadUNIT liest eine EM%d_%d.tmu am Stück in einen temporären Puffer. Float-Höhen, Regionen, Schattenbits, Details und Objektinstanzen mit ID, Skalierung, Position, Orientierung und Aktion folgen. `C/TClientMAP.cpp:956–970,4761–4819` hat daneben eine asynchrone Objektqueue. **INFERRED** · Unit-Lesen kann den Wechsel trotz Vorladen blockieren. Lesezeit, Dekompression, Übergabe unter Lock und Upload einzeln messen.

X/Z ist die Ebene, Y die Höhe. `E/TachyonEXTMAP.cpp:91` bestimmt die Dreiecksebene über x+z<1. `C/TClientMAP.cpp:1420–1499,2369` kombiniert Terrain mit begehbaren Objekten. `E/TachyonHUGEMAP.cpp:930,1680,1754,1790` verwendet rekursive Viererteilung, flache Blockliste, Entfernung und Winkelsektor. Das belegt keine allgemeine dynamische Quadtree- oder Octree-Verwaltung. `C/TClientObjBase.cpp:2816–2897,3076` prüft Reichweite und Blickfeld näherungsweise. `C/TClientMAP.cpp:3484,4040` filtert Details und BSP/PVS. Kein allgemeiner Nachweis für GPU-Occlusion, vollständige Sechs-Ebenen-Prüfung aller Objekte oder statisches Mesh-Merging.

`E/TachyonHUGEMAP.cpp:569–843,2155,2268` BuildDIFFUSE und BlendTILE bereiten Grund- und Übergangsflächen vor. GEOTEX und Detail mit Vertexfarbe, UVs, Alpha und Depth Bias. Im bgfx-Fall läuft die Modulate-Emulation, PS_MAP/PS_DETAILMAP gehören zum Altzweig. Schattenauflage separat. `C/TClientWnd.cpp:1496–1501` setzt LOD 96 und Cull-Distanz aus TCAM_LENGTH, `C/CSHandler.cpp:8297–8303` hat einen weiteren Einstellweg. Distanzwerte vor und nach Teleport vergleichen.

- **Vegetation.** Objektlisten und Detailfilter sind nachgewiesen, konkrete Gras- und Baum-Assetklassen bleiben offen. `C/TClientGame.cpp:2746` sperrt den Impostor-Zweig mit FALSE trotz UpdateBUF und RenderBUF. Vor jeder Reaktivierung Fernmonster und Namen zusammen prüfen.
- **Wasser.** `C/TClientMAP.cpp:1512,4022–4038` trennt Höhenabfrage und Objektzeichnung für Wasser/Lava. `E/TachyonWater.cpp:616` RenderREF ist in den beiden geprüften Engine-Projektlisten nicht eingebunden. `C/TClientMAP.cpp:884` vergleicht den Objekttyp mit einem Bool-Ausdruck. Den wirksamen ZWrite einschließlich `E/TachyonObject.cpp:1965` im Capture prüfen, kein bestätigter Bildfehler.
- **Himmel und Wetter.** `C/TClientGame.cpp:1499–1511,1654–1910,1954,24103` CalcTSKY, ResetTFOG und LerpTFOG kombinieren je Unit Himmel, Nachbarnebel und Unterwasserzustand. `C/TClientType.h:14` und `C/TClientGame.cpp:27276` zeigen ein Schneeereignis über SFX. Ein kontinuierlicher Tag-Nacht- oder Wettersimulator ist hier nicht belegt.

## PROPOSED · Ausbaustufen

Ansatz|Code und Daten|Prüfung
---|---|---
Terrainmaterial, Normalen, Height-Blend|neuer Materialpfad am Draw, Kacheln mit Normalen/Höhe und Maßstab erstellen|Naht, Mipwechsel, Übergang zur Alttextur
Steilhänge und Detail|Triplanar zunächst nur an Hängen mit wiederverwendbaren Texturen. Detailnormalen vor Tessellation bevorzugen, adaptive Unterteilung später mit Randabgleich|Silhouette und Kollisionshöhe unverändert
Dichte und Instancing|Objekte nach Mesh/Material/LOD erfassen, dann instanzierte Gruppen. Für neue Dichte zusätzliche Platzierungsregeln und LOD-Meshes|Alpha-Overdraw und Pop-in auf Kamerafahrt
Wind und interaktives Gras|Gewichtsmaske je Höhe, lokales Biegefeld aus visuellen Positionen|keine Replikation, keine Kollision
Wasser|Normalenpaar und Schaumtextur, später abgetrennte Szenenfarbe und Tiefe für Brechung, reduzierte Spiegelung nur nahe der Kamera|Ufer, Unterwasser, transparente Objekte
Dynamischer Himmel und Atmosphäre|bestehende Übergänge glätten, später neue Himmelsprofile und Streuungs-LUT, volumetrisch nur hohe Stufe|Nachtlesbarkeit und Nebelgrenze
Sichtweite und Streaming|zuerst Code für Unit-Vorlauf mit Generation und Abbruch, Uploadbudget, dann größere Reichweite. Fern-LOD benötigt zusätzliche Kunstressourcen|Teleport während Laden, RAM, p99 und Server-Sichtgrenze

Abhängigkeiten und Abnahme siehe [16 · Grafikfahrplan](16_GRAPHICS_MODERNIZATION_ROADMAP.md) und [21 · Benchmarkplan](21_BENCHMARK_PLAN.md).

[Übersicht und Pfadschlüssel](README.md)
