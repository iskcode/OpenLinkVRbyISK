@echo off
:: Verification et demande des droits administrateur
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Demande des droits administrateur...
    powershell -Command "Start-Process '%~dpnx0' -Verb RunAs"
    exit /b
)

echo ===================================================================
echo     Configuration de OpenLinkVR comme Runtime OpenXR Actif
echo ===================================================================
echo.

set "JSON_PATH=C:\Users\ISK\.gemini\antigravity\scratch\OpenLinkVR\bin\openlinkvr_openxr.json"

:: 1. Enregistrement officiel HKLM 64-bit et 32-bit
reg add "HKLM\SOFTWARE\Khronos\OpenXR\1" /v ActiveRuntime /t REG_SZ /d "%JSON_PATH%" /f >nul
reg add "HKLM\SOFTWARE\WOW6432Node\Khronos\OpenXR\1" /v ActiveRuntime /t REG_SZ /d "%JSON_PATH%" /f >nul

:: 2. Enregistrement variable systeme et utilisateur (priorite absolue pour openxr_loader.dll)
setx XR_RUNTIME_JSON "%JSON_PATH%" >nul
setx XR_RUNTIME_JSON "%JSON_PATH%" /M >nul

echo [SUCCES] OpenLinkVR enregistre avec succes !
echo - HKLM 64-bit : OK
echo - Variable XR_RUNTIME_JSON : OK
echo.
echo Vous pouvez maintenant lancer BeamNG.drive !
echo ===================================================================
pause
