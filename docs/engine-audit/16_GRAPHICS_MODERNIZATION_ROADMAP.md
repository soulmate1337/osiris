# N · Grafik und technische Grundlagen

PROPOSED · E / Art sind Spannen in Entwicklungs- und Art-Personentagen für einen repräsentativen Ausschnitt. S / Bild bedeutet Schwierigkeit und sichtbarer Nutzen von 1 bis 10. Perf / Spiel bewertet Leistungs- und Gameplayrisiko niedrig, mittel oder hoch. Ist-Befunde mit Pfad und Zeile sind VERIFIED, Risiken und Aufwand geschätzt. Abkürzungen R = `E/TRenderBGFX.cpp` (CTRenderDeviceBGFX), G = `C/TClientGame.cpp` (CTClientGame), V und F = `E/shaders/ffp_vs.sc` und `E/shaders/ffp_fs.sc`. Für alle Pakete gelten getrennte Ausgaben, A/B gegen die Baseline und die Kriterien aus [21 · Benchmarkplan](21_BENCHMARK_PLAN.md). Zeitmodelle und vollständige Abhängigkeiten siehe [20 · Arbeitspakete und Aufwand](20_IMPLEMENTATION_BACKLOG.md).

**Entscheidungspunkte.** Nach D02 und D03 müssen Timing und Parität prüfbar sein. G01/G02 dürfen als kleine isolierte Versuche vor dem großen Materialumbau starten. Erst ein freigegebenes Referenzmotiv mit einem Charakter, Boden und Wasser rechtfertigt weitere Materialproduktion. Vor P3 Zielbudget pro Preset festlegen. P5-Messungen beginnen in P0, größere Umbauten warten auf Befunde. Die Pakete A01–A12 stehen in [17 · Charakterfahrplan](17_CHARACTER_MODERNIZATION_ROADMAP.md).

## P0 · Grundlagen

ID und Ziel|Ist und Eingriffsort|Vorgehen und Ergebnis|Benötigt|E / Art|S / Bild|Perf / Spiel
---|---|---|---|---|---|---
D01 · GPU-Mittelwert verlässlich machen|R:3993–4041 UpdatePerf teilt durch Framezahl|Gültige neue gpuFrameNum separat mitteln, Abdeckung anzeigen|–|1-3 / 0|3 / 1|N / N
D02 · Reproduzierbare Diagnose|R:2094,3306 und E/TPerfLap.h haben Summen und feste Limits|Ringpuffer für CPU-Frames, GPU-IDs, View-Wechsel, Skips und Grenzwerte, optionaler Export|D01|4-9 / 0|5 / 1|N / N
D03 · Spielparität absichern|C/TClientGame.cpp:925,14765 und C/CSSenderAll.cpp:69 koppeln Tick und Marker|lokale anonymisierte Eingabefolge und Vergleich von Position, Marker und Sendereihenfolge|D02|6-14 / 0-1|6 / 1|N / M
D04 · Rendergrenzen definieren|R:3265 und G:1494–1647 öffnen Views implizit|Passnamen und explizite Zielgrenzen parallel zum alten Zustand festhalten, Überlauf erkennen|D02|5-12 / 0|6 / 2|M / N
D05 · Shaderbau reproduzieren|E/shaders/CompileShaders.cmake:64–123 schreibt generierten Header|Generator auf isolierte Ausgabe ausrichten, Profil- und Bindingmanifest vergleichen|D04|4-9 / 0|5 / 2|N / N
D06 · x64 als zweiten Referenzbuild prüfen|Client/CMakePresets.json und E/TachyonRes.cpp:1942 mit ID-Zwischenwerten|getrennte x64-Ausgabe, explizite ID-Prüfungen ohne Formatwechsel|D03|8-25 / 0|7 / 1|M / M

ID|Test → Abnahmekriterium|Rückfall
---|---|---
D01|Nullwerte, Wiederholung, Reset → Testfolge aus 25 ergibt 6 ms bei zwei Samples|alte Formatierung und Akkumulator wiederherstellen
D02|Leerlauf und Stadt → Zuordnung, Verlustzähler und Messaufwand dokumentiert, kein erzwungenes DrawFPS|Export und Zähler abschalten
D03|Skill 37, Jump, Reiten, Abbruch → Wiederholung bei gleichen Deltas ohne Ereignisdifferenz|Testadapter entfernen
D04|Minimap, Menü, Reset → gleiche Drawfolge, kein stilles Überschreiten|direkte alte Aufrufe
D05|alle 96 Arrays, F/S und B4 → vollständige Varianten und dokumentierte Binärdifferenzen|versionierten Header behalten
D06|Objektwechsel und Kartenroute → gleiche IDs, Assets und Marker wie x86|x86 weiter ausliefern

