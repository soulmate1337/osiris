# Risikoregister

INFERRED · Eintritt und Schaden sind qualitative Prioritäten, keine gemessenen Wahrscheinlichkeiten. H hoch, M mittel, N niedrig. Die Rollen bezeichnen Verantwortung im späteren Versuch.

ID|Eintritt / Schaden|Auslöser und Beleg|Frühwarnsignal und Prüfung|Verantwortung und Rückfall
---|---|---|---|---
R01|H/H|lokaler Deployment-Cache, [03 · Build und Plattformen](03_BUILD_AND_PLATFORM.md)|TCLIENT_DEPLOY_TO_GAME=ON oder Game-Ausgabe im Ziel|Build, nur neues Verzeichnis und explizites OFF
R02|H/H|fehlende oder wiederholte GPU-Werte, R:4007–4041 in [14 · Performance und Speicher](14_PERFORMANCE_ANALYSIS.md)|weniger eindeutige GPU-IDs als Intervalle|Diagnose, D01 und fehlende Werte ausweisen
R03|M/H|Skillmarker lesen Keyzeit und Ping, [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md)|andere Paketreihenfolge bei Anzeigewechsel oder Abbruch|Gameplay, Originalzeiten und Marker beibehalten
R04|M/H|HitTest nutzt m_pBone, [07 · Figuren, Ausrüstung und Picking](07_CHARACTER_SYSTEM.md)|Klick- oder Trefferabweichung bei IK|Animation, kosmetische Kopie verwerfen
R05|H/H|geteilte Clipzeiten und statischer Scratch bei Jobs, [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md)|zwei Instanzen ändern die Pose wechselseitig|Engine, serieller Weg bis isolierter Zustand belegt
R06|M/H|m_cs um MainProc, Lade- und Reset-Events, [04 · Engine, Start und Frameablauf](04_ENGINE_ARCHITECTURE.md)|lange Wartezeit, Schwarzbild nach Umschalten|Plattform, bisherige Übergabe und Join-Reihenfolge
R07|M/H|x86 und CPU/GPU-Kopien, [14 · Performance und Speicher](14_PERFORMANCE_ANALYSIS.md)|Commit steigt, zusammenhängender Adressraum sinkt|Speicher, Uploadgrenze, alte Assetstufe und x64-Paritätsprüfung
R08|M/H|DWORD in Pointerfeldern, [03 · Build und Plattformen](03_BUILD_AND_PLATFORM.md)|abweichende ID oder Teile nach x64-Wechsel|Assets, x86 und Ursprungsdaten erhalten
R09|M/M|View-Index sättigt bei 255, [05 · Renderpipeline](05_RENDERING_PIPELINE.md)|View-Überlauf bei UI- oder Zielwechsel|Rendering, Zusatzpässe umgehen
R10|M/M|hohe Licht-IDs fehlen im festen Bereich, [18 · Frühe Verbesserungen](18_QUICK_WINS.md)|ein aktives Licht mit ID 9 bleibt dunkel|Rendering, altes Mapping bis bestätigtem Test
R11|H/H|Partikelerzeugung beim Zeichnen, [12 · Partikel und Effekte](12_PARTICLES_AND_EFFECTS.md)|fehlende Warnfläche oder verzögerter Burst|VFX, Prioritätsklasse A erzwingen und neue LOD deaktivieren
R12|M/H|Farb- oder Mipumstellung bei Altmaterial, [06 · Shaderinventar und Funktionsmatrix](06_SHADER_AUDIT.md)|UI-Differenz, dunkle Haut oder Kachelnaht|Technische Art, pro Material Altpfad
R13|M/H|Client als Monsterhost und direkte MOVE-Korrektur, [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md)|geänderte Wege oder Meldungen bei Fern-LOD|Netzwerk, visuelle Reduktion aus, Originalticks
R14|M/H|SingleReader und Fanout, [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md)|Timerverzug trotz stabiler Framezeit|Server, Queue und Laufzeit isolieren, keine Protokolländerung
R15|M/H|synchrones LoadUNIT und veraltete Aufträge, [10 · Terrain und Welt](10_TERRAIN_AND_WORLD.md)|falsche Objekte nach schnellem Teleport|Welt, Generation prüfen und synchron laden
R16|H/M|neues Material ohne ausreichende Maps, [11 · Assets und Werkzeuge](11_ASSET_PIPELINE.md)|ein gutes Muster, hoher Aufwand je Kostüm|Art, Stichprobe verschiedener Rigs vor Serienfreigabe
R17|M/M|MSBuild und CMake laufen auseinander, [03 · Build und Plattformen](03_BUILD_AND_PLATFORM.md)|fehlendes Symbol oder andere Backendwahl|Build, dokumentierten CMake-Weg festhalten
R18|M/H|unvollständige PvP-Messung, [21 · Benchmarkplan](21_BENCHMARK_PLAN.md)|Viewer schnell, integrierter Kampf langsam|Technische Leitung, Investition erst nach P100/P200 freigeben

**Stoppkriterien** · geänderte logische Position, abweichende Paket- oder Markerfolge bei gleichen Eingaben, verschwundene Gefahrenanzeige, wachsende Live-Ressourcen nach wiederholtem Abbau oder Schreibzugriff auf den Referenzclient. Bildgewinn kompensiert diese Fehler nicht. Bei fehlenden GPU-Daten bleibt der Lauf für GPU-Aussagen offen.

[Übersicht und Pfadschlüssel](README.md)
