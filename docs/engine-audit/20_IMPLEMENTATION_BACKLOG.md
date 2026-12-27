# N · Umsetzungsbestand und Aufwand

**PROPOSED** · 40 einzeln rücknehmbare Pakete. Keine Freigabe zur Umsetzung. [16 · Grafikfahrplan](16_GRAPHICS_MODERNIZATION_ROADMAP.md) definiert Technik und Grafik, [17 · Charakterfahrplan](17_CHARACTER_MODERNIZATION_ROADMAP.md) Figuren und Viewer. Innerhalb einer Stufe nach belegtem Engpass auswählen. Für die ersten 30 Tage gilt [24 FIRST 30 DAYS](24_FIRST_30_DAYS.md). Die Vorschläge in [18 · Frühe Verbesserungen](18_QUICK_WINS.md) überlappen mit diesen Aufgaben und werden nicht erneut addiert.

## Abhängigkeiten

```mermaid
flowchart TD
  D01 --> D02
  D02 --> D03
  D02 --> D04
  D04 --> D05
  D03 --> D06
  D01 --> A01
  A01 --> A02
  D02 --> G01
  D02 --> G02
  D05 --> G03
  A02 --> G04
  D05 --> G04
  G03 --> G04
  G02 --> G05
  G04 --> G05
  D04 --> G06
  D05 --> G06
  G01 --> G07
  G06 --> G07
  G05 --> G08
  G03 --> G09
  D04 --> G09
  A02 --> A03
  G05 --> A03
  D03 --> A04
  A01 --> A04
  D03 --> A05
  A01 --> A05
  D03 --> A06
  A05 --> A07
  A02 --> A07
  A04 --> A08
  A05 --> A08
  A05 --> A09
  A02 --> A09
  G03 --> G10
  G06 --> G10
  G10 --> G11
  G05 --> G11
  A02 --> G11
  G05 --> G12
  D04 --> G12
  G10 --> G13
  G10 --> G14
  G08 --> G15
  A02 --> G15
  G10 --> G16
  G08 --> G16
  D03 --> G17
  G13 --> G17
  G09 --> G18
  G13 --> G18
  A05 --> A10
  A02 --> A10
  A10 --> A11
  A10 --> A12
  D03 --> A12
  D06 --> S01
  A02 --> S01
  D04 --> S01
  A08 --> S02
  G17 --> S02
  D06 --> S02
  G17 --> S03
  G15 --> S03
  G10 --> S04
  A04 --> S04
```

## Rechenmodell

Eine Entwicklungswoche umfasst fünf Tage zu acht Stunden. Teilzeit 10–15 Stunden/Woche. Für ein Team mit 3–5 Entwicklern sind als Planannahme 9–15 effektive Entwicklungstage/Woche nach Integration, Abstimmung und Spezialisierung angesetzt. Aufgerundete Kalenderwochen bei durchgängig verfügbarer Arbeit. Das sind Kapazitätswerte. Serielle Abhängigkeiten und fehlende Art-Ressourcen verlängern sie. Für ein einzelnes unteilbares Paket gilt mindestens seine serielle Dauer. Art separat, keine Vollproduktion aller Regionen oder Rüstungen, kein Betrieb, keine vollständige QA-Zertifizierung und keine Portierung des gesamten Spiels eingerechnet.

Umfang|Entwicklungstage|Art-Tage|Vollzeit Wochen|Teilzeit Wochen|Team Wochen
---|---:|---:|---:|---:|---:
P0 Grundlagen|48–118|4–14|10–24|26–95|4–14
P1 Sichtbare Verbesserungen|47–111|15–45|10–23|26–89|4–13
P2 Charaktere und Animation|55–132|20–61|11–27|30–106|4–15
P3 Erweitertes Rendering|96–231|33–102|20–47|52–185|7–26
P4 Physik|35–89|16–48|7–18|19–72|3–10
P5 Optimierung und Ausbau|73–181|9–34|15–37|39–145|5–21
**Alle Optionen**|354–862|97–304|71–173|189–690|24–96

## Reihenfolge und Kapazität je Aufgabe

Die folgenden Teamwochen sind rechnerische Kapazität bei paralleler Arbeit an mehreren Aufgaben, keine Zusage für die Durchlaufzeit eines Einzelpakets. ID, Pfade, Tests und Rückfall sind in den beiden Roadmaps identisch zugeordnet.

