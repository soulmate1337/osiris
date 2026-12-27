# M · Strategieentscheidung

**Empfehlung A mit klarer Wechselbedingung zu B.** Der vorhandene Renderadapter bündelt echte GPU-Arbeit, das Assetformat hat nutzbare Leser, und große Teile der Spielregeln hängen an bestehenden Objekt- und Zeitpfaden. Ein neuer Materialweg kann zunächst nur eine kleine Gruppe übernehmen. Die stärkste Alternative ist ein größerer Austausch hinter einem stabilen Präsentationsvertrag. Siehe [05 · Renderpipeline](05_RENDERING_PIPELINE.md), [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md) und [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md).

## INFERRED · Gewichtung

Skala 1 ungünstig bis 5 günstig. Hohe Aufwandspunktzahl bedeutet geringeren Aufwand. Summe aus Gewicht × Punktzahl geteilt durch 100. Bewertet wird das Ziel eines spielbaren, kompatiblen MMORPG-Clients. Für C wird auch der Weg vom Visualisierungsversuch zur Integration bewertet. Kein Leistungsvergleich ausgeführter Engines.

Kriterium|Gewicht|A inkrementell|B Subsystemtausch|C UE5-Prototyp|D Eigenentwicklung
---|---:|---:|---:|---:|---:
Bildpotenzial|20 %|4|5|5|5
Gameplaykompatibilität|20 %|5|4|2|2
Entwicklungsaufwand|15 %|4|2|2|1
Leistung und Skalierung|15 %|4|4|3|3
Wiederverwendung|10 %|5|4|1|2
Wartbarkeit|10 %|3|4|3|2
Assetkompatibilität|5 %|5|4|2|2
Plattformpotenzial|5 %|3|4|5|4
Gewichtet von 5|100 %|**4,20**|**3,90**|**2,90**|**2,70**

Die Differenz A/B beträgt 0,30. Fällt A wegen nachgewiesener Draw- oder Synchronisationsgrenzen bei Leistung von 4 auf 2, herrscht Gleichstand. Ein weiterer Punkt Verlust bei Wartbarkeit würde B vorziehen. Der Versuch muss daher eine Entscheidung zwischen A und B ermöglichen.

## PROPOSED · Gleicher Prüfausschnitt

Jeweils eine autorisierte Figur mit Anbau, eine Terrainfläche, Kamera, Bewegung, ein Angriff und verifizierte Marker. Sichtbar bedeutet eine verbesserte Testszene, spielbar bedeutet diesen Ablauf mit bestehender Nachrichtenfolge, ohne Produktionsrollout. Spannen in Entwicklungstagen eines erfahrenen Vollzeitentwicklers ab Start, Art zusätzlich. Bei A ist das Spiel als Bestand bereits vorhanden. Die Zeit bezieht sich auf den verbesserten Ausschnitt. Bei C ist die Integration eine hypothetische Anschlussphase. Unsicherheit steigt mit dem Umfang des Ersatzes.

Aspekt|A|B|C|D
---|---|---|---|---
Technischer Einstieg|neuer opaker Pfad vor R:3932|Renderer und Pose hinter Frame-Daten ablösen|getrennter Testimport, zunächst offline|Gerät, Assetlaufzeit und Pose selbst aufbauen
Erstes sichtbares Ergebnis|7–20|25–70|12–40|45–120
Spielbarer Ausschnitt|25–65|100–240|180–420|260–600
Art-Tage für Ausschnitt|3–12|8–25|12–40|12–45
Code und Daten|CTachyonRes, UI, Spiel und IDs direkt|Loader und Spiel bleiben, Material und Pose benötigen Adapter|neue Importer, Rig- und Materialabbildung|Formate übernehmbar, neue Laufzeit und Tools
Spiel und Multiplayer|Marker weiter im Original|strikter Vertrag für Ereignisse und Picking|Spielschleife, Bewegungs- und Netzbrücke fehlen|Verhalten und Replikationsanbindung nachbauen
Leistung und PvP|bestehende Limits sichtbar, schrittweise Budgets|bessere Kontrolle über Gruppen und Jobs, Übergabekosten|Crowd-, Tick- und Effektkosten offen, P200 Pflicht|frei optimierbar, alle Lastpfade neu zu beweisen
Fehlersuche|A/B im selben Prozess, Altzustände bleiben|doppelte Posen und Ressourcen während Migration|zwei Werkzeugsätze und Zeitmodelle|kaum Referenzdiagnose außerhalb des alten Clients
Betrieb und Pflege|mittel, alter Adapter muss begrenzt bleiben|gute Trennung nach teurer Übergangsphase|Engine-Upgrades plus eigene Integrationsschicht|gesamte Plattform- und Toolpflege intern
Solo und KI-Unterstützung|gut für kleine prüfbare Änderungen und Vergleichstests|bedingt, KI für Adapter und Tests|gut für Bildprobe, schwach für Solomigration|schwach, KI ersetzt keine breite Validierung
Hauptrisiko und Rückfall|Zustandsvermischung, Materialflag zurück|Doppelbetrieb, alten Renderer bis Parität behalten|optischer Erfolg ohne Netzwerkparität, Versuch beenden|lange Lücke ohne spielbaren Ersatz, getrennt halten

## Zielbild für A und mögliche Grenze zu B

```mermaid
flowchart TD
  A[Unveränderte Sitzung und Gameplayticks] --> B[Logische Pose Marker und Picking]
  B --> C[Unveränderliche Daten je Frame]
  C --> D[Sichtliste und Budgets]
  D --> E[Optionale Darstellungspose und IK]
  E --> F[Material und Drawgruppen]
  G[Versionierte Zusatzdaten] --> F
  F --> H[Neuer opaker bgfx Pfad]
  F --> I[FFP für Bestandsinhalte]
  H --> J[Weltfarbe und Postprocessing]
  I --> J
  J --> K[UI und Präsentation]
  L[Replay und Messung] --- B
  L --- K
```

**Wechselbedingungen.** A weiterführen, wenn die Referenzszene sichtbar gewinnt, Paket- und Auswahltests bestehen und [21 · Benchmarkplan](21_BENCHMARK_PLAN.md) keine unvertretbaren Kosten zeigt. B prototypisieren, wenn getrennte Messungen trotz LOD und Bündelung wiederholt den gemeinsamen Adapter als Grenze zeigen oder sich neue Pässe nur mit Eingriffen in Gameplay realisieren lassen. C auf einen isolierten Bildvergleich begrenzen, wenn Art-Workflow oder Qualitätsziel nach dem Materialversuch unbefriedigend bleiben. D nur bei eigenständigem strategischem Bedarf und dauerhaft besetzter Werkzeug- und Plattformpflege. Kein neuer Server ist für diesen Vergleich erforderlich.

[Übersicht und Pfadschlüssel](README.md)
