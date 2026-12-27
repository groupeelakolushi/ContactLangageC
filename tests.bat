@echo off
rem tests.bat - compile et lance les tests du module de donnees (sans interface).
cd /d "%~dp0"
setlocal

set "VCVARS="
if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS goto pas_de_vs

call "%VCVARS%" >nul
if not exist build mkdir build

cl /nologo /W3 /DUNICODE /D_UNICODE /DCNDCI_TEST /utf-8 /Fe:build\test_donnees.exe /Fo:build\ test_donnees.c src\donnees.c
if errorlevel 1 goto echec
build\test_donnees.exe
exit /b %errorlevel%

:pas_de_vs
echo [ERREUR] Visual Studio (cl.exe) est introuvable.
exit /b 1

:echec
echo [ERREUR] La compilation des tests a echoue.
exit /b 1
