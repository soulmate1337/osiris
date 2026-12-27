# N · Figuren, Animation und Physik

PROPOSED · E / Art sind Spannen in Entwicklungs- und Art-Personentagen für einen repräsentativen Ausschnitt. S / Bild bedeutet Schwierigkeit und sichtbarer Nutzen von 1 bis 10. Perf / Spiel bewertet Leistungs- und Gameplayrisiko niedrig, mittel oder hoch. Ist-Befunde mit Pfad und Zeile sind VERIFIED, Risiken und Aufwand geschätzt. Abkürzungen R = `E/TRenderBGFX.cpp` (CTRenderDeviceBGFX), G = `C/TClientGame.cpp` (CTClientGame), V und F = `E/shaders/ffp_vs.sc` und `E/shaders/ffp_fs.sc`. Für alle Pakete gelten getrennte Ausgaben, A/B gegen die Baseline und die Kriterien aus [21 · Benchmarkplan](21_BENCHMARK_PLAN.md). Zeitmodelle und vollständige Abhängigkeiten siehe [20 · Arbeitspakete und Aufwand](20_IMPLEMENTATION_BACKLOG.md).

**Schutzregel.** Eine visuelle Pose bekommt eine eigene Lebensdauer bis zum Ende der Zeichnung. Ihre Daten dürfen weder in m_pBone noch in ANIKEY, Kollisionshöhen, Hoststeuerung oder Kampfmeldungen zurückfließen. Bisherige Leser siehe [07 · Figuren, Ausrüstung und Picking](07_CHARACTER_SYSTEM.md) und [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md). Die Abhängigkeiten D und G stehen in [16 · Grafikfahrplan](16_GRAPHICS_MODERNIZATION_ROADMAP.md).

## P0 · Grundlagen

ID und Ziel|Ist und Eingriffsort|Vorgehen und Ergebnis|Benötigt|E / Art|S / Bild|Perf / Spiel
---|---|---|---|---|---|---
A01 · Offline-Viewer|E/TachyonObject.cpp:461 und E/TachyonRes.h:47 mit globalen Abhängigkeiten|separater Host mit CTWindow, CD3DDevice und Testgruppe nach 23|D01|8-18 / 1-3|6 / 4|N / N
A02 · Asset-Validierung und Import|Tools/ClassicPort/MeshConv.cs:7 und E/TachyonMesh.cpp:585 nutzen feste Breiten|Blender/glTF-Nebenformat, Rig-, Tangenten- und Indexvalidator, inkrementelles Manifest|A01|12-28 / 3-10|7 / 5|M / N

ID|Test → Abnahmekriterium|Rückfall
---|---|---
A01|Bindepose, Clip und 100 Wechsel → reproduzierbar ohne Netz und Handlewachstum|separates Ziel ausschließen
A02|defekte und gültige Probe → klare Fehler, zwei gleiche Ausgaben, Originalpakete intakt|bisherige Gruppe laden

## P2 · Charaktere und Animation

ID und Ziel|Ist und Eingriffsort|Vorgehen und Ergebnis|Benötigt|E / Art|S / Bild|Perf / Spiel
---|---|---|---|---|---|---
A03 · Charakterlicht und Ausrüstung|E/TachyonObject.cpp:1871,2058 zeichnet Stufen und Anhänge|Materialmasken für Haut, Metall und Stoff, opake identische Teile bündeln|A02,G05|8-20 / 6-18|7 / 8|M / M
A04 · GPU-Skinning effizienter nutzen|R:3454 und V:153 nutzen Palette mit Höchststand|Matrixbedarf je Draw validieren und Upload begrenzen, unveränderte Gewichtung|D03,A01|4-10 / 0|6 / 2|M / M
A05 · Übergänge und Blend Spaces|C/TClientMoveObj.cpp:803 und E/TachyonObject.cpp:601 schalten diskret|visuelle Zustandsmaschine parallel führen, richtungsabhängige Übergänge und Teilmasken|D03,A01|12-28 / 6-18|7 / 8|M / H
A06 · Remote-Bewegung glätten|C/CSHandler.cpp:1561 korrigiert sofort|abklingender Offset ausschließlich am Rendertransform, Reset bei Sprüngen der Identität|D03|4-10 / 0|5 / 7|N / M
A07 · Fuß-IK und Landung|C/TClientObjBase.cpp:6409 und C/TClientMAP.cpp:1420 haben Pose und Höhen|Kontaktkurven, gedämpftes Becken und Zweiknochen-IK auf Kopie|A05,A02|9-21 / 3-9|7 / 8|M / M
A08 · Animations-LOD und Sharing|G:4638 und E/TachyonAnimation.cpp:710 mit gemeinsamem Scratch|lokale Arbeitsdaten und Cache nur für gleiche sichtbare Posen, Gameplay weiter takten|A04,A05|10-25 / 1-4|8 / 4|M / H
A09 · Hand, Blick und Haltung|C/TClientMoveObj.cpp:204 und C/TClientObjBase.cpp:1919 nutzen Pivots|Blick und Handziele begrenzen, additive Neigung und Drehclip nur in Darstellung|A05,A02|8-18 / 4-12|7 / 7|M / M

