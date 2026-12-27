# Erster Implementierungsauftrag · D01

**Zur späteren Verwendung. In Phase 0 nicht ausgeführt.** Der folgende Abschnitt ist als eigenständiger Auftrag formuliert.

---

Arbeite im OSIRIS-Repository unter Windows. Implementiere ausschließlich eine verlässliche globale GPU-Zeit in der bestehenden bgfx-Diagnose. Lies zuerst den lokalen Status, bewahre fremde Änderungen und prüfe die Quellstellen gegen den aktuellen Stand. Referenz des Audits ist `aa8359ee70db775ec931c4faa22cf2eb26e9a157`.

## Befund und Umfang

In `Lib/Own/Engine Lib/Engine Lib/TRenderBGFX.cpp` gibt CTRenderDeviceBGFX::Present (2094–2124) die bisherigen Textzeilen aus, ruft bgfx::frame und danach UpdatePerf auf. UpdatePerf (3993–4098) bildet Fenster von etwa einer halben Sekunde. Es addiert in 4007–4008 gültige GPU-Dauern, teilt in 4039–4041 durch die Anzahl aller CPU-Intervalle und erkennt wiederholte Resultate nicht. TPERFSHOW (4393–4409) enthält den Zustand je Gerät. `Lib/3rdParty/bgfx.cmake/bgfx/include/bgfx/bgfx.h:1133–1148` enthält gpuTimerFreq, gpuTimeBegin, gpuTimeEnd und gpuFrameNum. D3D11 liefert Query-Ergebnisse asynchron, siehe `Lib/3rdParty/bgfx.cmake/bgfx/src/renderer_d3d11.cpp:6319–6377,7792–7801`.

Ändere nur diesen globalen GPU-Teil des Adapters. Eine kleine isoliert testbare Rechenhilfe mit Testdatei ist zulässig, wenn sie ohne neue Abhängigkeiten auskommt. Keine Änderung an vendortem bgfx, Shadern, Gameplay, Server, Konfiguration, Buildskripten oder Game. Keine Änderung der View-Zeitberechnung, der Frame-/Submit-/Game-Werte oder der Aufrufreihenfolge. Kein zusätzlicher Present, kein Warten auf die GPU und keine Datei-I/O im Framepfad. CTachyonWnd::DrawFPS nicht aktivieren.

## Sollverhalten

1. Verwende den vorhandenen Stats-Zugriff. Das erste Present setzt wie bisher nur die Zeitbasis. Zähle ein Ergebnis nur mit positiver Frequenz, Ende größer als Beginn und einer neuen gültigen GPU-Frame-ID. Ein ungültiges Ergebnis darf die ID nicht verbrauchen.
2. Halte pro Gerät explizit fest, ob bereits ein gültiger Wert vorliegt. ID 0 ist gültig. Unterdrücke gleiche und veraltete IDs im laufenden monotonen Frame-Strom, berücksichtige den 32-Bit-Überlauf. Verwende keine unbeschränkt wachsende Historie. Erhalte die zuletzt akzeptierte ID über Statistikfenster hinweg. Prüfe Reset (2075–2089) gegen echte Geräte-Neuerzeugung. Bei neuem Gerät beginnt der Zustand leer. Ein bloßer Größenwechsel darf dieselbe alte Messung nicht erneut zählen.
3. Addiere je gültigem Ergebnis die Differenz in Millisekunden mittels Gleitkommarechnung. Teile ausschließlich durch die Anzahl angenommener Ergebnisse. Gib in der vorhandenen ersten Zeile den Mittelwert mit zwei Nachkommastellen und die Zahl gültiger GPU-Messungen im Verhältnis zu beobachteten CPU-Intervallen aus. Bei null gültigen Messungen beispielsweise `gpu n/v (0/12)`. Die Quote ist eine Stichprobenangabe ohne Zuordnung zum selben CPU-Frame. Beachte die 200-Byte-Zeile und begrenze die Formatierung.
4. Setze nur Fenstersumme und Fensteranzahl gemeinsam mit dem bisherigen Zeitfenster zurück. Behalte den Diagnosezeitpunkt und alle anderen Zähler bei. Kein globaler statischer Zustand. Dokumentiere die Semantik in einem kurzen Kommentar.

