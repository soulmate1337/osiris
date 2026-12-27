# OSIRIS · Entscheidungsvorlage zur Engine

**Empfehlung · die bestehende Engine schrittweise weiterentwickeln.** Der vorhandene Client bietet einen brauchbaren Übergang zu modernen Materialien und besserer Bewegungsdarstellung. Zunächst einen kleinen sichtbaren Ausschnitt mit nachweisbarer Spielparität freigeben. Eine Komplettmigration ist durch die vorliegenden Befunde nicht gerechtfertigt.

## Was bereits trägt

- **VERIFIED** · Der vorliegende CMake-Stand verbindet SDL3, bgfx und optionale D3D9-Unterstützung. Die vorhandenen EXE-Dateien stimmen im Hash überein und sind x86. Die effektive Grafik-API wurde nicht beobachtet. `E/TachyonApp.cpp:126–136` und `E/TRenderBGFX.cpp:1946–2020` erklären die Auswahl. [03 · Build und Plattformen](03_BUILD_AND_PLATFORM.md)
- **VERIFIED** · Der Forward-Pfad übersetzt D3D9-Zustände in eigene Shader. Er kann bereits Palette-Skinning, Licht, Nebel, anisotrope Filterung, Renderziele und mehrere Backendformate. Lineare Materialverarbeitung, PBR, HDR und dynamische Schattenkarten sind in der untersuchten Weltsequenz nicht belegt. `C/TClientGame.cpp:1494–1647`, `E/shaders/ffp_vs.sc:153–303` und [06 · Shaderinventar und Funktionsmatrix](06_SHADER_AUDIT.md).
- **VERIFIED** · Haupt- und Teilpose, Blend und Pivots sind vorhanden. Objektkeys können m_vWorld ändern, Marker können Meldungen an Map auslösen, HitTest nutzt logische Bones. `E/TachyonObject.cpp:967–1056,2448–2473` und `C/TClientGame.cpp:28768–28820`. Visuelle Pose, IK und Stoff daher auf separaten Daten entwickeln. [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md) und [09 · Physik und Bewegung](09_PHYSICS_AND_MOVEMENT.md)
- **VERIFIED** · Die Map verarbeitet gemeldete Bewegung, Sichtbeziehungen, Kosten und Schaden. Einzelne Monster werden von einem Clienthost bewegt. Die fünf .NET-Server sind im Compose-Weg ausgewählt. Die Schnittstellen können für die erste Grafikstufe bestehen bleiben. [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md)
- **MEASURED** · 9.231 versionierte Pfade, 96 eingebettete bgfx-Shaderarrays und ein byteidentischer UI-Roundtrip mit 20.949 gespeicherten Knoten. **UNKNOWN** · Framerate, Produktionsdienststand, x64- und Linux-Parität. Keine Laufzeitbehauptung aus einem Quelltextbefund ableiten.

## Bewertungsprofil · INFERRED

Skala 0–10. 0 bedeutet kein brauchbarer Nachweis, 5 eine nutzbare Basis mit erheblichen Grenzen, 10 eine durchgängig belegte und für das Ziel validierte Lösung. Potenzial beschreibt die erwartbare Erweiterbarkeit. Die Werte sind technische Urteile.

Bereich|Wert|Entscheidender Beleg
---|---:|---
Renderingarchitektur|6|eigene Geräteabstraktion mit Caches, aber implizite Sequential-Views und Altzustände, [05 · Renderpipeline](05_RENDERING_PIPELINE.md)
Shaderarchitektur|5|reproduzierbar beschriebene Varianten und Fastpath, begrenzte Materialsemantik, [06 · Shaderinventar und Funktionsmatrix](06_SHADER_AUDIT.md)
Grafikpotenzial|8|zusätzliche Programme und Renderziele möglich, Art und Tiefenpfad fehlen noch, [16 · Grafikfahrplan](16_GRAPHICS_MODERNIZATION_ROADMAP.md)
Charakteranimation|6|Quaternionen, Blend und Teilbaum, gleichzeitig veränderliche Clipzeit und Markerbindung, [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md)
Physikarchitektur|4|funktionsreiche eigene Bewegung, enger Weltbezug und kein belegter Sekundärsolver, [09 · Physik und Bewegung](09_PHYSICS_AND_MOVEMENT.md)
Asset-Pipeline|5|Reader, Konverter und getesteter UI-Codec, fehlender durchgängiger Rig- und Materialexport, [11 · Assets und Werkzeuge](11_ASSET_PIPELINE.md)
Performancearchitektur|5|Laps, Caches, LOD und Prefetch, serielle Arbeit und Messlücken, [14 · Performance und Speicher](14_PERFORMANCE_ANALYSIS.md)
Wartbarkeit|4|abweichende Buildpfade, große Methoden und globale Lebenszeiten, [22 · Technische Schulden und offene Fragen](22_TECHNICAL_DEBT.md)
Modularität|5|statische Bibliotheken und getrennte .NET-Dienste, Spiel und Darstellung im selben Ablauf, [04 · Engine, Start und Frameablauf](04_ENGINE_ARCHITECTURE.md)
Modernisierbarkeit|8|Nutzung bestehender Formate und paralleler Materialpfad mit Rückfall möglich, [15 · Strategievergleich](15_ENGINE_STRATEGY_COMPARISON.md)
MMORPG-Großkampfeignung|5|räumliche Replikation und LOD vorhanden, Skalierung bei 100–300 Figuren unbekannt, [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md) und [21 · Benchmarkplan](21_BENCHMARK_PLAN.md)

## Entscheidung und Investitionsgrenze

A erreicht 4,20 von 5 vor B mit 3,90, C mit 2,90 und D mit 2,70. Der Abstand zu B rechtfertigt einen gezielten Gegenversuch, falls der Adapter nachweisbar die Zielbudgets verhindert. [15 · Strategievergleich](15_ENGINE_STRATEGY_COMPARISON.md)

**Zuerst** GPU-Zeit korrigieren, Skip-Gründe und View-Sättigung erfassen, hohe Licht-IDs prüfen und Weltfilter nach Reset nachweisen. Nur der erste Schritt ist im vorbereiteten Auftrag [25 · Erster Implementierungsauftrag](25_FIRST_IMPLEMENTATION_PROMPT.md) enthalten. Die ersten drei Schritte verbessern das Vertrauen in spätere Bild- und Leistungsentscheidungen. Die beiden Bildversuche sind Hypothesen mit vorheriger Gegenprobe. [18 · Frühe Verbesserungen](18_QUICK_WINS.md)

**Schätzung** · 1–3 Entwicklungstage für D01. Für einen spielbaren verbesserten Ausschnitt mit beschränktem Umfang 25–65 Entwicklungstage plus 3–12 Art-Tage. Alle 40 Optionen zusammen 354–862 Entwicklungs- und 97–304 Art-Tage. Der vollständige artseitige Ersatz des Spielbestands ist darin nicht enthalten. Die Spannen sind keine Termine. [20 · Arbeitspakete und Aufwand](20_IMPLEMENTATION_BACKLOG.md) und [24 FIRST 30 DAYS](24_FIRST_30_DAYS.md)

**Nächste Investitionsentscheidung** · Referenzfigur und Terrain gegen den unveränderten Client prüfen. Nur fortsetzen, wenn die Darstellung sichtbar gewinnt, das Spiel dieselben Ereignisse erzeugt, Klickziele stimmen und Messungen im Stadt- und Kampfszenario vorliegen. Ein Einzelbild beantwortet die PvP-Frage nicht.

[Übersicht und Pfadschlüssel](README.md)
