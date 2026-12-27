# F · Wie aus einem Tick eine Pose und ein Treffer entstehen

```mermaid
flowchart TD
  A[Taste und Richtungszustand] --> B[CalcSCENE und CalcMainChar]
  B --> C[ResetAction und SetAction]
  D[SKILLUSE ACK] --> C
  D --> E[SetSubAction]
  C --> F[CalcTick und CalcFrame]
  E --> G[CalcSUBTick und CalcSUBFrame]
  F --> H[Objektkeys und Marker]
  G --> H
  H --> I[OnOBJMsg und ShotSkill]
  I --> J[FinishSkill oder Defend]
  F --> K[ApplyMatrix]
  G --> K
  K --> L[GetFrameMatrix und Teilbaum]
  L --> M[Logische Knochen und Picking]
  L --> N[Bindematrix und SetTransform]
  N --> O[Vertexpalette und ffp_vs]
```

## VERIFIED · Bewegungspfad

1. `C/TClientGame.cpp:12521–12562,11302–11349` OnKeyDown und OnActivateKEY aktualisieren den Eingabezustand. `CalcSCENE:925–969` ruft je Modus u. a. CalcMainChar:4229–4390. Tasten, Seitwärtsmodus, Steuerobjekt und GetTAction bestimmen Richtung, Aktion und Synchronisierung. Sendegründe schließen Aktions-, Zell-, Zeit- und Distanzwechsel ein.
2. `C/TClientMoveObj.cpp:401–457,803–875` ResetAction unterscheidet Stand/Drehen, Gehen, Rennen, Rückwärtslauf und Schwimmen. Priorität und Ausrüstung fließen über CTChart sowie `C/TClientObjBase.cpp:3214–3299` FindActionID und GetWeaponID ein. `E/TachyonObject.cpp:601–648` BeginBlend und SetAction bilden Übergänge, `E/T3D.h:115` DEF_BLENDTICK 120. Das ist eine verteilte Zustandslogik.
3. `C/TClientObjBase.cpp:6195–6203` skaliert Bewegungsticks mit m_fSpeedFactor und Ganzzahlumwandlung, CalcSUBTick läuft getrennt. `E/TachyonObject.cpp:967–1135` verarbeitet Zeiten, Schleifen und OM_ACTENDING/ENDED. ANIKEY in `E/T3D.h:1397–1463` liefert interpolierte Objekttransformation. CalcFrame kombiniert Skalierung, Rotation und Translation und kann m_vWorld am Übergang fortschreiben. Bewegung ist damit teilweise clipgetrieben. Kein Nachweis einer allgemeinen Extraktion aus dem ersten Skelettknochen. Ein Austausch der Objektkeys kann Laufwege ändern.
4. `E/TachyonRes.cpp:1013–1060,1504–1575` liest Index, Schlüssel, Loop, Events und Segmentverweise der Action-Daten. `E/TachyonAnimation.cpp:30–447,694–895,905–1095` verarbeitet Versionszweige 1, 300 und 301, m_pTREE mit getrennten Byte-Eltern m_bParentROT und m_bParentPOS, m_pBones und Positions-, Rotations- und Skalenschlüssel. Sortierte Suche und Positionspräfixsummen sind schon vorhanden. Translation und Skalierung werden interpoliert, Quaternionen über CTMath::MaxSlerp. GetFrameMatrix kombiniert Hierarchie, Pivots, Blend und Filter.
5. `C/TClientObjBase.cpp:2701,6382–6450` SetSubAction und ApplyMatrix rechnen zuerst die Hauptpose, dann bei Root-ID eine zweite Teilpose relativ zu m_pBone[m_bRootID]. `E/TachyonObject.cpp:1270–1333,1675–1764` deckt den Basisfall ab. Bindekorrektur typischerweise pInit[i] mal m_pBone[i+1], ohne Bindesatz sind die Ersatzpfade verschieden. `E/TRenderBGFX.cpp:2348–2351,3454–3478` übersetzt SetTransform in eine Palette. `E/shaders/ffp_vs.sc:153–202` transformiert Position und Normale mit bis zu vier Einflüssen aus drei Gewichten, Rest und Byte-Indizes. **CPU berechnet die Pose, GPU verformt gewichtete Vertices.** m_bGPUSkinReady des separaten VS3/VTF-Zweigs in `E/D3DDevice.cpp:718–757` ist dafür kein Indikator.

