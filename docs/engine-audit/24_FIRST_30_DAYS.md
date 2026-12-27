# Erste 30 Tage · Empfehlung für eine Person

PROPOSED · 30 Kalendertage mit etwa 20 verfügbaren Entwicklungstagen. Plan für einen Entscheidungsversuch. Die obere Aufwandsspanne aller P0-Pakete passt nicht in diesen Zeitraum.

Zeitraum|Fokus und erwartetes Artefakt|Entscheidung
---|---|---
Tag 1–3|D01 aus [25 · Erster Implementierungsauftrag](25_FIRST_IMPLEMENTATION_PROMPT.md), eigene Ausgabe, synthetische GPU-Samples und Gegenprüfung des Anzeigeformats|nur übernehmen, wenn fehlende Werte erkennbar und CPU-Zeilen unverändert sind
Tag 4–9|erster Teil D02, Gründe für Skips, View-Grenze und Messverlust. Referenzmanifest aus [21 · Benchmarkplan](21_BENCHMARK_PLAN.md)|erste Baseline nur bei bekanntem Backend und neutralen Testbits
Tag 10–15|reproduzierbare feste Kamera mit Figur, UI und Terrain, Referenzbilder und kleine C1/C10-Probe soweit Testumgebung verfügbar|fehlende Spielumgebung durch Offline-Viewer-Vorbereitung dokumentieren, keine PvP-Aussage
Tag 16–21|G02 isoliert prüfen, G01 am schrägen Terrain und nach Reset untersuchen|nur bestätigte Abweichungen zur Änderung zulassen, sonst Budget für D03
Tag 22–26|D03 als schmale Sequenz für Bewegung, Skillstart, Marker, Abbruch und Teleport, Ping-Anzeige konstant|kein Animationsumbau vor belastbarem Vergleich
Tag 27–30|Ergebnisse, Unterschiede und offene Varianten sichten. Entscheidung zwischen A01 und D04 als nächstem Paket|bei fehlendem autorisiertem Muster zuerst Assetbestand klären, bei Messlücken D02 abschließen

**Wenn Aufwand wächst** · D01 und D02 behalten Vorrang. Den Bildversuch verschieben, keine fehlende Messung als bestandenen Test verbuchen. Für Teilzeit stehen in vier Wochen etwa 40–60 Stunden zur Verfügung. Dafür D01 und einen einzelnen Diagnosezähler einplanen. Im Team können nach D01 Viewer, Messdatenerfassung und reproduzierbare Szene getrennt laufen. Die gleichen Änderungen am Geräteadapter nur über einen Verantwortlichen integrieren.

**Erfolg nach einem Monat** · ein nachvollziehbarer Vergleichsstand, eine überprüfte Messkorrektur, mindestens ein dokumentierter Bild- oder Leistungsversuch mit klarer Entscheidung und ein abgegrenzter Folgeauftrag. Auch ein unverändertes Bild nach widerlegter Fehlerhypothese ist ein verwertbares Ergebnis. Siehe [18 · Frühe Verbesserungen](18_QUICK_WINS.md) und [20 · Arbeitspakete und Aufwand](20_IMPLEMENTATION_BACKLOG.md).

[Übersicht und Pfadschlüssel](README.md)