ID|Test → Abnahmekriterium|Rückfall
---|---|---
A03|Rassen, Kostüm, Waffenwechsel → keine verlorenen Teile und gleiche Pivots|alte Teile einzeln
A04|großes dann kleines Rig, Auswahl → gleiche Vertexproben, weniger Matrixbytes im Wechseltest|volle Palette
A05|Sprint, Angriff, Abbruch → glattere Pose, unveränderte Marker und Wege|Original-SetAction
A06|Jitter, Teleport und Mount → kein Nachziehen bei Reset, identische Logikposition|Offset null
A07|Stufe, Hang, Wasser, Fall → weniger Fußdurchdringung, identischer Fallschaden|Gewicht null
A08|C200, identische Clips versetzt → weniger Auswertungen ohne Event- oder Pickingdifferenz|Pose je Instanz
A09|Bogen, Zweihänder, Sitzen → Hände am Griff, keine Änderung der Zielrichtung|alte Pivots

## P4 · Physik

ID und Ziel|Ist und Eingriffsort|Vorgehen und Ergebnis|Benötigt|E / Art|S / Bild|Perf / Spiel
---|---|---|---|---|---|---
A10 · Sekundärbewegung|C/TClientObjBase.cpp:6382 setzt finale Pose|Federkette auf Kopie mit begrenzten Substeps, Reset und Distanzgewicht|A05,A02|6-14 / 2-6|6 / 6|M / M
A11 · Haare und Umhang|E/TachyonObject.cpp:810 wählt Teile|Haarfedern und Verlet-Gitter für einen Umhang, Körperkapseln und Schlafmodus|A10|14-35 / 8-24|8 / 7|H / M
A12 · Ragdoll-Versuch|C/TClientGame.cpp:4784 und E/TachyonObject.cpp:1270 liefern Reaktion und Pose|lokaler Viewer-Solver für bestätigten Tod, blendbare Impulse, keine Rückwirkung|A10,D03|15-40 / 6-18|9 / 5|H / H

ID|Test → Abnahmekriterium|Rückfall
---|---|---
A10|Turn, Teleport, Pause → stabil und unveränderte Grundpose|Feder aus
A11|Mount und C100 → kein instabiles Netz, Fernfiguren schlafen|starre Teile
A12|Tod, Auswahl und Wiederbelebung → logische Lage identisch, vollständiger Reset|Todesclip

## Ausbauentscheidungen nach dem ersten Rig

- **Gut zugänglich** · Drehung im Stand ergänzt die bestehenden Turn-Aktionen. Visuelle Blend Spaces verwenden Geschwindigkeit und Richtung als Parameter. Überlagerung von Schulter/Brust zuerst mit der vorhandenen Taillenwurzel testen. Additive Atmung, Trefferreaktionen und Neigung relativ zu einer expliziten Referenzpose. Landung nach bestätigtem Kontakt ohne zusätzlichen Gameplayimpuls.
- **Mit neuen Daten** · Retargeting verlangt eine semantische Knochentabelle für getrennte Rotations- und Positionseltern, Ruhepose, Proportionen und Pivot-Achsen. Stride Warping über Fußkontakt und Schrittlänge sowie Orientation Warping über lokale Hüft-/Wirbelsäulenwinkel dürfen keine Objektkeys verändern. Rückwärtslauf und Reiter gesondert testen. Hand- und Look-at-IK brauchen Zielgrenzen und Ausblendregeln für Angriffe.
- **Später entscheiden** · Full Body IK nur für mehrere gleichzeitige Kontakte mit gemessener CPU-Reserve. Motion Matching erst bei freigegebenem, dichtem Clipkorpus mit Kontakten, Bewegungsmerkmalen und Markerzuordnung. Ein solcher Bestand wurde nicht verifiziert. Bis dahin reichen gerichtete Blends als Vergleich. Für Middleware und Rückfälle siehe [09 · Physik und Bewegung](09_PHYSICS_AND_MOVEMENT.md).

[Übersicht und Pfadschlüssel](README.md)
