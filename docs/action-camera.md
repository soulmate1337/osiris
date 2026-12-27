# Action-Kamera im Client

Erster Teststand für Schritt 1. Die klassische Steuerung bleibt der Standard.
Skillregeln, Protokoll und Mapserver bleiben unverändert. Ein Einzelzielangriff
braucht weiterhin ein gültiges Ziel.

| Eingabe | Funktion |
| --- | --- |
| Strg + Tab | Zwischen klassischer Steuerung und Action-Kamera wechseln |
| Strg + Umschalt + Tab | Zwischen präzisem Zielen und 0,65° zusätzlicher Toleranz wechseln |
| Mittlere Maustaste halten | Mauszeiger freigeben |
| Escape | Systemmenü mit freiem Mauszeiger öffnen. Nach dem Schließen des letzten Fensters übernimmt die Action-Kamera wieder |
| Maus bewegen, Mausrad | Kamera drehen, zoomen |
| W, A, S, D | In Blickrichtung laufen, seitlich bewegen und rückwärts laufen |
| Pfeiltasten | Fadenkreuz um 1 Pixel verschieben, mit Umschalt um 10 Pixel |
| Strg + beliebige Pfeiltaste | Fadenkreuz zentrieren |
| Linksklick | Attack, beim Krieger Bold Hit. Eine offene Bodenfläche wird bestätigt |
| Rechtsklick | Zweiten Standardangriff starten oder eine offene Bodenfläche abbrechen |
| F | Anvisierten NPC, Schalter oder tote Monster in der Nähe benutzen |
| Taste für Bodenfläche halten und loslassen | Vorschau platzieren und bestätigen. Escape bricht ab |

Rechts nutzen Magier, Priester und Beschwörer Magic Attack, Bogenschützen
Mobile Shot und die übrigen Klassen Shoot. Beide Tasten sind unabhängig von
der Skillleiste. Die bisherigen Waffen- und Reichweitenregeln gelten weiterhin.

Der Client speichert unter `[ActionCamera]` den Modus, die Zielhilfe und die
Verschiebung zur Bildschirmmitte in `Enabled`, `Assist`, `OffsetX` und `OffsetY`.
Fadenkreuz, Zielstrahl und Bodenvorschau verwenden dieselbe Position.
Der weiße Bodenring markiert das Ziel der Lebensanzeige, auch während ein
Zauber auf ein anderes Ziel läuft. Die Zielhilfe bewegt die Kamera nicht.
Ein direkt erfasster Körper hat Vorrang. Die Vorschau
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
- Fadenkreuz in alle Richtungen bewegen, den Client neu starten und am
  versetzten Punkt ein Ziel und eine Bodenfläche anvisieren. Danach zentrieren.
- Beide Maustasten je Klasse mit leerem zweiten Hotbar-Platz und in
  unterschiedlichen Entfernungen testen. Wiederholungen beim Loslassen prüfen.
- Inventar und Charakterfenster öffnen, einzeln schließen, chatten und per
  Alt + Tab wechseln. Prüfen, ob Cursor und Kamera jeweils korrekt zurückkehren.
- Im klassischen Modus ein Ziel auswählen, zur Action-Kamera wechseln und
  Escape drücken. Das Menü muss sofort mit freiem Cursor erscheinen. Einstellungen
  öffnen und alle Fenster schließen. Die Kamera muss ohne Strg + Tab wieder reagieren.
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
