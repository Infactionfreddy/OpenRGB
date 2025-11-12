@echo off
setlocal enabledelayedexpansion

::---------------------------------------------------------::
:: Source Code Backup Script                              ::
::                                                         ::
:: Creates timestamped backups of source code             ::
:: Usage: backup-sources.bat [DESCRIPTION]                ::
:: Example: backup-sources.bat "Before ZeroMQ changes"    ::
::---------------------------------------------------------::

echo ========================================
echo Source Code Backup Utility
echo ========================================
echo.

::---------------------------------------------------------::
:: Set backup directory                                    ::
::---------------------------------------------------------::
set BACKUP_ROOT=..\backups
set TIMESTAMP=%date:~-4%%date:~3,2%%date:~0,2%_%time:~0,2%%time:~3,2%%time:~6,2%
set TIMESTAMP=%TIMESTAMP: =0%
set DESCRIPTION=%~1

if not exist "%BACKUP_ROOT%" (
    mkdir "%BACKUP_ROOT%"
    echo Created backup directory: %BACKUP_ROOT%
)

::---------------------------------------------------------::
:: Create backup name                                      ::
::---------------------------------------------------------::
if "%DESCRIPTION%"=="" (
    set BACKUP_NAME=backup_%TIMESTAMP%
) else (
    set BACKUP_NAME=backup_%TIMESTAMP%_%DESCRIPTION%
)

set BACKUP_DIR=%BACKUP_ROOT%\%BACKUP_NAME%

echo Backup Name: %BACKUP_NAME%
echo Backup Path: %BACKUP_DIR%
echo.

::---------------------------------------------------------::
:: Create backup directory                                 ::
::---------------------------------------------------------::
if exist "%BACKUP_DIR%" (
    echo ERROR: Backup directory already exists!
    exit /b 1
)

mkdir "%BACKUP_DIR%"

::---------------------------------------------------------::
:: Copy source files                                       ::
::---------------------------------------------------------::
echo [1/7] Backing up Controllers...
xcopy /E /I /Q "..\Controllers" "%BACKUP_DIR%\Controllers\" > nul
if errorlevel 1 (
    echo ERROR: Failed to backup Controllers
    exit /b 1
)
echo   - Controllers backed up

echo [2/7] Backing up HeadsetControl client...
copy /Y "..\HeadsetControlClient.cpp" "%BACKUP_DIR%\" > nul
copy /Y "..\HeadsetControlClient.h" "%BACKUP_DIR%\" > nul
copy /Y "..\HeadsetControlExample.cpp" "%BACKUP_DIR%\" > nul 2>nul
echo   - HeadsetControl client backed up

echo [3/7] Backing up project configuration...
copy /Y "..\OpenRGB.pro" "%BACKUP_DIR%\" > nul
copy /Y "..\CMakeLists.txt" "%BACKUP_DIR%\" > nul 2>nul
echo   - Project files backed up

echo [4/7] Backing up build scripts...
xcopy /E /I /Q "..\scripts" "%BACKUP_DIR%\scripts\" > nul
echo   - Build scripts backed up

echo [5/7] Backing up dependencies configuration...
if exist "..\dependencies" (
    xcopy /E /I /Q "..\dependencies\cppzmq" "%BACKUP_DIR%\dependencies\cppzmq\" > nul 2>nul
)
echo   - Dependencies config backed up

echo [6/7] Backing up documentation...
copy /Y "..\*.md" "%BACKUP_DIR%\" > nul 2>nul
copy /Y "..\README*" "%BACKUP_DIR%\" > nul 2>nul
echo   - Documentation backed up

echo [7/7] Creating backup info file...
echo Backup Information > "%BACKUP_DIR%\BACKUP_INFO.txt"
echo ================== >> "%BACKUP_DIR%\BACKUP_INFO.txt"
echo. >> "%BACKUP_DIR%\BACKUP_INFO.txt"
echo Created: %date% %time% >> "%BACKUP_DIR%\BACKUP_INFO.txt"
echo Description: %DESCRIPTION% >> "%BACKUP_DIR%\BACKUP_INFO.txt"
echo. >> "%BACKUP_DIR%\BACKUP_INFO.txt"
echo Contents: >> "%BACKUP_DIR%\BACKUP_INFO.txt"
echo - Controllers directory >> "%BACKUP_DIR%\BACKUP_INFO.txt"
echo - HeadsetControl integration files >> "%BACKUP_DIR%\BACKUP_INFO.txt"
echo - OpenRGB.pro project file >> "%BACKUP_DIR%\BACKUP_INFO.txt"
echo - Build scripts >> "%BACKUP_DIR%\BACKUP_INFO.txt"
echo - Documentation >> "%BACKUP_DIR%\BACKUP_INFO.txt"
echo. >> "%BACKUP_DIR%\BACKUP_INFO.txt"

::---------------------------------------------------------::
:: Calculate backup size                                   ::
::---------------------------------------------------------::
set BACKUP_SIZE=0
for /r "%BACKUP_DIR%" %%F in (*) do (
    set /a BACKUP_SIZE+=%%~zF
)

set /a BACKUP_SIZE_MB=%BACKUP_SIZE%/1048576

echo   - Backup info created
echo.

::---------------------------------------------------------::
:: Summary                                                 ::
::---------------------------------------------------------::
echo ========================================
echo Backup Summary
echo ========================================
echo Status:      SUCCESS
echo Location:    %BACKUP_DIR%
echo Size:        %BACKUP_SIZE_MB% MB
echo Files:       
dir /s /b "%BACKUP_DIR%\*" 2>nul | find /c /v "" 
echo.
echo To restore this backup:
echo   1. Navigate to: %BACKUP_DIR%
echo   2. Copy files back to openrgb directory
echo ========================================
echo.

::---------------------------------------------------------::
:: List all backups                                        ::
::---------------------------------------------------------::
echo Recent backups:
dir /B /AD /O-D "%BACKUP_ROOT%" 2>nul | findstr /R "^backup_" | more +0

echo.
echo Backup completed successfully!
exit /b 0
