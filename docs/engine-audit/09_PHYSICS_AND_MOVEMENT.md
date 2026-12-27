# G · Bewegungsmodell und kosmetische Physik

```mermaid
flowchart TD
  A[Steuerung und Aktion] --> B[Gerichteter Tick und Objektkeys]
  B --> C[ForecastHeight und Portal]
  C --> D[CheckCollision und Steigung]
  D --> E[CalcHeight Boden Wasser Landung]
  D --> F[Block und Positionsmeldung]
  F --> G[Map und Nachbarn]
  G --> H[Remote Korrektur und lokale Fortschreibung]
  E --> I[Weltmatrix und logische Pose]
  H --> I
  I --> J[Auswahl und Gameplay]
  I --> K[Darstellung]
```

## VERIFIED · Eigene Mathematik im geprüften Weg

- **A · Spielzustand.** `C/TClientGame.cpp:969–1072` integriert das Steuerobjekt, prüft Höhe, Portal, Kollision und Anstieg, korrigiert m_vWorld, rechnet bei Bedarf mit CalcTick(0) nach und meldet Block. Map übernimmt Zustands- und Sichtwechsel gemäß [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md). Eine unabhängige vollständige Serversimulation dieser Kurven ist nicht nachgewiesen.
- **B · Lokale Fortschreibung.** `C/TClientMoveObj.cpp:47–202,401–458` kombiniert acht Richtungen und Neutralstellung, Yaw/Pitch mit 1.800 Richtungseinheiten pro Umlauf, Rückwärtslauf, horizontale Richtungsvektoren und XZ-Differenz für m_fMoveSpeed. Ganze Tickhälften und Geschwindigkeitsrundung erklären eine mögliche Framerateabhängigkeit. Kein allgemeiner Beschleunigungsintegrator oder Rückspul-/Replay-System im Pfad gefunden. `C/TClientMoveObj.cpp:230–400,922` DoSLIDE, CheckFall, Sprung und Push. `C/TClientType.h:429` begrenzt die Slide-Zeit auf 220 ms.
- `C/TClientMAP.cpp:35–36` setzt m_fMoveBound auf 0,58 und m_fGravity auf 20. `C/TClientObjBase.cpp:6133–6192` ForecastHeight behandelt Höhe als h₀ + v·t − g·t²/2 mit Sonderfällen für Push und Fallschirm. `C/TClientMoveObj.cpp:461–692` CalcHeight verbindet Boden, Schwimmen/Tauchen, Lava, Flugbegrenzung und Landung samt Fallschaden. Reiterkopplung in `C/TClientPet.cpp:397–418`. Keine Umdeutung der Spieleinheiten in SI ohne Referenzmessung.
- `C/TClientChar.cpp:7` und `C/TClientObjBase.cpp:3340–3465,3750` zeigen Zylinder, Box und Polygone. `C/TClientMAP.cpp:1420–1499,3575–3602,3783` kombiniert Terrain und Objektböden, Treppensonderfälle mit m_bStair, bis zu zwei Kollisionsprüfungen und Geländegeometrie. `C/TClientPath.cpp:24–100` lädt Knoten, `C/TClientMAP.cpp:4138` FindPath, `C/TClientGame.cpp:6301` automatische Route. Keine Physik-Middleware in diesem Callgraph oder den Client-Linkzielen nachgewiesen.
- **C · Darstellungskorrektur.** `C/CSHandler.cpp:1504–1579,1582,8113` korrigiert direkt, Sprung und Teleport gesondert. PROPOSED · Differenz der alten und neuen Position nur für fremde Figuren im Renderzustand kurz abklingen lassen. Bei großer Differenz, Teleport, Mount, Tod, Verwandlung und Identitätswechsel sofort verwerfen. Namensschild und sichtbare Waffe zusammen führen. Auswahlabweichung als Freigabekriterium.
- **D · Skelett.** Objektkeys verändern den Weg, siehe [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md). **E · Sekundärbewegung.** Weder ein aktiver Constraint-Solver für Haare noch ein Stoffsystem im untersuchten Figurenpfad belegt. Ein Einstieg hinter der zweiten Pose vermeidet Eingriffe in die Bewegung.