## VERIFIED · Kampfpfad

`C/TClientGame.cpp:21382,21695` UseTSkill sendet über `C/CSSenderAll.cpp:489`. Nach der Prüfung in [13 · Client und Server](13_CLIENT_SERVER_ARCHITECTURE.md) baut `C/CSHandler.cpp:2344,2450–2483` Ziele auf und entscheidet per CanUseSubANI und Tabellendaten über SetAction oder SetSubAction. `E/TachyonObject.cpp:973–987,1030–1056` und `C/TClientObjBase.cpp:6315–6375` erzeugen zeitabhängige Keys. `C/TClientWnd.cpp:163,5768` vermittelt WM_TOBJMSG. `C/TClientGame.cpp:14765–14858` OnOBJMsg verarbeitet OM_ATTACK, Folgeangriffe und Schuss. Über OnOBjShotMsg folgt je nach Typ ShotArrow mit CalcARROW:6731 oder ShotSkill:14054–14131. FinishSkill:28768–28820 filtert als eigener Host Ziele über CanDefend und sendet CS_FINISHSKILL_ACK. Daneben existieren Defend:14471 und Loop-Sonderfälle in `C/CSHandler.cpp:2774`. Wirkung und Schaden verbleiben auf Map-Seite.

### Kritische Kopplungen und Tests

- Skill 37 multipliziert die Key-Zeit mit 2,5. Bei Ping über 35 kommt ein Faktor hinzu. Hauptpfad liest CTachyonWnd::m_dwPing, Unteraktion m_dwEstPing. `E/TachyonWnd.cpp:12,211–230` schreibt den ersten Wert in DrawFPS. `C/TClientWnd.cpp:962–964` ruft das nur bei FPS/Debug-Anzeige auf. `C/TClientGame.cpp:818,1369` und `C/CSHandler.cpp:20528–20546` zeigen Startwert, auskommentierten Request und ACK. **UNKNOWN** · tatsächlicher Einfluss in einer Sitzung. Anzeige, Ping, Markerzeit und Knochenzeit getrennt aufzeichnen. Die bgfx-Diagnose braucht kein erzwungenes DrawFPS.
- `C/TClientGame.cpp:2132–2147,4638–4705` und `C/TClientObjBase.cpp:420–437` erlauben vereinfachtes CalcRender bei Unsichtbarkeit, während fremde Spieler weiter ticken. Mesh-LOD über `E/TachyonMesh.cpp:836`, Hauptfigur `C/TClientWnd.cpp:212` ausgenommen. Keine belegte allgemeine distanzbasierte Reduktion der Ereignisticks. Doppelauswertung in der hervorgehobenen Auswahl `C/TClientNET.cpp:986–993` prüfen, nicht auf alle Kämpfe hochrechnen.
- `E/TachyonAnimation.cpp:710–717` und `C/TClientObjBase.cpp:6389–6399` nutzen statische Zwischenpuffer und veränderliche Clipzeit. **INFERRED** · Jobs oder gemeinsam wiederverwendete Posen könnten Instanzen vermischen. Erst pro Instanz Zeit und Arbeitsbereich isolieren. Danach ausschließlich visuelle Posen teilen, Schlüssel aus Rig, Clip, Phase, Teilaktion, Blend, Pivot, Bindesatz und Raumbezug. Ereignislisten immer instanzbezogen.

PROPOSED · Gleiche Eingabefolge mit 30/60/120 Hz, langen Frames, Ping unter/über 35, Anzeige an/aus, Skill 37, zwei gleichen Clips bei unterschiedlicher Phase, Nahkampf, Projektil, Abbruch, Loop und Mount. A/B jeweils mit identischen Deltas vergleichen. Abweichungen zwischen unterschiedlichen Deltas separat als Basisverhalten erfassen. Siehe [17 · Charakterfahrplan](17_CHARACTER_MODERNIZATION_ROADMAP.md).

[Übersicht und Pfadschlüssel](README.md)
