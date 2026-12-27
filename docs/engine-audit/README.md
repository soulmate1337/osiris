# OSIRIS · Engine-Audit, Phase 0

Arbeitsstand `aa8359ee70db775ec931c4faa22cf2eb26e9a157` · 26.12.2026 laut Arbeitskontext · Windows. Statische Quell- und Artefaktprüfung mit einem rein speicherbasierten UI-Codec-Test. Die lokale Konfiguration enthält bereits Änderungen. Es wurden weder Spiel noch Dienste gestartet.

**Einstieg** · Für die Entscheidung zuerst [01 · Entscheidungsvorlage und Bewertungen](01_EXECUTIVE_SUMMARY.md), für die technische Begründung [05 · Renderpipeline](05_RENDERING_PIPELINE.md) und [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md) lesen. Der einzige vorbereitete Implementierungsauftrag steht in [25 · Erster Implementierungsauftrag](25_FIRST_IMPLEMENTATION_PROMPT.md). Er wurde nicht ausgeführt.

## Leseschlüssel

- **VERIFIED** · direkt an Quellen oder Builddeklarationen geprüft. „Aktiv“ bezeichnet die Auswahl im benannten Ziel oder Codezweig.
- **MEASURED** · tatsächlich gezählter oder verglichener Wert. Keine Messung der Spielleistung in Phase 0.
- **INFERRED** · aus diesen Belegen abgeleitete Einschätzung oder Risiko.
- **UNKNOWN** · offen oder ohne passende Laufzeitprobe nicht entscheidbar.
- **PROPOSED** · möglicher nächster Schritt, Schätzung oder Abnahmeregel. Keine umgesetzte Änderung.

Alle Fundstellen sind relativ zur Repository-Wurzel. Zahlen nach Dateinamen bezeichnen Zeilen, mehrere Bereiche desselben Namens gelten bis zur nächsten Quellenangabe. Pfadkürzel dienen auch in den Tabellen als eindeutige Verweise.

Kürzel|Pfad
---|---
C/|`Client/TClient/`
E/|`Lib/Own/Engine Lib/Engine Lib/`
M/|`Servers/TMapSvr.Net/TMap.Server/Map/`
B/|`Lib/3rdParty/bgfx.cmake/bgfx/`
R|`Lib/Own/Engine Lib/Engine Lib/TRenderBGFX.cpp`
G|`Client/TClient/TClientGame.cpp`
V und F|`Lib/Own/Engine Lib/Engine Lib/shaders/ffp_vs.sc` und `Lib/Own/Engine Lib/Engine Lib/shaders/ffp_fs.sc`

## Dokumente

### Prüfstand und Orientierung

- [00 · Fortschritt, Abdeckung und Abschlusskontrolle](00_PROGRESS.md)
- [01 · Entscheidungsvorlage und Bewertungen](01_EXECUTIVE_SUMMARY.md)
- [02 · Repository und Modulabhängigkeiten](02_REPOSITORY_STRUCTURE.md)
- [03 · Build und Plattformen](03_BUILD_AND_PLATFORM.md)
- [04 · Engine, Start und Frameablauf](04_ENGINE_ARCHITECTURE.md)
- [26 · Projektregister und Statistik](26_PROJECT_REGISTER.md)

### Rendering und Inhalte

- [05 · Renderpipeline](05_RENDERING_PIPELINE.md)
- [06 · Shaderinventar und Funktionsmatrix](06_SHADER_AUDIT.md)
- [10 · Terrain und Welt](10_TERRAIN_AND_WORLD.md)
- [11 · Assets und Werkzeuge](11_ASSET_PIPELINE.md)
- [12 · Partikel und Effekte](12_PARTICLES_AND_EFFECTS.md)

### Figuren und Spielregeln

- [07 · Figuren, Ausrüstung und Picking](07_CHARACTER_SYSTEM.md)
- [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md)
- [09 · Physik und Bewegung](09_PHYSICS_AND_MOVEMENT.md)
- [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md)
- [23 · Eigenständiger Character Viewer](23_CHARACTER_VIEWER_FEASIBILITY.md)

### Messung und Entscheidungen

- [14 · Performance und Speicher](14_PERFORMANCE_ANALYSIS.md)
- [21 · Benchmarkplan](21_BENCHMARK_PLAN.md)
- [15 · Strategievergleich](15_ENGINE_STRATEGY_COMPARISON.md)
- [19 · Risikoregister](19_RISK_REGISTER.md)
- [22 · Technische Schulden und offene Fragen](22_TECHNICAL_DEBT.md)

### Umsetzungsplanung

- [16 · Grafikfahrplan](16_GRAPHICS_MODERNIZATION_ROADMAP.md)
- [17 · Charakterfahrplan](17_CHARACTER_MODERNIZATION_ROADMAP.md)
- [18 · Frühe Verbesserungen](18_QUICK_WINS.md)
- [20 · Arbeitspakete und Aufwand](20_IMPLEMENTATION_BACKLOG.md)
- [24 · Die ersten 30 Tage](24_FIRST_30_DAYS.md)
- [25 · Erster Implementierungsauftrag](25_FIRST_IMPLEMENTATION_PROMPT.md)

## Prüfgrenze

Die Bestandsaufnahme deckt die Projektstruktur und die zentralen Ausführungspfade ab. Die Prüfung umfasst keine vollständige Einzelrevision aller Dateien, keine Shader-Neukompilierung, keine Laufzeitfreigabe und keinen Nachweis der PvP-Zielwerte. Maßgeblich sind die Abdeckung in [00 · Fortschritt, Abdeckung und Abschlusskontrolle](00_PROGRESS.md) und die offenen Nachweise in [22 · Technische Schulden und offene Fragen](22_TECHNICAL_DEBT.md).
