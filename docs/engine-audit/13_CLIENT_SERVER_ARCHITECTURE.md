# K · Wer entscheidet über Bewegung und Treffer?

VERIFIED · `docker-compose.yml:54–156` wählt TLoginSvr.Net, TWorldSvr.Net, TPatchSvr.Net, TControlSvr.Net und TMapSvr.Net. `Servers/TMapSvr.Net/Dockerfile:5–19` kopiert die .NET-Projekte und startet TMap.Server.dll, `Servers/TMapSvr.Net/TMap.Server/Program.cs:16` ruft host.Run. Die C++-Dienste aus `Servers/TServer.sln` sind Vergleichscode für diesen Weg. UNKNOWN · tatsächlich laufende Dienste, Patchstand und vollständige Featureparität.

```mermaid
flowchart LR
  A[Eingabe und lokale Bewegung] --> B[MOVE und JUMP]
  B --> C[MapService und MapGrid]
  C --> D[Nachbarn und Sichtwechsel]
  D --> E[CSHandler und entfernte Figur]
  F[Skillwunsch] --> G[Map prüft Kosten und Zeit]
  G --> H[SKILLUSE ACK und Clipauswahl]
  H --> I[Objektmarker oder Projektil]
  I --> J[FINISHSKILL oder DEFEND]
  J --> K[Map prüft Ziele und berechnet Schaden]
  K --> L[Status und visuelles Feedback]
  M[World Koordination] --- C
  N[Login] --> A
```

### Nachrichten und Folgen

Vorgang|Client|Map-Service in M/|Konsequenz
---|---|---|---
Positionsmeldung|`C/CSSenderAll.cpp:69`, `C/TClientGame.cpp:4229–4390`|`MapService.cs:183`, `MapService.Movement.cs:21–74`|Client sendet Karten-ID, Float-XYZ, Pitch/Richtung, Maus/Taste, Aktion, Ghost und Geschwindigkeit. Map prüft Zustand und Geschwindigkeit, übernimmt Zustandswerte, führt RelocateAndExchangeView aus und versendet ACK über Neighbors. Kein vollständiger serverseitiger Nachbau der Terrainphysik hier.
Sprung und Korrektur|`C/CSHandler.cpp:1504–1662`, `C/TClientGame.cpp:4638–4705`|`MapService.Movement.cs:76–109`, `MapGrid.cs:175`|JUMP nutzt NearView, MOVE Neighbors. Remote-Figuren laufen zwischen Meldungen lokal weiter. MOVE setzt Richtungsdifferenzen, Navigation und bei Abweichung über 0,1 die gesamte Positionsdifferenz samt Weltmatrix. Kein Zeitstempel-Puffer in diesem Handler. Jump hat einen separaten Schwellwert.
Sichtwechsel|`C/CSHandler.cpp:1091,1367`|`MapGrid.cs:95–104,175`, `MapService.Movement.cs:209–225`|ENTER enthält Figur und Ausrüstung, LEAVE entfernt Sichtbeziehung. Visuelle Historien bei Identitätswechsel verwerfen.
Aktion|`C/CSSenderAll.cpp:319`, `C/CSHandler.cpp:2046`|`MapService.Action.cs:33–120`|Ergebnis, Objekt-ID und Typ, Action-, Act-, Ani- und Skill-ID, keine Knochenpalette. IDs und Timing stabil halten.
Skillstart|`C/CSSenderAll.cpp:489`, `C/CSHandler.cpp:2344–2483`|`MapService.Skills.cs:44–145,188–203`|Separate Monster- und Summon-Zweige. Spielerzweig prüft u. a. Gebiet, MP, HP, CanUse(NowMs), löst SkillUse und ACK aus. Client wählt Haupt- oder Unteraktion.
Treffer|`C/TClientGame.cpp:14054–14131,28768–28820`, `C/CSHandler.cpp:2807`|`MapService.cs:340–342`, `MapService.FinishSkill.cs:49–153`, `MapService.Combat.cs:56,249–328,425,556`, `MapService.PvP.cs:33–47,126`|Der Client kann an Animationsmarkern Ziele melden, auch über die trotz Richtung so benannte CS_FINISHSKILL_ACK. Server prüft Ziele, führt PlayerHitsTarget bzw. Kampfzweige aus und berechnet Schaden und HP. Kein rein lokaler Trefferentscheid.
Wechsel|`C/CSHandler.cpp:4279,8113`|`MapService.Items.cs:392` und `MapService.Teleport.cs:271–273`|EQUIP aktualisiert sichtbare Ausrüstung, TELEPORT übermittelt Ergebnis, Karte und XYZ. Anbaupunkte, Posecache und Glättung zurücksetzen.

