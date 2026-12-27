# Prüfprotokoll · Phase 0

Basis am 26.12.2026 laut Arbeitskontext · `aa8359ee70db775ec931c4faa22cf2eb26e9a157`. Untersucht wird der lokale Arbeitsbaum einschließlich der vorhandenen Artefakte. Anfangsstatus `git status --porcelain=v1 -uall`, jeweils ` M`

- `Game/config.ini`
- `WEB/public/diff.json`
- `WEB/public/missing-mountpet-items.sql`
- `WEB/public/missing.json`
- `WEB/public/mounts.json`

## Meilensteine

1. Auftrag und Ausgangsstand erfasst. Kein früheres Auditverzeichnis vorhanden. Schreibbereich ausschließlich dieser neue Ordner.
2. A/B · Projektgrenzen, Presets, CMake-Ziele, Compose und Cache geprüft. Der lokale Cache hat Deployment aktiviert. Kein Build gestartet.
3. C/K · Einstieg, Ereignisschleife, Ladebefehle und Shutdown verfolgt. MOVE, ACTION, SKILLUSE und FINISHSKILL gegen .NET abgeglichen. Projektregister und Artefaktvergleich abgeschlossen.
4. D/E · Gerätepfade, Renderfolge, Shaderquellen und eingebettete Varianten geprüft. Gegenprüfung der GPU-Timer zeigt ein Risiko für die Mittelwertbildung.
5. F/G · Eingabe, Haupt- und Teilpose, Trefferpfade, Kollisionsantwort und Netzkorrektur verfolgt. Picking und Marker als Schutzgrenzen festgehalten.
6. H/I/J · Unit- und Archivpfade, Viewer-Abhängigkeiten, Emission und LOD eingeordnet. Vorhandener rein speicherbasierter TIF-Roundtrip auf Game/TClientCmd.tif byteidentisch.
7. L · Vorhandene Profiler, Timerlieferung in den Backends, Allokationen und Skalierungsrisiken abgeglichen. Benchmarkplan mit getrennten Sollwerten erstellt. Keine FPS-Messung.
8. M/N/O · Strategien gewichtet, 40 Arbeitspakete mit Aufwand und Rückfall geplant, 18 Kandidaten für frühe Versuche priorisiert.
9. Qualitätssicherung · Entscheidungsgrundlagen, 28 Dokumente, Quellanker, zehn Diagramme und Git-Ausgangslage gegengeprüft. Statische Phase abgeschlossen, Laufzeitfragen ausdrücklich offen.

## Abdeckung

Die Stufen „Pfad geprüft“, „Stichprobe“, „Inventar“ und „nicht geprüft“ bezeichnen die Tiefe der statischen Untersuchung. Auch „Pfad geprüft“ ist keine Vollrevision des Moduls.

