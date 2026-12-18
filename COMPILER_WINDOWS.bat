@echo off
setlocal
chcp 65001 >nul
rem ============================================================================
rem  Small Tone (NINE HANDS | DSP) - compilation locale du VST3 sous Windows
rem  Prerequis : Visual Studio 2022 (ou Build Tools 2022) avec "Developpement Desktop en C++",
rem              CMake 3.22 ou plus, Git (pour telecharger JUCE 8.0.15 au premier passage).
rem  Usage : double-clic, ou  COMPILER_WINDOWS.bat "C:\dossier\de\destination"
rem          (sans argument, le VST3 est copie dans le sous-dossier VST3 a cote de ce fichier)
rem  Option : set JUCE_DIR=C:\chemin\vers\JUCE  avant de lancer, pour utiliser un JUCE deja present.
rem ============================================================================
cd /d "%~dp0"
set "DEST=%~1"
if "%DEST%"=="" set "DEST=%~dp0VST3"

where cmake >nul 2>nul || (echo [ERREUR] CMake introuvable. Installez-le depuis https://cmake.org/download/ & pause & exit /b 1)

set "JUCEOPT="
if defined JUCE_DIR set "JUCEOPT=-DJUCE_DIR=%JUCE_DIR%"

echo.
echo === Configuration (Visual Studio 2022, x64) ===
cmake -B build -G "Visual Studio 17 2022" -A x64 %JUCEOPT%
if errorlevel 1 (echo [ERREUR] Configuration impossible. Verifiez Visual Studio 2022 et Git. & pause & exit /b 1)

echo.
echo === Compilation Release ===
cmake --build build --config Release --parallel
if errorlevel 1 (echo [ERREUR] La compilation a echoue. & pause & exit /b 1)

echo.
echo === Copie vers "%DEST%" ===
if not exist "%DEST%" mkdir "%DEST%"
if exist "%DEST%\Small Tone.vst3" rmdir /s /q "%DEST%\Small Tone.vst3"
xcopy /e /i /q /y "build\SmallTone_artefacts\Release\VST3\Small Tone.vst3" "%DEST%\Small Tone.vst3\" >nul
if errorlevel 1 (echo [ERREUR] Copie impossible : dossier protege, lancez en administrateur. & pause & exit /b 1)

echo.
echo Done : "%DEST%\Small Tone.vst3"
echo Relancez le scan des plug-ins dans Reaper.
pause
