# Messanhang · Projektregister

MEASURED · Git-Index, Pfade auf dem Datenträger, XML-Auswertung aller versionierten Eigenprojekte. Zeilen einschließlich Kommentaren und Leerzeilen. Auswahl nach Verzeichnis, keine rechtliche Urheberschaftsprüfung. Erweiterungen cpp, c, h, hpp, inl, cs, sc, ts, tsx, js, jsx. Ohne Lib/3rdParty, Buildausgaben, TRenderShaders.h, TCML.cpp, TCML.cpp.h, TCML.l.cpp und `*.Designer.cs`. Einzelne eingebettete Fremdanteile oder generierte Tabellen können enthalten sein. Tests zählen mit.

Bereich|Dateien|Zeilen
---|---:|---:
Client|561|242316
Lib/Own/Engine Lib|150|57809
Lib/Own/GameConfig|2|483
Lib/Own/HwidLib|15|1543
Lib/Own/TCML|5|1164
Lib/Own/TChart|5|15342
Lib/Own/TComp|35|10919
Lib/Own/TNetLib|23|4490
Lib/Own/TProtocol|8|8781
Lib/Own/TServerSystem|3|1837
Lib/Own/TachyonControl|49|50351
Servers/.NET und Bot|473|93426
Servers/C++|301|180497
Tools|230|55304
WEB|108|3419
Gesamt|1968|727681

## Deklarierte Ziele

VERIFIED · Alle expliziten Werte über Konfigurationen vereinigt. Leere Angaben bedeuten SDK-Standard oder nicht im Projekt spezifiziert. Abhängigkeiten sind direkte ProjectReference-Einträge. Die Zugehörigkeit zur Root-Solution gibt keine Auskunft über gestartete Prozesse.

Projekt|Typ oder SDK|Framework bzw. Toolset|In osiris.slnx|Direkte Projektreferenzen
---|---|---|---|---
Client/TClient/HwidLib.vcxproj|StaticLibrary|v143|–|–
Client/TClient/TClient.vcxproj|Application|v143|–|–
Lib/Own/Engine Lib/Engine Lib/Engine Lib.vcxproj|StaticLibrary|v143|–|–
Lib/Own/HwidLib/HwidLib/HwidLib.vcxproj|StaticLibrary|v143|–|–
Lib/Own/TCML/TCML/TCML.vcxproj|StaticLibrary|v143|–|–
Lib/Own/TChart/TChart/TChart.vcxproj|StaticLibrary|v143|–|–
Lib/Own/TComp/TComp/TComp.vcxproj|StaticLibrary|v143|–|–
Lib/Own/TNetLib/TNetLib/TNetLib.vcxproj|StaticLibrary|v143|–|–
Lib/Own/TProtocol/include/TProtocol.vcxproj|Utility|v143|–|–
Lib/Own/TServerSystem/TServerSystem.vcxproj|Application, StaticLibrary|v143|–|–
Lib/Own/TachyonControl/TachyonControl.vcxproj|StaticLibrary|v143|–|–
Servers/TBRSvr/TBRSvr.vcxproj|Application|v143|–|–
Servers/TBoWSvr/TBoWSvr.vcxproj|Application|v143|–|–
Servers/TBot/TBot.Tests/TBot.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TBot, TLogin.Protocol
Servers/TBot/TBot.csproj|Exe|net10.0|ja|TLogin.Protocol
Servers/TControlSvr.Net/TControl.Data.Tests/TControl.Data.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TControl.Data
Servers/TControlSvr.Net/TControl.Data/TControl.Data.csproj|Microsoft.NET.Sdk|net10.0|ja|TControl.Protocol
Servers/TControlSvr.Net/TControl.Protocol.Tests/TControl.Protocol.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TControl.Protocol
Servers/TControlSvr.Net/TControl.Protocol/TControl.Protocol.csproj|Microsoft.NET.Sdk|net10.0|ja|–
Servers/TControlSvr.Net/TControl.Server.Tests/TControl.Server.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TControl.Protocol, TControl.Data, TControl.Server
Servers/TControlSvr.Net/TControl.Server/TControl.Server.csproj|Microsoft.NET.Sdk.Worker|net10.0|ja|TControl.Protocol, TControl.Data
Servers/TControlSvr/TControlSvr.vcxproj|Application|v143|–|–
Servers/TLogSvr/4SLogServer.vcxproj|Application|v143|–|–
Servers/TLoginSvr.Net/TLogin.Data.Tests/TLogin.Data.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TLogin.Data
Servers/TLoginSvr.Net/TLogin.Data/TLogin.Data.csproj|Microsoft.NET.Sdk|net10.0|ja|TLogin.Protocol
Servers/TLoginSvr.Net/TLogin.Protocol.Tests/TLogin.Protocol.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TLogin.Protocol
Servers/TLoginSvr.Net/TLogin.Protocol/TLogin.Protocol.csproj|Microsoft.NET.Sdk|net10.0|ja|–
Servers/TLoginSvr.Net/TLogin.Server.Tests/TLogin.Server.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TLogin.Protocol, TLogin.Data, TLogin.Server
Servers/TLoginSvr.Net/TLogin.Server/TLogin.Server.csproj|Microsoft.NET.Sdk.Worker|net10.0|ja|TLogin.Protocol, TLogin.Data
Servers/TLoginSvr/TLoginSvr.vcxproj|Application|v143|–|–
Servers/TMapSvr.Net/TMap.Data.Tests/TMap.Data.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TMap.Data
Servers/TMapSvr.Net/TMap.Data/TMap.Data.csproj|Microsoft.NET.Sdk|net10.0|ja|TMap.Protocol
Servers/TMapSvr.Net/TMap.Protocol.Tests/TMap.Protocol.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TMap.Protocol
Servers/TMapSvr.Net/TMap.Protocol/TMap.Protocol.csproj|Microsoft.NET.Sdk|net10.0|ja|–
Servers/TMapSvr.Net/TMap.Server.Tests/TMap.Server.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TMap.Protocol, TMap.Server
Servers/TMapSvr.Net/TMap.Server/TMap.Server.csproj|Microsoft.NET.Sdk.Worker|net10.0|ja|TMap.Protocol, TMap.Data
Servers/TMapSvr/TMapSvr.vcxproj|Application|v143|–|–
Servers/TNetLib/TNetLib.vcxproj|StaticLibrary|v143|–|–
Servers/TPatchSvr.Net/TPatch.Data/TPatch.Data.csproj|Microsoft.NET.Sdk|net10.0|ja|–
Servers/TPatchSvr.Net/TPatch.Protocol.Tests/TPatch.Protocol.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TPatch.Protocol
Servers/TPatchSvr.Net/TPatch.Protocol/TPatch.Protocol.csproj|Microsoft.NET.Sdk|net10.0|ja|–
Servers/TPatchSvr.Net/TPatch.Server.Tests/TPatch.Server.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TPatch.Protocol, TPatch.Data, TPatch.Server
Servers/TPatchSvr.Net/TPatch.Server/TPatch.Server.csproj|Microsoft.NET.Sdk.Worker|net10.0|ja|TPatch.Protocol, TPatch.Data
Servers/TPatchSvr/TPatchSvr.vcxproj|Application|v143|–|–
Servers/TWorldSvr.Net/TWorld.Data.Tests/TWorld.Data.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TWorld.Data
Servers/TWorldSvr.Net/TWorld.Data/TWorld.Data.csproj|Microsoft.NET.Sdk|net10.0|ja|–
Servers/TWorldSvr.Net/TWorld.Protocol.Tests/TWorld.Protocol.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TWorld.Protocol
Servers/TWorldSvr.Net/TWorld.Protocol/TWorld.Protocol.csproj|Microsoft.NET.Sdk|net10.0|ja|–
Servers/TWorldSvr.Net/TWorld.Server.Tests/TWorld.Server.Tests.csproj|Microsoft.NET.Sdk|net10.0|ja|TWorld.Protocol, TWorld.Server
Servers/TWorldSvr.Net/TWorld.Server/TWorld.Server.csproj|Microsoft.NET.Sdk.Worker|net10.0|ja|TWorld.Protocol, TWorld.Data
Servers/TWorldSvr/TWorldSvr.vcxproj|Application|v143|–|–
Tools/ClassicPort/ClassicPort.csproj|Exe|net10.0|ja|–
Tools/GenesisPort/GenesisPort.csproj|Exe|net10.0|ja|–
Tools/Happy/Happy.vcxproj|Application|v143|–|–
Tools/OfficialPort/OfficialPort.csproj|Exe|net10.0|ja|–
Tools/TCMLParser/TCMLParser.vcxproj|Application|v143|–|–
Tools/TLauncher.Core/TLauncher.Core.csproj|Microsoft.NET.Sdk|net10.0|ja|TPatch.Protocol
Tools/TLauncher.Net/TLauncher.Net.csproj|Exe|net10.0|ja|TLauncher.Core
Tools/TLauncher.Wpf/TLauncher.Wpf.csproj|WinExe|net10.0-windows|ja|TLauncher.Core
Tools/TLauncher/4Story.vcxproj|Application|v143|–|–

