@echo off
setlocal

:: ============================================================================
:: Text Combiner - Build Script
:: Run from Visual Studio Developer Command Prompt
:: ============================================================================

echo ============================================
echo   Text Combiner - Build
echo ============================================
echo.

set "SCRIPT_DIR=%~dp0"
set "SRC_DIR=%SCRIPT_DIR%src"
set "OUT_DIR=%SCRIPT_DIR%bin"

if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"

echo Building textcombine.exe...
cl.exe /nologo /O2 /W3 /DUNICODE /D_UNICODE ^
    "%SRC_DIR%\textcombine.c" ^
    /Fe:"%OUT_DIR%\textcombine.exe" ^
    /link shell32.lib user32.lib ole32.lib oleaut32.lib uuid.lib shlwapi.lib
if errorlevel 1 (
    echo ERROR: Failed to build textcombine.exe
    exit /b 1
)

del /q "%OUT_DIR%\*.obj" 2>nul
echo.
echo Build complete: %OUT_DIR%\textcombine.exe
echo.
echo Next: install.bat ^(as admin^)
echo.

endlocal
exit /b 0