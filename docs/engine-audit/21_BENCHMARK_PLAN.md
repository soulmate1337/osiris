# L · Reproduzierbarer Benchmarkplan

**PROPOSED · noch nicht durchgeführt.** Ein Viewer isoliert die Darstellung, ein später autorisierter Testclient prüft die gesamte Schleife. Getrennte Berichte führen. Der Viewer misst keine echte Serverlast.

## Versuchsaufbau

1. Referenzrechner mit CPU, GPU, VRAM, RAM, Betriebssystem, Treiber, Energieprofil, Displayfrequenz und Hintergrundlast protokollieren. Commit, Arbeitsbaum, Compiler, Architektur, Binär- und Szenenhash, Einstellungen, tatsächliches getRendererName, Swapchain, VSync, DPI, FOV, UI und Nebel speichern. Basis msvc-x86 Release, danach x64 separat. Kein D3D9/bgfx-Mischvergleich.
2. Ausgangsauflösung 1920 × 1080, VSync aus, keine künstliche Begrenzung, Testbits 0. Separat lokales Fensterformat, 1440p und 4K sowie 100/150/200 % UI-Skalierung und VSync an prüfen. Gleiches Preset und identisches Overlay bei A/B. Kein Wechsel der FPS-Anzeige mitten im Lauf, siehe [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md).
3. Versioniertes Manifest mit freigegebenen Asset-IDs, fester Kamera, Starttransform, Zeitleiste, Eingaben, Zufallsfolge und Ausrüstungslisten. Figuren im Raster vor der Kamera, Sichtbarkeit durch gezählte Figuren und Referenzbild prüfen. Pro Größe ein homogener und ein gemischter Satz. Kamera für beide Builds gleich. Gameplay-Gegenprobe mit aufgezeichneten anonymisierten Ereignissen, keine Live-Last auf Produktion.
4. Je Kombination 30 s aufwärmen, 120 s messen, fünf Wiederholungen in wechselnder A/B-Reihenfolge. Erste Begegnung separat protokollieren. Kaltstart mit neuem Prozess und dokumentiertem OS-Cache-Zustand, Warmdurchlauf derselben Route. Keine Systemcaches manipulieren. Absturz, Gerätverlust, falsche Figurenanzahl oder fehlende Messquelle als fehlerhaften Lauf kennzeichnen.
5. Rohdaten je Frame mit CPU-ID, Present-Abstand, Abschnitten, GPU-ID und Gültigkeit. Verteilungen aus Einzelwerten pro Lauf, Median und Spannweite der fünf Läufe berichten. p50/p95/p99, Maximum, Anteil über Budget, längste Folge und niedrigste FPS im rollenden Sekundenfenster. CPU und GPU überlappen, deshalb getrennt ausweisen. Keine Perzentile aus dem Halbsekundenoverlay ableiten.

Szenencode|Ablauf|Entscheidende Größen
---|---|---
C1, C10, C50, C100, C200, C300|exakt 1, 10, 50, 100, 200 oder 300 sichtbare Figuren, je 40 s Idle, synchrones Laufen, versetzte Angriffe|Zeit je zusätzlicher Figur, Pose-/Drawzahl, Paletten, Texturen
P100, P200, P300|alle zwei Sekunden gleicher markierter Skill-Burst, alle zehn Sekunden gleichzeitiger Spitzenburst, Fern- und Nahkämpfer gemischt|Schadensmarker, Lesbarkeit, ausgelassene Draws, GPU- und CPU-Spitzen
Stadt|festgelegter Platz mit 100 Figuren, Namensschildern, Händlern, geöffnetem UI und Kameraschwenk|Texturhandles, UI-Zeit, Namen, Sichtwechsel
Weite|gleicher Aussichtspunkt mit Basissichtweite und höchstem unterstütztem Wert, vollständige Drehung|Kandidaten, sichtbare Blöcke, LOD-Sprünge und Overdraw
Route|fünf Minuten über Unit-Grenzen, BSP-Wechsel, Wasser und Teleport, fünfmal wiederholen|I/O, Locks, p99, verzögerte Objekte, Uploadbursts
Dauer|vier Stunden abwechselnd Stadt, Kampf und Route, alle 15 min gleicher Ruhepunkt|Commit, Handle- und Heaptrend nach Freigabe, Frametimedrift

### Vorläufige Ziele des Auftrags

Normal 120 FPS ≈ 8,33 ms, Stadt und 100er-Kampf 60 FPS ≈ 16,67 ms, 200er-Kampf 45 FPS ≈ 22,22 ms, Extremfall mindestens 30 FPS ≈ 33,33 ms. **Vorgeschlagene Bewertung** · p95 gegen das Szenenbudget, p99 und jede Überschreitung separat ausweisen. Für das Extremminimum zusätzlich jedes Sekundenfenster und jeden Frame über 33,33 ms melden. Ein gutes Perzentil beweist kein durchgängiges Minimum. Vor Hardwarefestlegung keine Lieferzusage.

### Werkzeuge und Abnahme

`E/TPerfLap.h` und UpdatePerf für Orientierung. Für Windows PresentMon oder ETW/WPA für Frameabstände, Scheduling, Datei-I/O und Speicher, Visual Studio CPU-Sampling mit PDB, RenderDoc für D3D11/Vulkan/GL, PIX für D3D12, optional GPU-Herstellerprofiler. Verfügbarkeit und Capture-Kompatibilität vorab prüfen. Capture-Läufe von Zeitläufen trennen. Wenn Server separat geprüft werden dürfen, .NET-Zähler und Queue-Latenzen zeitlich zuordnen. D3D9 mit CPU-/Present-Trace und Bildreferenz separat behandeln.

Freigabe nur bei unveränderter Abfolge der Spielereignisse und bestätigter Bildlesbarkeit. Eine Optimierung muss die Wiederholstreuung übertreffen und darf p99 oder Speicher in einer anderen Pflichtszene nicht unerklärt verschlechtern. Bei Überlappung mehr Läufe statt Erfolgsmeldung. Siehe [14 · Performance und Speicher](14_PERFORMANCE_ANALYSIS.md) und [19 · Risikoregister](19_RISK_REGISTER.md).

[Übersicht und Pfadschlüssel](README.md)
