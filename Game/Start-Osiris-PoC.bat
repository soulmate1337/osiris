@echo off
rem Starts the graphics proof of concept (Game\PoC\TClient.exe) against the Osiris server.
rem The normal Game\TClient.exe is not touched. Pause or Home key: new look on/off.
rem Settings: GraphicsPoC.ini in this folder.
rem   Start-Osiris-PoC.bat                   -> 5.9.107.48:4816
rem   Start-Osiris-PoC.bat 127.0.0.1 4816    -> any address and port
setlocal
set "SERVER=5.9.107.48"
set "PORT=4816"
if not "%~1"=="" set "SERVER=%~1"
if not "%~2"=="" set "PORT=%~2"

rem The game loads its files relative to the Game folder. The exe keeps its name, in a
rem folder of its own, because the client checks the name.
cd /d "%~dp0"
rem Take over an update that was put there while the game was running. Builds still being
rem worked on stay in build\msvc-x86\bin and are not used.
if exist "PoC\TClient.new" move /y "PoC\TClient.new" "PoC\TClient.exe" >nul 2>&1
if not exist "PoC\TClient.exe" (
    echo PoC\TClient.exe was not found in %~dp0
    echo Build it with .\Client\build.ps1 and copy build\msvc-x86\bin\TClient.exe to Game\PoC\
    pause
    exit /b 1
)

start "" "%~dp0PoC\TClient.exe" %SERVER% %PORT%
