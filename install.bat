@echo off
setlocal

:: ============================================================================
:: Text Combiner - Installer
:: Copies textcombine.exe to C:\Windows and registers context menu verb
:: ============================================================================

set "SCRIPT_DIR=%~dp0"
set "SRC_EXE=%SCRIPT_DIR%bin\textcombine.exe"
set "DST_EXE=C:\Windows\textcombine.exe"

:: Check for admin privileges
net session >nul 2>&1
if errorlevel 1 (
    echo Requesting administrator privileges...
    powershell -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

echo ============================================
echo   Text Combiner - Installer
echo ============================================
echo.

if not exist "%SRC_EXE%" (
    echo ERROR: textcombine.exe not found.
    echo Please run build.bat first.
    echo Expected: %SRC_EXE%
    echo.
    pause
    exit /b 1
)
:: Step 1: Unregister old COM DLL if present
if exist "C:\Windows\textcombine.dll" (
    echo [0] Cleaning up old COM DLL...
    regsvr32 /u /s "C:\Windows\textcombine.dll"
    del /f "C:\Windows\textcombine.dll" >nul 2>&1
)
:: Clean up all old registry entries
reg delete "HKCR\*\shellex\ContextMenuHandlers\TextCombiner" /f >nul 2>&1
reg delete "HKCR\*\shell\CombineTextFiles" /f >nul 2>&1
reg delete "HKCR\*\shell\CombineTextToNewFile" /f >nul 2>&1

:: Step 2: Copy exe to C:\Windows
echo [1/2] Installing textcombine.exe to C:\Windows...
copy /Y "%SRC_EXE%" "%DST_EXE%" >nul
if errorlevel 1 (
    echo ERROR: Failed to copy textcombine.exe
    pause
    exit /b 1
)
echo   OK

:: Step 3: Register shell verb (Shift+Right-Click only)
echo [2/2] Adding context menu entry...
reg add "HKCR\*\shell\CombineTextToNewFile" /ve /d "Combine Text to New File" /f >nul
reg add "HKCR\*\shell\CombineTextToNewFile" /v "Extended" /t REG_SZ /d "" /f >nul
reg add "HKCR\*\shell\CombineTextToNewFile\command" /ve /d "\"%DST_EXE%\"" /f >nul
echo   OK
echo.
echo ============================================
echo   Installation Complete!
echo ============================================
echo.
echo Shift+Right-Click on selected files
echo to see "Combine Text to New File" in the context menu.
echo.
pause
endlocal
exit /b 0