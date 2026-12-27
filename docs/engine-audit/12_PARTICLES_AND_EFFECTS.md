# J · Effekte und Lesbarkeit

## VERIFIED · Lebenszyklus

1. `E/TachyonObject.cpp:1150–1152,1208–1241` GenerateSFX bindet Effekte an Objekt, Aktion und Animation. `C/TClientObjBase.cpp:426–437,1919–2207,6307,6632–6675,6843–6879,7089` ergänzt Maintain, Waffen-, Unteraktions- und Item-Magie-Effekte. `C/CSHandler.cpp:2121–2123,2580–2581,3129–3131,3196–3198,3242–3244` unterscheidet Zauber, Slash, Loop und Verteidigung.
2. In `E/TachyonSFX.cpp:758–810,1376–1391` initialisiert CTachyonSFX die Quelle und registriert IDs mit Bias. CalcBUF und Tick:842–930,1470–1488 aktualisieren Lebenszeit, Sprühzeit, Kinder und Partikel CPU-seitig. Erzeugung ab 963 verwendet new CSFX, Ablauf löscht mit delete und vector erase. Ein Pool für diese Einzelpartikel ist nicht nachgewiesen.
3. `C/TClientGame.cpp:1456,1599–1607` trennt Berechnung und Ausgabe. `E/TachyonSFX.cpp:1219–1329` verändert beim Zeichnen auch Follow und kann Generate aufrufen. Deshalb kann Auslassen des Zeichnens die spätere Emission verändern. RenderBUF:1489–1506 durchläuft m_mapINST nach ID, mit Lebens- und Sichtprüfung. Keine separate globale Tiefensortierung in diesem Pfad. m_dwParticleNum zählt auch Kindanteile.
4. `E/TachyonSFX.cpp:284–294,482–633,1240` CSFX::ApplyTexture und Render wählen animierte UVs, Mips, Objekte, verschachtelte Effekte oder kameraorientierte Texturstrips. Modulate, Blend und Tiefe greifen über `E/TRenderBGFX.cpp:3835–3862`. `E/TachyonSlashSFX.cpp:145–222,275–313` zeichnet aus begrenzter Pivot-Historie zwei Strips für Tiefe und Farbe. `C/TClientGame.cpp:3524,4707–4838` RenderTNUMBER, CalcTOBJDamage und CalcTOBJHit liefern Feedback. Keine allgemeine Kopplung an dynamische Lichtquellen belegt.
5. `E/TachyonSFX.cpp:1008–1015,1392–1454,1508–1518` skaliert positive Emissionszahlen auf mindestens eins, nutzt Sichtbereich mit Pauschalradius 10 und Kameraabstand. `C/TSystemSettingFrame.cpp:160` und SetOptionLOD ordnen 2/1/0 den Stufen 1/3/6 zu. RenderBUF erhält halbe Cull-Distanz. Viele kleine Emitter können selbst bei niedrigem Preset teuer bleiben.

## PROPOSED · Kampfprioritäten

Klasse|Beispiele|Regel und Prüfgröße
---|---|---
A unverzichtbar|Gefahrenboden, CC, Zielindikator, eigene Cast-Rückmeldung|reservierte Kapazität, vollständige Dauer und räumliche Kontur im Referenzvergleich
B Treffer und Zustände|Schaden, Buffbeginn, Projektil und gegnerischer Cast|Anzahl dekorativer Kinder begrenzen, erste und letzte lesbare Phase erhalten
C Schmuck|Glitzer, Ausrüstungsaura, Rauch, Funken|zuerst Entfernung, projizierte Fläche und gleichzeitige Emitter begrenzen, Hysterese gegen Flackern

Zuerst erzeugte, lebende, sichtbare und gezeichnete Instanzen sowie Pixelkosten getrennt messen. Stabile Kompaktierung und später Pool mit vollständigem Reset. Emission von Darstellung nur mit Replays der heutigen Sichtbedingungen lösen. Anschließend zusammenhängende additive Quads gleichen Materials bündeln, Alpha-Gruppen getrennt stabil sortieren. Soft Particles brauchen abtastbare Tiefe, Verzerrung eine separate Szenenfarbe, bessere Trails zeitlich gleichmäßige Pivot-Proben. Effektlichter erst nach Lichtauswahl mit harter Priorisierung. GPU-Partikel nur für unabhängige Klasse C mit CPU-Rückfall und eigenem Speicherlimit. Keine Reduktion der Skill- oder Netzwerkereignisse. Siehe [14 · Performance und Speicher](14_PERFORMANCE_ANALYSIS.md) und [21 · Benchmarkplan](21_BENCHMARK_PLAN.md).

[Übersicht und Pfadschlüssel](README.md)