## PROPOSED · Physikoptionen für den Viewer

Für alle Zeilen gilt ein rein lokaler Test. Keine Serveränderung und keine Replikation. CPU- und RAM-Angaben sind relative Hypothesen pro aktiver Figur, N/M/H = niedrig/mittel/hoch. Die Spalte Risiko nennt den möglichen Spieleinfluss bei einer fehlerhaften Trennung. Alle Adapter sind Vorschläge. P = separate Posekopie aus `C/TClientObjBase.cpp:6409–6447`, B = Basisfall `E/TachyonObject.cpp:1270–1333`, H = lesende Bodenabfrage `C/TClientMAP.cpp:1420`.

Option|Eingriff und Ort|Assetbedarf|CPU/RAM und Treiber|Risiko, Rückfall
---|---|---|---|---
Jolt|isoliertes CMake-Ziel, feste Teilschritte, P/B auf Körper abbilden|Körper, Gelenke, Maßstab|M–H/M, Kontakte|Drift, Adapter abschalten
PhysX|separate Szene im Viewer, Bindetransform P/B testen|Shapes und Limits|M–H/H, Szenenverwaltung|Plattformaufwand, Ziel entfernen
Bullet|lokale Welt, Matrixkonvertierung an P/B|Rig und Constraints|M–H/M, Solveriterationen|Achsenfehler, kinematische Pose
Federknochen|gedämpfte Winkel nach P/B, begrenzte Schritte|Pivot, Ruheachse, Winkel|N/N, je Bone|Clipping, Gewicht null
Verlet|Punktketten mit Distanzprojektion nach P/B|Knoten, Fixierung, Längen|M/N, Punkte × Iterationen|Instabilität, Reset auf Ruheform
Haar|Federn plus Kopfkapseln an P|Haarsträhnen-Rig und Kollisionsradien|N–M/N, Ketten|Gesicht verdeckt, starres Haar
Umhang|Verlet-Gitter mit Schulterankern|vereinfachtes Netz und Rückenform|M/M, Gitter|Wappen verdeckt, altes Teil
Stoff|lokales Constraint-Netz, Zuordnung auf Rendervertices|Simulationsmesh, Gewichte, Pin-Maske|H/H, Kollisionen|Durchdringung, gebackene Bewegung
Ausrüstung|kleine Gelenkwinkel in sichtbaren Attachments bei Render:2066|Pivot und Stopps|N/N, Anhänge|Trefferlesbarkeit, starrer Pivot
Fußplatzierung|H abfragen, Zweiknochen-IK in P/B|Beinkette, Fußsohle, Kontaktkurve|M/N, Bodenproben|Versatz, Gewicht null
Ragdoll|nur nach bestätigtem Tod, lokaler Körperverbund|Kapseln, Massen, Limits|H/M, Kontakte|Leiche und Ziel getrennt, Todesclip
Physical Animation|Regler gegen Referenzpose P/B, Impuls nur optisch|Gelenkgewichte und Dämpfung|H/H, Regler je Gelenk|Rückkopplung, Originalpose

Keine der Bibliotheken ist hier integriert oder gegeneinander gemessen. Erst Federkette, dann Verlet, eine Middleware erst bei Bedarf für Körperkontakte evaluieren. Pro Test gleiche Körperzahl, Schrittfolge, Kollisionspaare, Schlafzustand und Neustart vergleichen. Keine Rückgabe an m_vWorld, m_pBone, HitTest, Hoststeuerung oder Paketbau. Replizierter Knockback oder physisch wirksame Ragdolls wären ein neuer Auftrag mit Serverprüfung nach [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md).

[Übersicht und Pfadschlüssel](README.md)
