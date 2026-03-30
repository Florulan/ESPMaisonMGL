@echo off
cls
title DEMO AUTOMATE IA - ESP32-C6
color 0B

:: --- CONFIGURATION DU CHEMIN PYTHON ---
:: On utilise le chemin spécifique à l'environnement PlatformIO que tu as montré plus haut
set "PY="C:\.platformio\python3\python.exe""

:: --- SE DEPLACER DANS LE DOSSIER ---
cd /d "%~dp0\scripts"

echo ======================================================
echo           BIENVENUE DANS LA DEMO AUTOMATE IA
echo ======================================================
echo Python detecte : %PY%
echo Dossier : %CD%
echo.

:MENU
echo 1. Lancer la demo complete (Acquisition + IA + Playback)
echo 2. Lancer uniquement le Playback (Rejouer la derniere IA)
echo 3. Quitter
echo.
set /p choice="Choisis une option (1-3) : "

if "%choice%"=="1" goto FULL_DEMO
if "%choice%"=="2" goto PLAYBACK_ONLY
if "%choice%"=="3" exit
goto MENU

:FULL_DEMO
echo.
echo [ETAPE 1/3] : COLLECTE DES DONNEES
echo -- Appuie sur le bouton 22 de l'ESP32 pour START/STOP.
"%PY%" collecteur.py
timeout /t 2 >nul
if errorlevel 1 goto ERROR

echo.
echo [ETAPE 2/3] : ENTRAINEMENT IA 
"%PY%" IA.py
timeout /t 1 >nul
if errorlevel 1 goto ERROR

:PLAYBACK_ONLY
echo.
echo [ETAPE 3/3] : PLAYBACK SUR ESP32
"%PY%" player.py
if errorlevel 1 goto ERROR

echo.
echo ======================================================
echo    DEMO TERMINEE AVEC SUCCES !
echo ======================================================
pause
goto MENU

:ERROR
echo.
echo [!] Une erreur est survenue lors de l'execution.
echo Verifie que tes fichiers .py sont bien dans le dossier :
echo %CD%
pause
goto MENU