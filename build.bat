@echo off
setlocal

echo ===================================================
echo     Compilation de OpenLinkVR (MSVC x64)
echo ===================================================

call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"

if not exist bin mkdir bin

echo.
echo [1/2] Compilation du Runtime OpenXR (openlinkvr_openxr.dll)...
cl.exe /std:c++20 /O2 /EHsc /MD /DOPENLINKVR_EXPORTS ^
    /Iinclude /Isrc ^
    src\runtime\openxr_runtime.cpp ^
    src\encoder\nvenc_d3d12.cpp ^
    src\transport\usb_adb_manager.cpp ^
    src\transport\alvr_streamer.cpp ^
    /Fe:bin\openlinkvr_openxr.dll /LD ^
    /link d3d12.lib dxgi.lib ws2_32.lib advapi32.lib user32.lib shell32.lib

if %ERRORLEVEL% neq 0 (
    echo [ERREUR] Echec de compilation du Runtime OpenXR.
    exit /b %ERRORLEVEL%
)

echo.
echo [2/2] Compilation du Dashboard Launcher (OpenLinkVR_native.exe)...
cl.exe /std:c++20 /O2 /EHsc /MD /DUNICODE /D_UNICODE ^
    /Iinclude /Isrc ^
    src\gui\main.cpp ^
    src\gui\app_window.cpp ^
    src\transport\usb_adb_manager.cpp ^
    /Fe:bin\OpenLinkVR_native.exe ^
    /link comctl32.lib gdi32.lib advapi32.lib user32.lib shell32.lib /SUBSYSTEM:WINDOWS

if %ERRORLEVEL% neq 0 (
    echo [ERREUR] Echec de compilation du Dashboard Launcher.
    exit /b %ERRORLEVEL%
)

echo.
echo ===================================================
echo     Succes ! OpenLinkVR est pret dans le dossier bin\
echo ===================================================
copy /Y src\runtime\openlinkvr_openxr.json bin\openlinkvr_openxr.json >nul
del *.obj bin\*.exp bin\*.lib 2>nul
endlocal
