# O · Kleine, überprüfbare Verbesserungen

PROPOSED · Reihenfolge nach Nutzen für die nächste Entscheidung, dann Bildwirkung je Aufwand und Regressionsrisiko. Bild 0–10, Nutzen für Messbarkeit oder Betrieb 0–10, Aufwand in Entwicklungstagen, Risiko N/M/H. Die Werte sind Einschätzungen. Ein Versuch kann auch zeigen, dass der Bestand unverändert bleiben sollte. R = `E/TRenderBGFX.cpp`, G = `C/TClientGame.cpp`.

Rang|Versuch und Befund|Bild|Messnutzen|Tage|Risiko
---:|---|---:|---:|---:|---
1|GPU-Zeit verlässlich ausweisen, R:4007–4041|0|10|1–3|N
2|Skip-Gründe und Testskips trennen, R:3306–3316|0|9|1–2|N
3|View-Grenze sichtbar machen, R:3265–3276|0|9|1–2|N
4|Licht mit hoher ID erhalten, R:3535–3560|7|7|2–5|M
5|Anisotropie und Mip-Bias gezielt überprüfen, E/D3DDevice.cpp:1076, R:3718|5|7|2–5|N
6|Texturhandle innerhalb eines Draws einmal ermitteln, R:554,3938,3955. Bindefolge und Fehlerfall vergleichen|0|6|1–2|N
7|Fan-Indexbytes ins Transient-Protokoll einbeziehen, R:3402–3425. Gegen bgfx-Statistik abgleichen|0|7|1–2|N
8|Hauptfigur je RenderTOBJ-Liste zählen, G:1562–1570,2727. Wiederholung nur bei identischem Pass beseitigen|0|8|1–3|N für Zähler
9|Matrixbedarf je Draw gegen m_nWorldCount stellen, R:2351,3471. Rig-Wechsel messen|0|8|1–2|N
10|SFX-Löschungen stabil kompaktieren, E/TachyonSFX.cpp:842–930. Reihenfolge und Lebensende vergleichen|1|7|2–5|M
11|Nebelfarbübergang bei Unit-Wechsel protokollieren und sprunghafte Randwerte bei Befund glätten, G:1654,1954|5|4|2–4|M
12|ZWrite von Wasser und Lava im Capture prüfen, C/TClientMAP.cpp:884. Erst bei Befund Ausdruck und Materialwirkung zusammen korrigieren|6|5|1–3|M
13|Unvollständige Mipketten vor Assetfreigabe melden, R:322,627–727. Mit vollständiger DDS-Kette vergleichen|4|6|2–4|N
14|Lock- und Lesedauer je Unit aggregieren, E/TachyonHUGEMAP.cpp:2406. Kalte und warme Übergänge trennen|0|8|1–3|N
15|Wiederholte Font-Erstellung je Textformat zählen, E/D3DFont.cpp:121–204. Keine Klartexte aufzeichnen|0|7|1–2|N
16|Vorübergehenden HitTest-Puffer nach Messung wiederverwenden, E/TachyonObject.cpp:2448–2473. Identischen Trefferindex und Abstand fordern|0|6|2–4|M
17|Überlauf der Lap-/Count-Tabelle melden, E/TPerfLap.h:44,85. Letzten gültigen und ersten ungültigen Slot testen|0|7|1–2|N
18|Wartezeit der Freigabequeue erfassen, R:397–445,2118. Lastspitzen mit Kartenwechsel korrelieren|0|7|1–2|N

## Die ersten fünf Versuche

1. **D01.** In CTRenderDeviceBGFX::UpdatePerf nur positive Zeitintervalle mit positiver Frequenz und neuer gpuFrameNum werten. Über Fenstergrenzen die letzte gültige Nummer behalten. Lokale Summe durch gültige Anzahl teilen, sonst „n/v“. Keine Zusatzabfrage oder Änderung am Frameablauf. Tests in [25 · Erster Implementierungsauftrag](25_FIRST_IMPLEMENTATION_PROMPT.md).
2. **D02, Teil 1.** In Skip vor discard einen festen kleinen Satz von Gründen zählen. Zeichenketten bestehender Aufrufer auf Kategorien abbilden, Unbekannt-Kategorie behalten, keine Allokation pro Draw. Summen mit m_nSkipped vor Reset in Present abgleichen. Im Testmodus gesondert markieren. Ausgabe abschaltbar, D3D_OK erhalten.
3. **D02, Teil 2.** In OpenView bei bereits offener View und ausgeschöpftem MAX_VIEWS den versuchten Wechsel zählen. Letzte gültige ID, Wechselgrund und Framephase aggregieren. Keine Änderung der View-Reihenfolge. Mit 255, 256 und 257 angeforderten Views im Test prüfen, nur der letzte Fall darf beim 257. Öffnen melden. Rückfall ist Entfernen der Diagnose.
4. **G02.** `E/D3DLight.cpp:12–61,96–108` vergibt wiederverwendbare, fortlaufende IDs. R:2395–2432 speichert diese in Maps, SetLightUniforms liest ausschließlich 0–7. Nur ID 9 aktivieren und Capture mit ID 0 vergleichen. Bei Bestätigung aktive vorhandene Lichter in aufsteigender ID-Reihenfolge kompakt in maximal acht Slots übertragen, übrige Slots löschen und Überschuss melden. 0/1/8/9 aktive Lichter, Wechsel von BSP zu Außenraum und Reset testen. Alten Indexweg schaltbar behalten.
5. **G01.** InitAnisoCaps prüft Option und Caps, setzt Welt-Minfilter und begrenzt den Wert auf 16. GetSamplerFlags und GetResetFlags existieren bereits. Pro Terrain-, Objekt-, Font- und UI-Beispiel wirksame Flags und Bias vor/nach Reset erfassen. Nur nachgewiesen abweichende Welt-Sampler an m_WorldMinFilter anbinden, keine pauschale Bias-Verschiebung. Gleiche Kamera bei flachem Blickwinkel, Bewegungsflimmern, GPU-Zeit und unveränderte UI-Kanten prüfen. Ursprünglichen Wert pro Klasse wiederherstellen.

Kamera-, Clip- oder Reichweitenänderungen folgen erst nach [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md) und [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md). Die möglichen Bildgewinne in dieser Liste sind keine beobachteten Fehler.

[Übersicht und Pfadschlüssel](README.md)
