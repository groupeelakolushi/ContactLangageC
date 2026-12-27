@echo off
rem build.bat - compile le Carnet de contacts (C / Win32) en build\CarnetContacts.exe
rem Utilise Visual Studio (cl.exe). A lancer depuis le dossier du projet.
setlocal

rem --- 1. Trouver l'environnement de compilation Visual Studio -------------
set "VCVARS="
if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS goto pas_de_vs

call "%VCVARS%" >nul

rem --- 2. Dossier de sortie ------------------------------------------------
if not exist build mkdir build

rem --- 3. Compiler et lier -------------------------------------------------
cl /nologo /W3 /DUNICODE /D_UNICODE /utf-8 /O2 /MT /Fe:build\CarnetContacts.exe /Fo:build\ main.c src\donnees.c src\peripheriques.c src\interface.c /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:app.manifest user32.lib gdi32.lib comctl32.lib setupapi.lib uxtheme.lib
if errorlevel 1 goto echec

echo.
echo Compilation reussie : build\CarnetContacts.exe
exit /b 0

:pas_de_vs
echo [ERREUR] Visual Studio (cl.exe) est introuvable.
echo Installez "Visual Studio Build Tools" avec la charge de travail C++.
exit /b 1

:echec
echo [ERREUR] La compilation a echoue.
exit /b 1