## Tests und Build

Prüfe die tatsächliche Berechnung mit einem kleinen deterministischen Test ohne Spielstart. Verwende die produktive Rechenhilfe im Test. Lege neue Testartefakte nur im isolierten Buildbereich an, sofern keine passende Testsuite existiert. Dokumentiere den genauen Testbefehl.

- Nach der initialen Zeitbasis bei 1.000 Hz vier Intervalle mit ID 0 und 4 Ticks, erneut 0 und 4, ID 1 ohne gültiges Intervall, ID 2 und 8. Erwartet 6,00 ms aus 2/4. Folgendes Fenster nur ID 2 ergibt n/v und 0/1.
- Frequenz null, Ende gleich Beginn und Ende kleiner als Beginn liefern keine Messung. Eine spätere gültige Messung derselben zuvor ungültigen ID zählt. Bei allen gültigen fortlaufenden Ergebnissen alter und neuer Mittelwert gleich.
- Wiederholte ID über Fenstergrenze, verspätete ältere ID, Wechsel 0xFFFFFFFF auf 0, Größen-Reset und frisches Gerät. Keine Division durch null, kein Pufferüberlauf. CPU-Spalten für dieselben Zeitwerte unverändert.

Der geprüfte Standardweg `Client/build.ps1 -Preset msvc-x86` verwendet den bestehenden Buildordner. Dieser war mit Deployment ON konfiguriert. Verwende stattdessen in einer **x86 Visual-Studio-Developer-PowerShell mit x64-Host** aus dem Repository-Stamm ein frisches Verzeichnis und das bestehende Preset wie folgt.

```powershell
$buildDir = Join-Path (Get-Location) ("build\audit-d01-" + [guid]::NewGuid().ToString("N"))
$before = (Get-FileHash -LiteralPath 'Game/TClient.exe').Hash
Push-Location Client
try {
    cmake --preset msvc-x86 -B "$buildDir" -DTCLIENT_DEPLOY_TO_GAME=OFF
    if ($LASTEXITCODE -ne 0) { throw "Konfiguration fehlgeschlagen" }
    if (-not (Select-String -Quiet -LiteralPath (Join-Path $buildDir 'CMakeCache.txt') -Pattern '^TCLIENT_DEPLOY_TO_GAME:BOOL=OFF$')) { throw "Deployment nicht ausgeschlossen" }
    cmake --build "$buildDir" --target TClient
    if ($LASTEXITCODE -ne 0) { throw "Build fehlgeschlagen" }
} finally {
    Pop-Location
    if ((Get-FileHash -LiteralPath 'Game/TClient.exe').Hash -ne $before) { throw "Referenzdatei verändert" }
}
git status --short
```

Kein -Deploy, -Clean, Shader-Neubau, Start von Client oder Diensten, Commit oder Push. Melde fehlende Voraussetzungen konkret. Ein Live-Abgleich des Overlays gehört in einen später freigegebenen Lauf.

## Abnahme und Rückfall

Liefere den engen Diff, Testergebnisse einschließlich ID-Folge und Fensterwechsel, Buildstatus, Pfad des separaten Outputs und Nachweis des unveränderten Game-Hashes. Kennzeichne nicht geprüfte Backends. Bei Fehlschlag nur die für D01 neu hinzugefügten Änderungen hunkweise rückgängig machen, keine vorhandenen Änderungen zurücksetzen. Der Referenzclient bleibt der Rückfall. Keine weiteren Maßnahmen aus dem Audit ausführen.

[Übersicht und Pfadschlüssel](README.md)
