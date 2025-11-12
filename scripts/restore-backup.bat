@echo off
setlocal enabledelayedexpansion

::---------------------------------------------------------::
:: Source Code Restore Script                             ::
::                                                         ::
:: Restores source code from a backup                     ::
:: Usage: restore-backup.bat [BACKUP_NAME]                ::
::---------------------------------------------------------::

echo ========================================
echo Source Code Restore Utility
echo ========================================
echo.

set BACKUP_ROOT=..\backups

::---------------------------------------------------------::
:: List available backups if no argument                  ::
::---------------------------------------------------------::
if "%~1"=="" (
    echo Available backups:
    echo.
    set COUNT=0
    for /f "tokens=*" %%D in ('dir /B /AD /O-D "%BACKUP_ROOT%\backup_*" 2^>nul') do (
        set /a COUNT+=1
        echo [!COUNT!] %%D
        if exist "%BACKUP_ROOT%\%%D\BACKUP_INFO.txt" (
            findstr "Description:" "%BACKUP_ROOT%\%%D\BACKUP_INFO.txt" 2>nul
        )
        echo.
    )
    
    if !COUNT!==0 (
        echo No backups found in %BACKUP_ROOT%
        exit /b 1
    )
    
    echo.
    echo Usage: %0 BACKUP_NAME
    echo Example: %0 backup_20251112_143052
    exit /b 0
)

::---------------------------------------------------------::
:: Validate backup exists                                  ::
::---------------------------------------------------------::
set BACKUP_NAME=%~1
set BACKUP_DIR=%BACKUP_ROOT%\%BACKUP_NAME%

if not exist "%BACKUP_DIR%" (
    echo ERROR: Backup not found: %BACKUP_DIR%
    echo.
    echo Run without arguments to see available backups.
    exit /b 1
)

echo Selected backup: %BACKUP_NAME%
echo Location: %BACKUP_DIR%
echo.

::---------------------------------------------------------::
:: Show backup info                                        ::
::---------------------------------------------------------::
if exist "%BACKUP_DIR%\BACKUP_INFO.txt" (
    echo Backup Information:
    type "%BACKUP_DIR%\BACKUP_INFO.txt"
    echo.
)

::---------------------------------------------------------::
:: Confirm restore                                         ::
::---------------------------------------------------------::
echo WARNING: This will overwrite current source files!
echo.
set /p CONFIRM="Continue with restore? (yes/no): "
if /i not "%CONFIRM%"=="yes" (
    echo Restore cancelled.
    exit /b 0
)

echo.
echo Starting restore...
echo.

::---------------------------------------------------------::
:: Create backup of current state before restore          ::
::---------------------------------------------------------::
echo [0/5] Creating safety backup of current state...
call "%~dp0backup-sources.bat" "before_restore"
if errorlevel 1 (
    echo ERROR: Failed to create safety backup
    exit /b 1
)
echo   - Safety backup created
echo.

::---------------------------------------------------------::
:: Restore files                                           ::
::---------------------------------------------------------::
echo [1/5] Restoring Controllers...
if exist "%BACKUP_DIR%\Controllers" (
    xcopy /E /I /Y /Q "%BACKUP_DIR%\Controllers" "..\Controllers\" > nul
    echo   - Controllers restored
) else (
    echo   - No Controllers in backup
)

echo [2/5] Restoring HeadsetControl client...
if exist "%BACKUP_DIR%\HeadsetControlClient.cpp" (
    copy /Y "%BACKUP_DIR%\HeadsetControlClient.cpp" "..\" > nul
    copy /Y "%BACKUP_DIR%\HeadsetControlClient.h" "..\" > nul
    echo   - HeadsetControl client restored
) else (
    echo   - No HeadsetControl files in backup
)

echo [3/5] Restoring project configuration...
if exist "%BACKUP_DIR%\OpenRGB.pro" (
    copy /Y "%BACKUP_DIR%\OpenRGB.pro" "..\" > nul
    echo   - OpenRGB.pro restored
) else (
    echo   - No OpenRGB.pro in backup
)

echo [4/5] Restoring build scripts...
if exist "%BACKUP_DIR%\scripts" (
    xcopy /E /I /Y /Q "%BACKUP_DIR%\scripts" "..\scripts\" > nul
    echo   - Build scripts restored
) else (
    echo   - No scripts in backup
)

echo [5/5] Restoring documentation...
if exist "%BACKUP_DIR%\*.md" (
    copy /Y "%BACKUP_DIR%\*.md" "..\" > nul 2>nul
    echo   - Documentation restored
) else (
    echo   - No documentation in backup
)

echo.

::---------------------------------------------------------::
:: Summary                                                 ::
::---------------------------------------------------------::
echo ========================================
echo Restore Summary
echo ========================================
echo Status:        SUCCESS
echo Restored from: %BACKUP_NAME%
echo.
echo IMPORTANT: You should rebuild the project:
echo   cd ..
echo   scripts\build-windows-vs2022-nmake.bat 5.15.0 64
echo ========================================
echo.
echo Restore completed successfully!
exit /b 0