## P1 · Sichtbare Verbesserungen

ID und Ziel|Ist und Eingriffsort|Vorgehen und Ergebnis|Benötigt|E / Art|S / Bild|Perf / Spiel
---|---|---|---|---|---|---
G01 · Texturen in der Ferne stabilisieren|E/D3DDevice.cpp:1076 und R:3718 unterstützen Anisotropie|Weltfilter und Mip-Bias pro Klasse prüfen, UI ausnehmen|D02|2-5 / 0-1|3 / 5|N / N
G02 · Lichtauswahl korrigieren|R:3535 und E/D3DLight.cpp:45 verwenden feste Indizes|aktive IDs nur bei belegter Lücke deterministisch auf acht Slots abbilden|D02|2-5 / 0|4 / 6|N / N
G03 · Farbraum trennen|F:118 und R:588 liefern LDR|Farbdaten kennzeichnen, linear rechnen, Ausgabe einmal kodieren, UI separat|D05|6-14 / 2-5|6 / 7|M / N
G04 · Normal Mapping|V:228 und E/TachyonMesh.cpp:719 ohne TBN|getaggtes Mesh mit Tangenten, Normalentextur und Pixelnormalen|A02,D05,G03|6-14 / 3-8|6 / 8|M / N
G05 · Beleuchtung pro Pixel|V:250–274 berechnet Licht pro Vertex|Richt- und Punktlicht im eigenen FS, begrenzte Lichtliste, Spotkegel optional|G02,G04|8-18 / 2-5|6 / 8|M / N
G06 · Kantenglättung|G:1642 zeichnet UI direkt|FXAA auf Weltfarbziel vor UI, SMAA getrennt bewerten|D04,D05|3-7 / 0|4 / 6|M / N
G07 · Qualitätsprofile und hohe DPI|C/TSystemSettingFrame.cpp:160 und C/CMakeLists.txt:263 nutzen einzelne Optionen und Manifest|Cap-geprüfte Presets und getrennte UI-Skalierung mit sicheren Defaults|G01,G06|5-12 / 1-4|5 / 5|N / M
G08 · Terrain aufwerten|E/TachyonHUGEMAP.cpp:709,2155 moduliert Detail|Normalen und höhengewichtete Übergänge je Testkachel, Hangprojektion optional|G05|9-22 / 5-16|7 / 8|M / N
G09 · Wasser lesbarer machen|C/TClientMAP.cpp:884,4022 nutzt Objektpfad|Zustand verifizieren, getrennter Wasser-FS mit bewegten Normalen und Fresnel|G03,D04|6-14 / 2-6|5 / 7|M / N

ID|Test → Abnahmekriterium|Rückfall
---|---|---
G01|schräges Terrain und UI nach Reset → Filter nachweisbar, Schrift pixelgleich|alte Sampler
G02|nur ID 9 und 0/1/8/9 aktive → Einzellicht sichtbar, Überzahl stabil|Indexmodus
G03|Graukeil, Haut, Nebel, UI → kein doppelt kodierter Kanal|Legacy-Farbpfad
G04|gespiegelte UVs, flache Map → richtige Händigkeit, Referenzbeleuchtung bei flacher Map|alte Variante
G05|bewegtes Licht und grobes Mesh → gleichmäßiger Verlauf, Budget nach 21|Vertexlicht
G06|Zaun, Namen und 4K → weniger Treppenstufen an schrägen Kanten, UI unverändert|Pass umgehen
G07|100/150/200 Prozent, Klickziele und Reset → konsistente Eingabe und Rückkehr zum Altprofil|Altprofil erzwingen
G08|Grenzfahrt → keine Nähte, gleiche Höhen und Wege|BlendTILE wie bisher
G09|Ufer, Lava, Tauchen → korrekte Tiefe, Schwimmgrenze gleich|Objektmaterial

## P3 · Erweitertes Rendering

