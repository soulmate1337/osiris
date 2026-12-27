# I · Vom Archiv zur nutzbaren Ressource

```mermaid
flowchart LR
  A[Gruppenname und Detailstufe] --> B[IDX und LST]
  B --> C[IDs Dateien und Offsets]
  C --> D[LoadTEX bis LoadMAP]
  D --> E[Complate und Referenzauflösung]
  E --> F[GetOBJ und InitOBJ]
  F --> G[LockOBJ]
  G --> H[Mesh und Clip beim ersten Lock]
  E --> I[GetTEX und Dekompression]
  H --> J[Draw]
  I --> J
  J --> K[ReleaseOBJ und Unlock]
```

VERIFIED · `E/TachyonRes.cpp:368–445,828–1248` CTachyonRes::Init ruft Load und die im Code so geschriebene Methode Complate. Zwei Hintergrundleser wärmen Dateien vor. Indexlisten verknüpfen DWORD-IDs, Dateinummern und Offsets. `E/TachyonRes.cpp:2118–2282` löst Verweise auf. Referenzen und Versionen vor dem Konvertieren als Graph behandeln. [Dateizahlen](26_PROJECT_REGISTER.md) messen Container, nicht logische Ressourcen.

Typ|Beleg|Daten und Risiken
---|---|---
Skin .TTX|`E/TachyonRes.cpp:844,1267–1355`, `E/T3DTexture.cpp:24–115`|Detailindex 0/1/2, UV-Keys, Bias, komprimierter Puffer, bei GetTEX Dekompression und Erzeugung. DXT1–5, DDS-Mips in `E/TRenderBGFX.cpp:2942–2987`. Keine belegte seitenweise Residency.
Mesh .TMH|`E/TachyonRes.cpp:1578–1727`, `Tools/ClassicPort/MeshConv.cs:7–34`|Knotenmatrizen, Center/Radius, LOD und Indexgruppen. Der Konverter behandelt 48/40 Byte je Vertex und prüft 32→16 Bit. Version vor Layoutwahl prüfen.
Action .TAC und Rig|`E/TachyonRes.cpp:1504–1575`, `E/TachyonAnimation.cpp:30–447`|Hierarchie und Tracks in Animation, Bindung auch im Mesh. Kein eigenständiger universeller Rig-Vertrag nachgewiesen.
Objekt .TOB|`E/TachyonRes.cpp:1728–1973`|Pivots, Teile, Aktionen, OBJTEX-Farben, zwei Stufen, Blend und Licht. FileID auf BYTE, Offsets auf DWORD im Mesh-Weg prüfen.
Effekt .TFX|`E/TachyonRes.cpp:1988,2282`|Quelle und verschachtelte Verweise, Lebenszeit und Blend siehe [12 · Partikel und Effekte](12_PARTICLES_AND_EFFECTS.md)
Karte .TMA und .tmu|`E/TachyonRes.cpp:447–508`, `E/TachyonHUGEMAP.cpp:2406`|Kartenkopf und einzelne Units, siehe [10 · Terrain und Welt](10_TERRAIN_AND_WORLD.md)
Bilder und Medien|`E/TachyonRes.cpp:905–1009`|.TIM/.TIS, .TMD im Bestand, zusätzlich PNG und .araz. Zugehörigkeit sämtlicher Sondercontainer offen.
UI und Tabellen|`E/TachyonWnd.cpp:273–287`, `C/TClientWnd.cpp:4136–4184`|TClientCmd.tif als kompiliertes UI, Tcd-Tabellen, Quest- und Hilfsformate. Keine TIFF-Fotodatei.

## Werkzeugstand

**MEASURED** · Nach Prüfung von `Tools/UiEditor/scripts/roundtrip.ts:1–26` und dem importierten Codec lief `node Tools/UiEditor/scripts/roundtrip.ts` mit Node 26.3.0 auf `Game/TClientCmd.tif`. 3.941.773 Bytes, 318 Frames, 49 gemeinsame Listen, 74 Fonts und 20.949 gespeicherte Knoten. Ausgabe im Speicher byteidentisch. Die Diagnose öffnet die Datei nur lesend. Aussage gilt für genau diesen Datensatz und Codec. `Game/Data/Mesh/Character.TMH` hat 153.181.964 Bytes. Beide Dateien liegen als mehr als bloße LFS-Zeiger vor.

**VERIFIED** · `Lib/Own/TCML/TCML/TCMLParser.cpp:39–56` kennt alte und neue Varianten. `Tools/TCMLParser/TCMLParserDlg.cpp:388` CompileTIF, `Tools/UiEditor/src/tif/tif.ts:117,189`, `Tools/TifDedupe/tif-dedupe.mjs` und `Tools/UiEditor/package.json` belegen Compiler, Codec und Editorwerkzeuge. `Tools/GenesisPort/GenesisPort.csproj:13–18` bindet Parser aus ClassicPort und Kostümhilfen aus OfficialPort ein. `Tools/GenesisPort/RevImport.cs:387–390` und `Tools/ClassicPort/IconMerge.cs:238–255` sind schreibende Pfade. Kein Importlauf. Buildbarkeit der nativen Werkzeuge, kompletter Editor und Port-Programme UNKNOWN. Kein vollständiger Blender-, FBX-, glTF- oder KTX2-Weg und kein gesicherter Original-DCC-Exporter im geprüften Eigenbestand.

## PROPOSED · Unabhängiger Entwicklungsbestand

1. Autorisiertes Testmodell in Blender mit benannten Pivots, Achsen, Maßstab, Bindepose und Markern. glTF 2.0 als erste Austauschform. FBX nur mit konkreter Lieferanforderung und nach Vergleich von Achsen und Kurven. Keine Spielpakete überschreiben.
2. Offline-Normalisierung in ein versioniertes Nebenformat mit stabiler Zuordnung zu Bestands-IDs. Rig-Eltern für Rotation und Position, Restgewicht, Byte-Pivots, Zeitbasis, Bindematrix, Submesh-Grenzen, fehlende IDs, Referenzzyklen, NaN, Offsets und Indexbreiten validieren. Fehler mit Asset-ID und Feld melden.
3. Tangenten nach UV-Splits erzeugen, Index- und Vertexreihenfolge optimieren. Automatische LODs mit erhaltenen Gelenkgewichten, Silhouette und Materialgrenzen. Nur sichtbares Mesh vereinfachen. Picking-Referenz behalten.
4. Materialschema mit Farbraum, Albedo, Normalen, Rauheit, Metall, AO, Emission und Alpha-Modus. DDS/BC zunächst an die belegten Formate anlehnen. BC5/7 und KTX2 erst nach Decoder-, Upload- und Capstest. Mips offline in korrektem Farbraum erzeugen. Residency nach Bedarf mit Mindest-Mip und Uploadbudget planen.
5. Schlüssel aus Quelleninhalt, Werkzeugversion, Parametern und Abhängigkeitsständen. Nur abhängige Produkte neu erzeugen, Manifest atomar je Testbestand wechseln. Zwei gleiche Läufe müssen gleiche Nutzdaten ergeben. Freigabe über [23 · Eigenständiger Character Viewer](23_CHARACTER_VIEWER_FEASIBILITY.md), anschließend Vergleich mit [07 · Figuren, Ausrüstung und Picking](07_CHARACTER_SYSTEM.md).

[Übersicht und Pfadschlüssel](README.md)
