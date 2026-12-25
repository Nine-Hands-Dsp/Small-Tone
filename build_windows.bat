@echo off
setlocal
rem Small Tone - compilation locale du VST3 (Windows, Visual Studio 2022 + CMake 3.22+)
rem   build_windows.bat           -> dist\Small Tone.vst3
rem   build_windows.bat install   -> copie aussi dans C:\Program Files\Common Files\VST3 (invite en administrateur)
rem JUCE 8.0.15 est telecharge en zip au premier passage (ou dossier JUCE\ a cote de ce fichier, ou set JUCE_DIR=...).
cd /d "%~dp0"
where cmake >nul 2>nul || (echo [ERREUR] CMake introuvable : https://cmake.org/download/ & pause & exit /b 1)
set "P=%~dp0"
if not "%P:~200%"=="" echo [ATTENTION] chemin tres long : rapprochez le dossier de la racine du disque (limite Windows de 260 caracteres).
if exist "build\_deps\juce-subbuild" if not exist "build\CMakeCache.txt" rmdir /s /q "build\_deps"
set "JOPT="
if defined JUCE_DIR set "JOPT=-DJUCE_DIR=%JUCE_DIR%"
cmake -B build -G "Visual Studio 17 2022" -A x64 %JOPT%
if errorlevel 1 (echo [ERREUR] configuration impossible : verifiez Visual Studio 2022 et la connexion. & rmdir /s /q "build\_deps" 2>nul & pause & exit /b 1)
cmake --build build --config Release --parallel
if errorlevel 1 (echo [ERREUR] la compilation a echoue. & pause & exit /b 1)
if exist "dist\Small Tone.vst3" rmdir /s /q "dist\Small Tone.vst3"
xcopy /e /i /q /y "build\SmallTone_artefacts\Release\VST3\Small Tone.vst3" "dist\Small Tone.vst3\" >nul
if /i "%~1"=="install" (
  if exist "C:\Program Files\Common Files\VST3\Small Tone.vst3" rmdir /s /q "C:\Program Files\Common Files\VST3\Small Tone.vst3"
  xcopy /e /i /q /y "dist\Small Tone.vst3" "C:\Program Files\Common Files\VST3\Small Tone.vst3\" >nul || echo [ERREUR] copie impossible : lancez en administrateur.
)
echo Done : "%~dp0dist\Small Tone.vst3"
pause