## PROPOSED · Kompatibilitätsmatrix

Klasse|Beispiele|Unveränderte Verträge|Freigabe
---|---|---|---
1 rein visuell|Sampler, Tonemapping vor UI, reines Terrainmaterial|alle Nachrichten, Spielposition, Zeit und Daten|Bild- und Leistungstest
2 Client mit Paritätsprüfung|IK auf Kopie, Fern-LOD, visueller Versatz, VFX-Budget|Marker, IDs, Picking, Telegraphen und Paketfolge|A/B-Replay mit Reiten, Abbruch, Ping und Sichtwechsel
3 geteiltes Gameplay|neue Sprungkurve, Root Motion mit Wegänderung, geänderte Skillzeit|Format eventuell weiter nutzbar|beide Seiten und Regelwerk gemeinsam testen
4 Protokollentwicklung|neue Zeitstempel, neue Zustandsfelder, replizierte Physik|explizite Version und Rückwärtskompatibilität nötig|gemischte Versionen, Fallback und Serverrollout

Login, World, Control, Patch, Map-Regeln, DB und Paketformate bleiben in der ersten Grafikstufe unverändert. Ein Modelltausch mit veränderter Treffergeometrie gehört mindestens in Klasse 2. Die Grenze ist der Datenfluss in [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md) und [09 · Physik und Bewegung](09_PHYSICS_AND_MOVEMENT.md).

### Verbindungswechsel und Zeitbasis · VERIFIED

`Servers/TLoginSvr.Net/TLogin.Server/LoginWorker.cs:56–70` und dort `Login/LoginService.cs:510–557` ermitteln beim Start die Map-Route. `C/TNetHandler.cpp:630–669` wechselt von Login zur Map-Session. `C/TClientWnd.cpp:349` sendet CONNECT. `M/MapService.Enter.cs:91–103,220,324–329,371–384` meldet an World, überträgt CHARINFO und CONNECT_ACK und erreicht nach CONREADY den InGame-Zustand. Gegenstellen sind `Servers/TWorldSvr.Net/TWorld.Server/World/WorldService.cs:190–327,375–456` und `C/CSHandler.cpp:93–144`. Der Client braucht hier keine eigene World-Verbindung.

`Servers/TMapSvr.Net/TMap.Server/MapWorker.cs:109–170` serialisiert asynchrone Eingänge über einen unbeschränkten Channel mit SingleReader. Ein PeriodicTimer liefert Sekundenticks, `M/MapService.cs:603–625` erhöht NowMs um 1.000 je verarbeitetem Tick. Cooldowns und Buffs verwenden diese Uhr. Bewegungsmeldungen werden in der Warteschlange unabhängig von der Sekundengrenze verarbeitet. `M/MapGrid.cs:62,175–205` trennt 3×3-Zellnachbarn, InView einschließlich Selbst und NearView mit zusätzlichem XZ-Radius 64. Mehr grafische Sichtweite erzeugt keine weiteren Netzobjekte. `C/TClientGame.cpp:6955,7796` und `M/MapService.MonMove.cs:36,84–109` koppeln bestimmte Monsterbewegungen an den zuständigen Host. Host-Logik bei LOD unangetastet lassen.

Für Parität die vorhandenen Fälle unter `Servers/TMapSvr.Net/TMap.Server.Tests` verwenden, insbesondere EnterHandshakeTests.cs:78, MovementChatTests.cs:38, SkillUseTests.cs:143, FinishSkillTests.cs:75, MonMoveTests.cs:56, ItemMoveTests.cs:150 und TeleportTests.cs:62. Sie wurden gelesen. Eine Prüfung der Clientmarker im laufenden Spiel steht aus.

[Übersicht und Pfadschlüssel](README.md)