Stufe und ID|Aufgabe|Entwicklungstage|Art-Tage|Vollzeit Wochen|Teilzeit Wochen|Team Wochen
---|---|---:|---:|---:|---:|---:
P0 D01|GPU-Mittelwert verlässlich machen|1–3|0|1|1–3|1
P0 D02|Reproduzierbare Diagnose|4–9|0|1–2|3–8|1
P0 D03|Spielparität absichern|6–14|0–1|2–3|4–12|1–2
P0 D04|Rendergrenzen definieren|5–12|0|1–3|3–10|1–2
P0 D05|Shaderbau reproduzieren|4–9|0|1–2|3–8|1
P0 D06|x64 als zweiten Referenzbuild prüfen|8–25|0|2–5|5–20|1–3
P0 A01|Offline-Viewer|8–18|1–3|2–4|5–15|1–2
P0 A02|Asset-Validierung und Import|12–28|3–10|3–6|7–23|1–4
P1 G01|Texturen in der Ferne stabilisieren|2–5|0–1|1|2–4|1
P1 G02|Lichtauswahl korrigieren|2–5|0|1|2–4|1
P1 G03|Farbraum trennen|6–14|2–5|2–3|4–12|1–2
P1 G04|Normal Mapping|6–14|3–8|2–3|4–12|1–2
P1 G05|Beleuchtung pro Pixel|8–18|2–5|2–4|5–15|1–2
P1 G06|Kantenglättung|3–7|0|1–2|2–6|1
P1 G07|Qualitätsprofile und hohe DPI|5–12|1–4|1–3|3–10|1–2
P1 G08|Terrain aufwerten|9–22|5–16|2–5|5–18|1–3
P1 G09|Wasser lesbarer machen|6–14|2–6|2–3|4–12|1–2
P2 A03|Charakterlicht und Ausrüstung|8–20|6–18|2–4|5–16|1–3
P2 A04|GPU-Skinning effizienter nutzen|4–10|0|1–2|3–8|1–2
P2 A05|Übergänge und Blend Spaces|12–28|6–18|3–6|7–23|1–4
P2 A06|Remote-Bewegung glätten|4–10|0|1–2|3–8|1–2
P2 A07|Fuß-IK und Landung|9–21|3–9|2–5|5–17|1–3
P2 A08|Animations-LOD und Sharing|10–25|1–4|2–5|6–20|1–3
P2 A09|Hand, Blick und Haltung|8–18|4–12|2–4|5–15|1–2
P3 G10|HDR und Tonemapping|9–22|2–6|2–5|5–18|1–3
P3 G11|PBR und IBL|18–42|10–30|4–9|10–34|2–5
P3 G12|Dynamischer Sonnenschatten|14–32|2–6|3–7|8–26|1–4
P3 G13|Ambient Occlusion|8–19|1–3|2–4|5–16|1–3
P3 G14|Bloom und Emission|4–10|1–4|1–2|3–8|1–2
P3 G15|Vegetation und Wind|12–28|6–20|3–6|7–23|1–4
P3 G16|Himmel und Atmosphäre|10–25|4–12|2–5|6–20|1–3
P3 G17|Effekte modernisieren|12–30|5–15|3–6|7–24|1–4
P3 G18|Wasserspiegelung und Brechung|9–23|2–6|2–5|5–19|1–3
P4 A10|Sekundärbewegung|6–14|2–6|2–3|4–12|1–2
P4 A11|Haare und Umhang|14–35|8–24|3–7|8–28|1–4
P4 A12|Ragdoll-Versuch|15–40|6–18|3–8|8–32|1–5
P5 S01|Karten- und Texturstreaming|18–45|2–8|4–9|10–36|2–5
P5 S02|Großkampf optimieren|20–50|2–10|4–10|11–40|2–6
P5 S03|GPU-Partikel erproben|15–38|3–10|3–8|8–31|1–5
P5 S04|Zeitliche Bildstabilisierung|20–48|2–6|4–10|11–39|2–6

**Freigabelogik.** D01 allein ist unabhängig prüfbar. Danach D02 und A01, anschließend D03 sowie D04 und D05. Erst G01/G02 mit Basismessung testen. Für ein beleuchtetes Referenzmodell A02, G03, G04 und G05 verbinden. Bei fehlender Messverbesserung keine großflächige Assetproduktion. Nach jedem Abschnitt tatsächliche Zeiten und Art-Aufwand zurück in die Schätzung übernehmen.

[Übersicht und Pfadschlüssel](README.md)