## Lösungen und Projektzahl

- Client/TClient.sln · 6
- Lib/Own/Engine Lib/Engine Lib.sln · 1
- Lib/Own/HwidLib/HwidLib.sln · 1
- Lib/Own/TCML/TCML.sln · 1
- Lib/Own/TChart/TChart.sln · 1
- Lib/Own/TComp/TComp.sln · 1
- Lib/Own/TNetLib/TNetLib.sln · 1
- Lib/Own/TachyonControl/TachyonControl.sln · 1
- Servers/TBot/TBot.slnx · 3
- Servers/TControlSvr.Net/TControlSvr.slnx · 6
- Servers/TLogSvr/4SLogServer.sln · 1
- Servers/TLoginSvr.Net/TLoginSvr.slnx · 6
- Servers/TMapSvr.Net/TMapSvr.slnx · 6
- Servers/TPatchSvr.Net/TPatchSvr.slnx · 5
- Servers/TServer.sln · 9
- Servers/TWorldSvr.Net/TWorldSvr.slnx · 6
- Tools/Happy/Happy.sln · 1
- Tools/TCMLParser/TCMLParser.sln · 3
- Tools/TLauncher.slnx · 4
- Tools/TLauncher/4Story.sln · 1
- osiris.slnx · 37

## Spieldaten nach Endung

MEASURED · Dateianzahl im Index, keine Inhaltsprüfung.

- Action · .tac × 143
- Cache · ohne Endung × 5, .txt × 1
- Img · .png × 29, .tim × 11, .tis × 11, .araz × 2
- MAP · .tmu × 85, .tma × 10
- Media · .tmd × 814
- Mesh · .tmh × 215
- OBJ · .tob × 9
- SFX · .tfx × 9
- Skin · .ttx × 135, .araz × 26

[Einordnung](02_REPOSITORY_STRUCTURE.md) · [Übersicht](README.md)
