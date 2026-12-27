# Action-Kamera im Client

Erster Teststand für Schritt 1. Die klassische Steuerung bleibt der Standard.
Skillregeln, Protokoll und Mapserver bleiben unverändert. Ein Einzelzielangriff
braucht weiterhin ein gültiges Ziel.

| Eingabe | Funktion |
| --- | --- |
| Strg + Tab | Zwischen klassischer Steuerung und Action-Kamera wechseln |
| Strg + Umschalt + Tab | Zwischen präzisem Zielen und 0,5° zusätzlicher Toleranz wechseln |
| Mittlere Maustaste halten | Mauszeiger freigeben |
| Maus bewegen, Mausrad | Kamera drehen, zoomen |
| W, A, S, D | In Blickrichtung laufen, seitlich bewegen und rückwärts laufen |
| Linksklick | Klassenabhängigen Standardangriff starten |
| Rechtsklick | Zweiten Platz der Hauptleiste auslösen oder Bodenfläche abbrechen |
| F | Anvisierten NPC, Schalter oder tote Monster in der Nähe benutzen |
| Taste für Bodenfläche halten und loslassen | Vorschau platzieren und bestätigen. Escape bricht ab |

Der Client speichert den Modus und die Zielhilfe unter `[ActionCamera]` als
`Enabled` und `Assist` in der bestehenden Konfiguration. Die Zielhilfe bewegt
die Kamera nicht. Ein direkt erfasster Körper hat Vorrang. Die Vorschau
nutzt Objekt-ID und Typ getrennt von der klassischen Auswahl. Bei
vorgemerkten Einzelzielskills wird das Ziel vor Ausführung erneut aufgelöst.

## Prüfen

Für den Geometrietest in einer Visual-Studio-Entwicklerkonsole im Projektstamm
nach einem Clientbuild ausführen.

```powershell
cl.exe /EHsc /std:c++17 /W4 /WX /Fobuild/CameraAimTests.obj /Febuild/CameraAimTests.exe Client/tests/CameraAimTests.cpp
./build/CameraAimTests.exe
```

Der Test prüft die Geometrie und die Priorität der Treffer. Die folgenden
Situationen erfordern einen Spieltest.

- Kamera im Stand drehen, diagonal laufen, reiten und im engen Gang zoomen.
- Inventar und Charakterfenster öffnen, einzeln schließen, chatten und per
  Alt + Tab wechseln. Prüfen, ob Cursor und Kamera jeweils korrekt zurückkehren.
- Zwei Gegner hintereinander und nebeneinander anvisieren. Namensschilder,
  Deckung, unsichtbare Gegner und tote Monster gesondert prüfen.
- Auf A zaubern, Folgeskill auf B vormerken und zu C schwenken. B vor
  Ausführung entfernen. Der Folgeskill darf nicht auf C wechseln.
- Ziel außerhalb der Reichweite angreifen. Die Figur darf nicht loslaufen.
- Bodenfläche bestätigen, abbrechen und in den Himmel zielen. Kein vorheriger
  Bodenpunkt darf erneut verwendet werden.
- Gruppenheilung, Wiederbelebung und Standardangriffe mit gehaltenem
  Mausknopf prüfen. Anschließend zurückschalten und die klassische Belegung testen.

Noch offen sind die freie Tastenbelegung im Einstellungsmenü, Empfindlichkeit,
zeitliche Stabilisierung bei dicht stehenden Zielen und Messungen in großen Kämpfen.
