# E · Shaderinventar und Funktionsmatrix

## VERIFIED · Vom Quelltext zum Programm

`Client/build-shaderc.ps1:23–37` baut shaderc separat. Mit -Compile ruft es `E/shaders/CompileShaders.cmake:12–123` auf und überschreibt `E/TRenderShaders.h`. Im normalen Client-Build liegen die Bytes schon vor. Keine Laufzeitkompilierung der .sc-Dateien gefunden. Alle drei Shadereinstiege binden bgfx_shader.sh aus B/src ein. `E/shaders/varying.def.sc:1–13` legt POSITION, BLENDWEIGHT, BLENDINDICES, NORMAL, COLOR0 und zwei UV-Sätze sowie zwei Farb-, zwei Textur- und einen Nebelinterpolator fest.

Der Generator setzt Eingabe und Defines je VS mit Schlüssel `pos + 4·normal + 8·color + 16·tex`. XYZ, XYZRHW oder XYZB4, Normalen außer bei RHW, Farbe an/aus, null bis zwei UV-Sätze ergeben 30 VS. Dazu zwei FS, keine eigene Compute-Quelle in dieser Liste. shaderc -O3, Profile Windows s_5_0, Linux spirv und linux 330. `E/TRenderBGFX.cpp:3052–3138` InitPipeline erzeugt Uniforms und FS, CreateShader wählt für Vulkan SPIR-V, OpenGL GLSL, sonst DX11-Bytes auch bei D3D12. GetProgram speichert Layoutschlüssel mit PROGRAM_FAST in m_mapPROGRAM. Kein Metal-Profil. Der CMake-Client verwendet die folgenden Programme auch dann, wenn m_bUseSHADER für den alten Pfad falsch ist.

MEASURED · Arraydeklarationen im Header, Größen in Byte. Die Übereinstimmung mit einem frischen Compilerlauf bleibt offen.

Profil|VS|VS-Bytes|FS|FS-Bytes
---|---:|---:|---:|---:
dx11|30|162590|2|14142
spirv|30|324030|2|27518
glsl|30|239757|2|34401
Gesamt|90|726377|6|76061

Kürzel|Quellort unter E/shaders|Vertrag und Verwendung|Grenze und Ausbau
---|---|---|---
V|`ffp_vs.sc:13–42,116–303`|Layoutattribute → Clipposition, Farben, Texturkoordinaten, Nebel. u_tWorld mit 3 oder 768 vec4, u_tViewProj[4], u_tView[4], u_tVS[9], u_tMaterial[4], u_tLights[56], u_tTexXform[16]. Vertex-Lambert, optional Blinn, Ambient und Emission. RHW für Bildschirm, B4 für Haut.|Hochfrequente Beleuchtung geht zwischen Vertices verloren. Eigene Variante mit Tangente und Weltposition für neu erstellte Materialien.
F|`ffp_fs.sc:9–25,58–207`|s_tex0 bis s_tex3 auf 0–3, u_tStage[16], u_tPS[9]. Farb-/Alphaoperationen, DOT3, LOD-Bias, Specularaddition, Nebel, 8-Bit-Alpha-Test und gl_FragColor.|Clamping und universelle Verzweigungen. Moderne Materialien als eigene FS-Familie, Referenzpfad behalten.
S|`ffp_fs_fast.sc:10–58`|s_tex0 auf 0, u_tFast[4], u_tPS[9]. Einfache Auswahl und Multiplikation mit Faktoren, Alpha-Test und Nebel. `E/TRenderBGFX.cpp:3626–3648` GetFastStage prüft Eignung.|Schneller Spezialfall. Parität bei Texturverlust und Alpha prüfen, erst danach erweitern.

## Funktionsmatrix für den bgfx-Weltpfad

VERIFIED bezieht sich auf gefundene Implementierung. „Offen“ bezeichnet fehlenden Nachweis im geprüften Pfad einschließlich `E/TRenderBGFX.cpp` (R), der vier .sc-Dateien und `C/TClientGame.cpp:1494–1647` (G). Es ist kein Urteil über den Funktionsumfang von bgfx. Qualität und Nutzen sind INFERRED. Aufwand in Entwicklungstagen für einen Versuch nach den genannten Voraussetzungen, PROPOSED und nicht additiv. N/M/H = niedrig/mittel/hoch.