ID und Ziel|Ist und Eingriffsort|Vorgehen und Ergebnis|Benötigt|E / Art|S / Bild|Perf / Spiel
---|---|---|---|---|---|---
G10 · HDR und Tonemapping|R:588,2246 und F:158 begrenzen Farbe|FP16-Weltziel, fester Tonemapper, getrennte UI und Cap-Fallback|G03,G06|9-22 / 2-6|7 / 8|H / N
G11 · PBR und IBL|E/TachyonRes.cpp:1942 und V:273 liefern alten Glanz|Nebenmaterial mit Rauheit, Metall, AO, Energieprüfung und gefilterter Lichtprobe|G10,G05,A02|18-42 / 10-30|8 / 9|H / N
G12 · Dynamischer Sonnenschatten|G:2627 zeichnet Bodenprojektionen|erste Tiefenkarte mit begrenzten Castern, PCF, später optionale Kaskaden|G05,D04|14-32 / 2-6|8 / 9|H / M
G13 · Ambient Occlusion|R:839 nutzt Write-only-Tiefe|abtastbare Tiefe und reduzierter SSAO-Pass, Kantenfilter|G10|8-19 / 1-3|7 / 6|H / N
G14 · Bloom und Emission|E/D3DDevice.cpp:923 Alt-Glow bedingt|helle Weltanteile vor Tonemapping filtern, begrenzen und addieren|G10|4-10 / 1-4|5 / 6|M / M
G15 · Vegetation und Wind|C/TClientMAP.cpp:3484 und R:3932 liefern Einzelobjekte|Instanzdaten für gleiche Gruppen, Windmaske und optionale lokale Biegung|G08,A02|12-28 / 6-20|7 / 8|H / N
G16 · Himmel und Atmosphäre|G:1654,24103 mit Nachbarnebel|Profile für Himmel und Nebel, Streuungs-LUT, volumetrischer Versuch nur hohe Stufe|G10,G08|10-25 / 4-12|7 / 7|H / N
G17 · Effekte modernisieren|E/TachyonSFX.cpp:1219 und E/TachyonSlashSFX.cpp:275 koppeln Ausgabe und Follow|priorisierte Budgets, additive Batches, weiche Tiefenränder und Trail-Resampling|D03,G13|12-30 / 5-15|8 / 8|H / H
G18 · Wasserspiegelung und Brechung|C/TClientMAP.cpp:4022 ohne belegten Reflexionspass|Kopie der Szenenfarbe, Tiefe und begrenzte Spiegelung mit Fallback|G09,G13|9-23 / 2-6|7 / 7|H / N

ID|Test → Abnahmekriterium|Rückfall
---|---|---
G10|helle Skills und dunkle Räume → Zeichnung in Lichtern, Menüs gleich|LDR
G11|Materialkugeln und Testfigur → plausible Glanzbreite, kein Verlust alter Assets|FFP-Familie
G12|Kamerafahrt und P100 → stabiler Kontakt, Marker lesbar, Presetbudget eingehalten|Bodenschatten
G13|Nah-/Fernwechsel und UI → keine Halos an Namen oder Himmel|AO neutral
G14|Gruppenzauber → Warnzonen trotz Bloom erkennbar|Intensität null
G15|dichter Hang → weniger Draws pro Gruppe, LOD ohne abrupte Lücken|Einzelobjekte
G16|Unit-Wechsel und Tauchen → kontinuierlicher Horizont, gleiche Sichtregeln|Sky-Paare
G17|P200 und Kamerawechsel → alle Warnmarker, weniger kosmetische Draws|CPU-Pfad und Bestandspresets
G18|Ufer und verdeckte Figuren → keine Rückkopplung oder Geister am Rand|einfacher Wasser-FS

## P5 · Optimierung und Ausbau

ID und Ziel|Ist und Eingriffsort|Vorgehen und Ergebnis|Benötigt|E / Art|S / Bild|Perf / Spiel
---|---|---|---|---|---|---
S01 · Karten- und Texturstreaming|E/TachyonHUGEMAP.cpp:2406, E/T3DTexture.cpp:24 synchron|abbrechbare Unit-Vorbereitung, Uploadwarteschlange und begrenzte Mip-Residency|D06,A02,D04|18-45 / 2-8|9 / 5|H / M
S02 · Großkampf optimieren|G:1562,4638, R:3932 und E/TachyonAnimation.cpp:710|opake Pakete sortieren, Index für Sichtkandidaten testen, isolierte Posejobs und Physikbudget|A08,G17,D06|20-50 / 2-10|9 / 4|H / H
S03 · GPU-Partikel erproben|E/TachyonSFX.cpp:963 erzeugt CSFX einzeln|Compute nur für Schmuck, Instanzbuffer, Caps und festes Speicherlimit|G17,G15|15-38 / 3-10|8 / 6|H / M
S04 · Zeitliche Bildstabilisierung|V:18 und G:1642 ohne Vorpose|Geschwindigkeitsziel und History mit Rejection, TAA vor UI|G10,A04|20-48 / 2-6|9 / 7|H / M

ID|Test → Abnahmekriterium|Rückfall
---|---|---
S01|Route und Dauer → geringere p99, keine veralteten Units oder steigende Handles|synchron laden
S02|C300 und P200 → schneller als Messstreuung, Markerparität und Bericht zu Zielzeiten|serieller Weg
S03|P300, schwache GPU → stabile Warnungen und wirksamer Rückfall|CPU-Emitter
S04|Pfeile, Teleport, Namensschild → keine persistente History nach Reset, lesbare Bewegung|FXAA

[Übersicht und Pfadschlüssel](README.md)
