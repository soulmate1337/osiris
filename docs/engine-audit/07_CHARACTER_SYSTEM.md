# F · Figuren, Ausrüstung und gemeinsame Daten

## VERIFIED · Besitz und Varianten

`E/TachyonObject.cpp:461–525` CTachyonObject::InitOBJ bindet das Ressourcenobjekt, ruft LockOBJ und erzeugt instanzbezogene Blend-, Pivot- und Knochenpuffer. `C/TClientObjBase.h:3` erweitert es zu CTClientObjBase. `C/TClientMoveObj.h:4` fügt Bewegung hinzu. Geteilte Daten liegen hinter IDs und Zeigern, Zustandsdaten teilweise direkt in der Instanz.

Typ|Erbpfad und Quelle unter C|Folge für einen neuen Charakter
---|---|---
Spieler|CTClientChar über CTClientMoveObj, `TClientChar.h:4`, `TClientChar.cpp:7,127–129,575`|Zylinder, Face-/Hair-Teile, beim Reiten delegierte Positionsmatrix. Kein belastbarer Nachweis für Gesichtsmorphs.
Monster|CTClientMonster über CTClientMoveObj, `TClientMonster.h:4`|Bewegung und Pose geteilt, Host-Logik in `TClientGame.cpp:6955,7796` separat erhalten
NPC|CTClientNpc direkt über CTClientObjBase, `TClientNpc.h:4`|Bewegungslogik des Spielers nicht voraussetzen
Beschwörung und Tier|CTClientRecall über CTClientMoveObj, CTClientPet über Recall, `TClientRecall.h:4` und `TClientPet.h:4`|`TClientPet.cpp:251–351,397–418` TakeUp/TakeDown, TA_RIDING, Zustandsübernahme und Höhenkopplung
Verwandlung|`TClientMoveObj.cpp:949–1035` DoTRANS und DoRETRANS|Wechsel der Monsterdarstellung und Ausrüstung erfordert neues Pivot-Mapping und Cache-Invalidierung

`C/TClientObjBase.cpp:1919–2207,7141` ResetWeaponPOS, m_mapEQUIP und ResetRootID verbinden Waffen, Slash und Teilkörper mit Pivots. `C/CSHandler.cpp:660,1268` verwendet ID_PIVOT_WAIST. `E/TachyonObject.cpp:810,865,2058–2066,2169` SetCloth und ResetOBJPart wählen Teile, Render multipliziert Anbauten und SFX mit Knochenmatrizen. „Cloth“ bezeichnet hier eine Auswahlstruktur. Ein dynamischer Stoffsolver ist daraus nicht ableitbar.

### Dateien und Speicher

`E/TachyonRes.cpp:724–763,2217–2224` hält beim Lock alle Kleidungsmesh-Varianten und Animationssegmente und löst IDs in Zeiger auf. `E/TachyonMesh.cpp:145–155,240–250,585–669` invertiert Bindematrizen in zwei Lesepfaden und liest sie im gepackten Weg direkt. `E/TachyonAnimation.cpp:527–553` lädt bei erster Referenz und gibt beim letzten Unlock frei. Gemeinsame Clips sind möglich, die tatsächliche Duplikatquote ist UNKNOWN. Keine Annahme eines identischen Rigs über alle Rassen. `E/T3D.h:117` MAX_PIVOT 255, `E/TachyonRes.cpp:744–745` Byte-Zählung inklusive Zusatzslot. Die Shaderkapazität von 256 Matrizen ist keine Freigabe für 256 Bones.

### Schutzgrenze für höher aufgelöste Modelle

`C/TClientGame.cpp:16839–16858` TestHitOBJ und `E/TachyonObject.cpp:2345–2355,2414–2473,2537` OBJInRect und HitTest nutzen m_pBone und GetMeshMatrix für CPU-transformierte Geometrie. Ein anderes sichtbares Mesh kann damit die Auswahl ändern. **PROPOSED** · Originalgeometrie und logische Palette als Auswahlreferenz behalten. Neue Rendergeometrie per stabiler Asset-ID und validierter Pivot-Tabelle anbinden. Hand, Waffe und rein visuelle Trails gemeinsam in der Darstellung ausrichten, Effektursprünge für Spielregeln unverändert lassen. Silhouette und Klickfläche an Kopf, Schulter, Umhang und Reiter aus mehreren Kamerawinkeln vergleichen. Fehlendes Mapping schaltet die betreffende Figur vollständig auf den alten Satz zurück.

Siehe [08 · Animation und Kampfmarker](08_ANIMATION_SYSTEM.md), [17 · Charakterfahrplan](17_CHARACTER_MODERNIZATION_ROADMAP.md) und [23 · Eigenständiger Character Viewer](23_CHARACTER_VIEWER_FEASIBILITY.md).

[Übersicht und Pfadschlüssel](README.md)