Bereich|Stufe|Was geprüft wurde|Grenze
---|---|---|---
A · Git, Lösungen und Projektdateien|Inventar und XML-Auswertung|9.231 Pfade, alle versionierten Eigenlösungen, .vcxproj und .csproj sowie Quellstatistik|keine Gesamtanalyse jeder Funktion
B · Client-CMake, Presets und Cache|Pfad geprüft|Ziele, Linkbibliotheken, Compiler, Deployment, PE-Metadaten|kein Neubau, keine Portfreigabe
B · native Alternativlösungen und Skripte|Stichprobe|MSBuild-Abweichungen, Installer, Legacy- und Hilfsziele|kein Installations- oder Publish-Test
C · App, Fenster und Gerät|Pfad geprüft|Start, Eventloop, Sessionpolling, Loader, Frame, Reset und Abbau|kein Trace konkurrierender Aufrufe
D/E · bgfx und Shader|Pfad geprüft und Inventar|Gerät, Submission, Buffer, Views, aktive .sc, Headerdeklarationen, 27 alte Shaderressourcen|keine Neukompilierung, kein Capture
D · nativer D3D9-Weg|Stichprobe|Geräteauswahl, Shader und VTF, Projektgrenze|keine vollständige visuelle Parität
F/G · Figuren und Physik|Pfad geprüft|Eingabe, Aktion, Unteraktion, Marker, Haut, Picking, Höhen, Kollision, Reiten|keine vollständige Skill-, Rig- oder Klassenmatrix
H · Welt|Pfad geprüft|Unit, Sichtlisten, BSP/PVS, Terrain, Wasser, Nebel, Himmel|keine Sichtprüfung aller Regionen
I · Loader, Daten und Werkzeuge|Pfad geprüft und Stichprobe|Index- und Packleser, Referenzauflösung, Konverter, UI-Codec, lokaler TIF-Test|keine vollständige Inhaltsvalidierung oder DCC-Linkprobe
J · Effekte|Pfad geprüft|Emissions-, Lebenszeit-, Blend-, Trail- und Feedbackweg|keine Effektbibliothek einzeln abgespielt
K · TMapSvr.Net|Pfad geprüft|Enter, MOVE, Aktion, Skill und Schaden, Timer, Queue, Hostrollen, Testquellen|keine Interoperabilitäts- oder Lastprobe
K · Login und World|Stichprobe|Routing, Handshake und Worker|keine Gesamtprüfung ihrer Fachlogik
K · Patch, Control, Bot, native Server|Inventar und Stichprobe|Compose-Kontexte, SDKs und Lösungen, Aktivitätsabgrenzung|keine Betriebsprüfung
L · Leistung|Pfad geprüft|Laps, Timerauswertung, Speicher- und Synchronisationspfade|keine GPU-, FPS-, Last- oder Langzeitmessung
M–O · Planung|Bewertung|vier Optionen, 40 Pakete, 18 frühe Versuche|Schätzungen ohne Projekthistorie zur Kalibrierung
TCML, TChart, TComp, HwidLib, Audio, Launcher|Stichprobe|Anbindung, UI- und Ressourcengrenzen|nicht jede Dialog-, Audio- oder Launcherfunktion
WEB, Database, Drittanbieter|Inventar und Stichprobe|Manifeste, Betriebsgrenzen, spezifische bgfx-Timerquellen|keine allgemeine Fremdcode- oder Datenprüfung
Sicherungsinhalte, Zugangsdaten, produktive Dienste, externe Installationen|nicht geprüft|bewusst außerhalb der Analyse|keine Aussage darüber

## Abschlusskontrolle

- Projektregister gegen lokale Pfade geprüft. Quellenangaben in Codeformat mit Pfadkürzeln aufgelöst, Zeilengrenzen geprüft und zentrale Stellen erneut gelesen. Klassen und Methoden über Symbolsuche gegengeprüft. CTRenderDeviceBGFX ist lokal in `E/TRenderBGFX.cpp:1926` definiert. Suchtreffer ersetzen keinen Compilerlauf.
- Gegenproben betreffen insbesondere das von m_bGPUSkinReady unabhängige B4-Skinning, deaktivierte Impostoren, den ungebundenen Wasserpfad, GPU-Samplezähler, Ladebild-Present und die Einbindung der .NET-Dienste. Keine Gleichsetzung von vorhandenem Projekt und aktivem Dienst.
- Interne Links, Tabellenbreiten, Codeblöcke und Mermaid-Knoten und -Kanten strukturell geprüft. Der Abhängigkeitsgraph umfasst 40 Knoten und 67 Kanten ohne Zyklus. Kein Mermaid-Renderer ausgeführt. Die optische Diagrammanordnung bleibt ungeprüft.
- Git-Abgleich mit dem Anfangsstatus ergibt dieselben fünf vorhandenen Änderungen außerhalb dieses Ordners. Nur die 28 neuen Markdown-Dateien im Audit kamen hinzu. Beide EXE-Hashes stimmen bei der Abschlussprüfung weiter überein. Kein Build, Commit, Push, Client- oder Dienststart. Keine Änderung an Produktionsquellen, vorhandener Konfiguration oder Daten.
- Offene Nachweise stehen in [22 · Technische Schulden und offene Fragen](22_TECHNICAL_DEBT.md). Die Aussagen beschränken sich auf den lokalen Stand und die geprüften Pfade.

[Übersicht und Pfadschlüssel](README.md)
