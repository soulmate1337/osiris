# Technische Schulden und Untersuchungsgrenzen

VERIFIED · Die Codebelege beschreiben den Ausgangszustand. Die Reihenfolge für den Abbau ist PROPOSED. Keine automatische Korrektur.

Schuld und Beleg|Warum sie Folgekosten verursacht|Kleinster tragfähiger Schritt und Nachweis
---|---|---
Zwei native Buildwahrheiten, `E/Engine Lib.vcxproj:406` und `E/CMakeLists.txt:49–104`|gleicher Projektname kann anderen Renderer und andere Quelldateien meinen|Buildmatrix mit Linkmanifest, D3D9-Referenz erst nach eigener Prüfung bezeichnen
Deklarierte und tatsächliche Fähigkeiten, `E/TRenderBGFX.cpp:2072,2166,2496`|GetAvailableTextureMem gibt festen Wert zurück, Gamma- und Softwarevertex-Aufrufe spiegeln keinen vollständigen Gerätezustand|Fähigkeiten aus realem Backend und probiertem Ziel ableiten, vorgetäuschten Wert nicht zur Budgetierung einsetzen
Implizite Draw-Verträge, `E/TRenderBGFX.cpp:3152,3265,3306`|Zustand lebt über Aufrufe, erfolgreicher Rückgabecode auch bei Skip|D02 und D04, explizite Passgrenzen und Fehlersummen vor neuen Materialien
Generierter Shaderheader, `E/shaders/CompileShaders.cmake:123`|Quelländerung kann vom eingebetteten Stand abweichen|D05, isolierte Reproduktion mit Profil-, Versions- und Bindingvergleich
Mutierende Ressourcen, `E/TachyonObject.cpp:973` und `C/TClientObjBase.cpp:6396`|gemeinsame Clipzeit behindert parallele Auswertung|lokale Zeitparameter und Scratch, Test mit vertauschter Instanzreihenfolge
Frame und Spielzeit verzahnt, `C/TClientGame.cpp:1363–1464`|Auslassen von Render beeinflusst Simulation, ganzzahlige Restzeiten|D03, erst Ereignisvergleich mit identischer Schrittfolge, dann Trennung
Anzeige beeinflusst Zustand, `E/TachyonWnd.cpp:230` und `E/TachyonObject.cpp:980`|eine Diagnoseoption kann die untersuchte Größe beeinflussen|mit und ohne Anzeige prüfen, eventuelle Entkopplung als separates Gameplaythema
Globale Besitzkonventionen, `E/TachyonWnd.cpp:92–164` und `E/TachyonRes.cpp:724`|mehrere Teilsysteme teilen Gerät und manuelle Locks|Abbaureihenfolge und Referenzsaldo über Viewerwechsel beobachten
Datenmodell und Zeiger vermischt, `E/TachyonRes.cpp:1942,2254–2273`|Portierung und Fehlermeldungen erschwert|IDs vor Auflösung getrennt validieren, negative Testdaten im Viewer
Emission im Render, `E/TachyonSFX.cpp:1290–1329`|Culling und Effektzeit beeinflussen sich|erst reproduzierbare Sichtfolge, dann getrennte Update- und Ausgabeschritte
Historische Alternativen, `E/TachyonWater.cpp:616` und `C/TClientGame.cpp:2746`|bloße Fundstellen überschätzen aktive Features|Buildlisten und Laufzeitbedingungen mitführen, kein Aufräumen ohne Bildvergleich

## UNKNOWN · Was eine spätere Prüfung entscheiden muss

- **Build und Laufzeit** · Herkunft des vorliegenden PE, tatsächliches Backend, verfügbare Caps, DPI/IME, Laufzeit-DLLs, Kompilierbarkeit der MSBuild-, x64-, SDK-freien und Linux-Wege, macOS-Fenster und Shader. Mit separaten Buildbäumen und Startprotokoll prüfen.
- **Bild** · aktiver Materialmix, echte Anzahl betroffener Licht-IDs, Mipqualität, Wasser-Zustand, View-Sättigung, Farbräume, Altshader-Parität. Vergleichsbilder des unveränderten Clients und Render-Captures erforderlich.
- **Figuren** · reale Verteilung von Rigs, Gewichten, Pivots, gleichzeitig geteilten Clips, Art-Rechten je Testbestand und tatsächlichen Markerzeiten bei Ping. Viewer plus Spielvergleich vor jeder Übernahme.
- **Welt** · Vegetationskennzeichnung, Wetterabdeckung, Tageszeitlogik außerhalb des untersuchten Wegs, Formatvarianten und originale Produktionswerkzeuge. Pro Region und Versionsfamilie eine freigegebene Probe prüfen.
- **Skalierung** · GPU-Zeitabdeckung, CPU-Spitzen, Overdraw, Abrufhäufigkeit, Fragmentierung, Queue-Wachstum, Live-Dienststand und Netzlatenzen. Die Matrix in [21 · Benchmarkplan](21_BENCHMARK_PLAN.md) liefert das Untersuchungsdesign.
- **Grenze** · Kein vollständiger Beweis für alle Handler, Skripte oder Fremdbibliotheken. Keine Aussage über Produktionssicherheit, DB-Inhalte oder Angriffe. Abdeckung in [00 · Fortschritt, Abdeckung und Abschlusskontrolle](00_PROGRESS.md).

[Übersicht und Pfadschlüssel](README.md)
