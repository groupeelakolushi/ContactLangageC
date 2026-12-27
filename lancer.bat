@echo off
rem lancer.bat - compile si besoin puis ouvre le Carnet de contacts.
cd /d "%~dp0"

if not exist "build\CarnetContacts.exe" (
    echo Compilation en cours...
    call build.bat
    if errorlevel 1 (
        echo.
        echo La compilation a echoue : l'application ne peut pas demarrer.
        pause
        exit /b 1
    )
)

start "" "build\CarnetContacts.exe"
exit /b 0
