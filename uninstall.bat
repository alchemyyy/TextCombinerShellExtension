@echo off
setlocal

:: ============================================================================
:: Text Combiner - Uninstaller
:: ============================================================================

set "DST_EXE=C:\Windows\textcombine.exe"
set "DST_DLL=C:\Windows\textcombine.dll"

:: Check for admin privileges
net session >nul 2>&1
if errorlevel 1 (
    echo Requesting administrator privileges...
    powershell -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

echo ============================================
echo   Text Combiner - Uninstaller
echo ============================================
echo.

:: Remove all registry entries (current and legacy)
echo [1/2] Removing context menu entries...
reg delete "HKCR\*\shell\CombineTextToNewFile" /f >nul 2>&1
reg delete "HKCR\*\shell\CombineTextFiles" /f >nul 2>&1
reg delete "HKCR\*\shellex\ContextMenuHandlers\TextCombiner" /f >nul 2>&1
:: Unregister old COM DLL if present
if exist "%DST_DLL%" (
    regsvr32 /u /s "%DST_DLL%"
)
echo   OK

:: Remove files
echo [2/2] Removing files from C:\Windows...
if exist "%DST_DLL%" del /f "%DST_DLL%" >nul 2>&1
if exist "%DST_EXE%" (
    del /f "%DST_EXE%" >nul 2>&1
    if exist "%DST_EXE%" (
        echo   WARNING: Could not delete %DST_EXE%
        echo   It may be in use. Delete manually after restart.
    ) else (
        echo   OK
    )
) else (
    echo   Not found ^(already removed^)
)

echo.
echo ============================================
echo   Uninstallation Complete!
echo ============================================
echo.
pause
endlocal
exit /b 0