Funktion|Stand|Implementierungsbeleg|Technische Qualität|Voraussetzung|Aufwand|Bildnutzen|Leistungsrisiko
---|---|---|---|---|---:|---|---
Lineare Farbrechnung|offen|F Clamp, R:588|Farbräume unspezifiziert|Referenzbilder|5–12|H|M
sRGB-Texturen|offen|R:627–727, nur Enum in TD3D9Types.h:385|keine semantische Trennung|Bild- und Datenkanäle|3–8|H|N
Gamma|teilweise|E/D3DDevice.cpp:1098–1127, R:2166 leer|Vollbild-D3D9|Ausgabepass|2–5|M|N
HDR intern|offen|R:588,2246 und F|LDR-Ziel|FP16 und Caps|7–16|H|H
Tonemapping|offen|F und G|kein eigener Pass|HDR|3–7|H|N
PBR|offen|V:228–280, F|klassisches Licht|Linearität und Material|15–35|H|M
Normal Maps|offen|F:58–91 DOT3, V ohne Tangente|kein TBN-Pfad|Tangenten und Texturen|6–14|H|M
Specular Map|offen|V:273–274, F|Materialglanz ohne belegten Map-Vertrag|Maske|3–7|M|N
Metallic/Roughness|offen|E/TachyonRes.cpp:1942–1973|keine expliziten Kanäle|Nebenformat|5–12|H|N
IBL|offen|F nur 2D|keine Probe|HDR-Umgebung|8–20|H|M
Dynamisches Licht|vorhanden|R:2395–2432,3535–3560|acht feste Slots|aktive IDs prüfen|2–5|H|M
Punktlicht|vorhanden|V:257–261, C/TClientGame.cpp:13817–13848|Distanzdämpfung am Vertex|Pixellicht|4–10|H|M
Spotlicht|teilweise|V:250–265|kein separater Kegel|Richtung und Winkel|3–7|M|M
Richtlicht|vorhanden|V:254, C/TClientGame.cpp:1842|Vertexlicht|Fragmentnormalen|3–8|H|M
Schattentiefe|offen|G, RenderTSQUARE ab 2627|Bodenprojektion und Auflage|Tiefenpass und Caster|12–25|H|H
CSM|offen|R:3265 und G|keine Kaskaden|Sonnenschatten|10–25|H|H
AO|offen|V und F|keine belegte AO-Maske|Materialkanal|2–6|M|N
SSAO|offen|R:839|Tiefe nicht abtastbar in diesem Pfad|Tiefenkopie|6–14|M|H
GTAO|offen|G|kein AO-Pass|Tiefe und Normalen|12–25|M|H
SSR|offen|G|keine Strahlverfolgung im Bildraum|Szenenfarbe und Tiefe|15–35|M|H
Bloom|offen|E/D3DDevice.cpp:923–946|altes Glow durch Shaderflag begrenzt|HDR-Pyramide|4–10|M|M
FXAA|offen|G|kein Endfilter|Weltfarbziel|2–5|M|N
SMAA|offen|G|kein Kantensatz|LUTs und Zwischenziele|5–10|M|M
TAA|offen|V und G|keine History|Motion, Jitter, Rejection|16–35|H|H
Motion Vectors|offen|V:18–42|keine Vorpose|Historie inkl. Knochen|10–24|M|H
Tiefenschärfe|offen|G|kein Fokuspass|Tiefe|5–12|N|M
Nebel|vorhanden|V:287–303, F und S|linear, exp, exp²|Grenztests|1–4|M|N
Volumetrischer Nebel|offen|V:287|nur Distanz|Tiefe, Lichtvolumen|15–35|M|H
Atmosphärische Streuung|offen|G Sky/Farimage|vorgefertigte Bilder|LUT und Sonne|10–22|M|M
GPU-Skinning|vorhanden|V:153–202, R:3454–3478|B4-Palette, CPU-Pose|aktive Länge messen|4–10|M|M
Hardware-Instancing|offen|R:3932–3985|keine Instanzbindung gefunden|Gruppenschlüssel und Shader|8–20|M|M
Compute-Rendering|offen|Generator:64–123 und R|kein dispatch belegt|Caps und Synchronisierung|15–40|M|H

## D3D9-Referenzbestand · VERIFIED

`C/TClient.rc:226–252` und `C/TClient.cpp:194–239` referenzieren Assembly-Ressourcen. `E/D3DDevice.cpp:625–755` trennt die frühere Shader- und VTF-Initialisierung, `E/wmesh_skinned_vertex.h` enthält separaten Bytecode. `C/res/VS_WMESH.vsh:36–71` rekonstruiert das Restgewicht, VS_MESH und VS_LVERTEX decken Mesh und farbige Vertices ab. Pixelprogramme schreiben oC0, überwiegend aus Farb- und zwei Texturoperanden. PS_MAP multipliziert eine Probe mit v0, PS_DETAILMAP und PS_SHADER enthalten zusätzliche Glanzrechnung. Als Referenz für Bildvergleiche aufbewahren. Belegung der dcl-Register aus allen 27 Dateien unter C/res folgt.

Datei|Profil|Eingaberegister und Sampler
---|---|---
PS_ADD.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_ADDSIGNED.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_ADDSIGNED2X.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_ADDSMOOTH.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_BLENDCURRENTALPHA.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_BLENDDIFFUSEALPHA.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_BLENDFACTORALPHA.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_BLENDTEXTUREALPHA.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_BLENDTEXTUREALPHAPM.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_DETAILMAP.psh|ps_2_0|v0 t0.xy t2.xy t3.xyz t4.xyz t5.xyz s0 s1
PS_DOTPRODUCT3.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_LERP.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_MAP.psh|ps_2_0|v0 t2.xy s0
PS_MODULATE.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_MODULATE2X.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_MODULATE4X.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_MODULATEALPHA_ADDCOLOR.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_MODULATECOLOR_ADDALPHA.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_MODULATEINVALPHA_ADDCOLOR.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_MODULATEINVCOLOR_ADDALPHA.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_MULTIPLYADD.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
PS_SHADER.psh|ps_2_0|v0 t0.xy t2.xy t3.xyz t4.xyz t5.xyz s0 s1
PS_STAGE1.psh|ps_2_0|v0 t0.xy s0
PS_SUBTRACT.psh|ps_2_0|v0 t0.xy t2.xy s0 s1
VS_LVERTEX.vsh|vs_2_x|v0 v1 v2
VS_MESH.vsh|vs_2_x|v0 v1 v2
VS_WMESH.vsh|vs_2_x|v0 v1 v2 v3 v4

Priorität haben getrennte Materialvarianten und ein reproduzierbarer Vergleich der Generatorausgabe. Ein Wechsel des API-Namens allein ändert diese Lichtrechnung nicht. Siehe [05 · Renderpipeline](05_RENDERING_PIPELINE.md) und [16 · Grafikfahrplan](16_GRAPHICS_MODERNIZATION_ROADMAP.md).

[Übersicht und Pfadschlüssel](README.md)
