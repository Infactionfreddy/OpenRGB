#############################################################
# OpenRGB MSVC Build Script fuer Windows                    #
# Automatische Pruefung und Installation aller Dependencies #
#############################################################

param(
    [string]$QtVersion = "5.15.0",
    [string]$MSVCVersion = "2022",
    [string]$Bits = "64"
)

Write-Host "`n=============================================" -ForegroundColor Cyan
Write-Host "  OpenRGB MSVC Build Script" -ForegroundColor Cyan
Write-Host "=============================================" -ForegroundColor Cyan

#############################################################
# 1. MSVC BUILD TOOLS PRUEFEN
#############################################################
Write-Host "`n[1/6] Pruefe MSVC Build Tools..." -ForegroundColor Yellow

$msvcPaths = @(
    "C:\Program Files (x86)\Microsoft Visual Studio\$MSVCVersion\BuildTools\VC\Auxiliary\Build\vcvarsall.bat",
    "C:\Program Files (x86)\Microsoft Visual Studio\$MSVCVersion\Community\VC\Auxiliary\Build\vcvarsall.bat",
    "C:\Program Files (x86)\Microsoft Visual Studio\$MSVCVersion\Professional\VC\Auxiliary\Build\vcvarsall.bat",
    "C:\Program Files (x86)\Microsoft Visual Studio\$MSVCVersion\Enterprise\VC\Auxiliary\Build\vcvarsall.bat",
    "C:\Program Files\Microsoft Visual Studio\$MSVCVersion\BuildTools\VC\Auxiliary\Build\vcvarsall.bat",
    "C:\Program Files\Microsoft Visual Studio\$MSVCVersion\Community\VC\Auxiliary\Build\vcvarsall.bat"
)

$vcvarsall = $null
foreach ($path in $msvcPaths) {
    if (Test-Path $path) {
        $vcvarsall = $path
        Write-Host "  [OK] Gefunden: $path" -ForegroundColor Green
        break
    }
}

if (-not $vcvarsall) {
    Write-Host "  [FEHLER] MSVC Build Tools NICHT gefunden!" -ForegroundColor Red
    Write-Host "`n  INSTALLATION ERFORDERLICH:" -ForegroundColor Yellow
    Write-Host "  1. Lade Visual Studio Build Tools herunter:" -ForegroundColor White
    Write-Host "     https://aka.ms/vs/17/release/vs_BuildTools.exe" -ForegroundColor Cyan
    Write-Host "`n  2. Installiere folgende Komponenten:" -ForegroundColor White
    Write-Host "     - Desktop development with C++" -ForegroundColor Gray
    Write-Host "     - MSVC v143 - VS 2022 C++ x64/x86 build tools" -ForegroundColor Gray
    Write-Host "     - Windows 10 SDK" -ForegroundColor Gray
    Write-Host "`n  3. Starte dieses Script erneut nach der Installation" -ForegroundColor White
    Write-Host "`n  Alternative: Visual Studio Community Edition (kostenlos):" -ForegroundColor Yellow
    Write-Host "     https://visualstudio.microsoft.com/de/downloads/" -ForegroundColor Cyan
    Write-Host ""
    
    # Oeffne Download-Seite
    $response = Read-Host "  Download-Seite oeffnen? (J/N)"
    if ($response -eq "J" -or $response -eq "j") {
        Start-Process "https://aka.ms/vs/17/release/vs_BuildTools.exe"
    }
    
    exit 1
}

#############################################################
# 2. QT INSTALLATION PRUEFEN
#############################################################
Write-Host "`n[2/6] Pruefe Qt Installation..." -ForegroundColor Yellow

# Finde Qt-Pfad basierend auf MSVC Version
$qtMsvcPath = "C:\Qt\$QtVersion\msvc"
$qtFound = $false
$qtActualPath = ""

if ($Bits -eq "64") {
    $qtPaths = @(
        "C:\Qt\$QtVersion\msvc2019_64",
        "C:\Qt\$QtVersion\msvc2022_64",
        "C:\Qt\$QtVersion\msvc2017_64",
        "C:\Qt\$QtVersion\msvc2015_64"
    )
} else {
    $qtPaths = @(
        "C:\Qt\$QtVersion\msvc2019",
        "C:\Qt\$QtVersion\msvc2017"
    )
}

foreach ($path in $qtPaths) {
    if (Test-Path "$path\bin\qmake.exe") {
        $qtActualPath = $path
        $qtFound = $true
        Write-Host "  [OK] Gefunden: $qtActualPath" -ForegroundColor Green
        break
    }
}

if (-not $qtFound) {
    Write-Host "  [FEHLER] Qt MSVC Version NICHT gefunden!" -ForegroundColor Red
    Write-Host "`n  INSTALLATION ERFORDERLICH:" -ForegroundColor Yellow
    Write-Host "  1. Lade Qt Online Installer:" -ForegroundColor White
    Write-Host "     https://www.qt.io/download-qt-installer" -ForegroundColor Cyan
    Write-Host "`n  2. Installiere Qt $QtVersion mit MSVC 2019 oder 2022" -ForegroundColor White
    Write-Host "`n  3. Starte dieses Script erneut" -ForegroundColor White
    
    $response = Read-Host "`n  Download-Seite oeffnen? (J/N)"
    if ($response -eq "J" -or $response -eq "j") {
        Start-Process "https://www.qt.io/download-qt-installer"
    }
    
    exit 1
}

#############################################################
# 3. JOM PRUEFEN/INSTALLIEREN
#############################################################
Write-Host "`n[3/6] Pruefe jom (parallel make tool)..." -ForegroundColor Yellow

$jomPath = "C:\Qt\jom"
$jomExe = "$jomPath\jom.exe"

if (-not (Test-Path $jomExe)) {
    Write-Host "  jom nicht gefunden - wird heruntergeladen..." -ForegroundColor Yellow
    
    New-Item -ItemType Directory -Path $jomPath -Force | Out-Null
    
    $jomUrl = "https://download.qt.io/official_releases/jom/jom_1_1_4.zip"
    $jomZip = "$jomPath\jom.zip"
    
    try {
        Write-Host "  Lade jom herunter..." -ForegroundColor Gray
        Invoke-WebRequest -Uri $jomUrl -OutFile $jomZip -UseBasicParsing
        
        Write-Host "  Entpacke jom..." -ForegroundColor Gray
        Expand-Archive -Path $jomZip -DestinationPath $jomPath -Force
        Remove-Item $jomZip
        
        if (Test-Path $jomExe) {
            Write-Host "  [OK] jom erfolgreich installiert: $jomExe" -ForegroundColor Green
        } else {
            throw "jom.exe nicht gefunden nach Extraktion"
        }
    } catch {
        Write-Host "  [FEHLER] jom Download fehlgeschlagen: $($_.Exception.Message)" -ForegroundColor Red
        Write-Host "`n  Manuelle Installation:" -ForegroundColor Yellow
        Write-Host "  1. Lade herunter: $jomUrl" -ForegroundColor Cyan
        Write-Host "  2. Entpacke nach: $jomPath" -ForegroundColor Cyan
        exit 1
    }
} else {
    Write-Host "  [OK] jom gefunden: $jomExe" -ForegroundColor Green
}

#############################################################
# 4. BUILD-VERZEICHNIS VORBEREITEN
#############################################################
Write-Host "`n[4/6] Bereite Build vor..." -ForegroundColor Yellow

$openrgbRoot = Split-Path -Parent $PSCommandPath
$buildDir = Join-Path $openrgbRoot "build_msvc"

if (Test-Path $buildDir) {
    Write-Host "  Loesche alten Build..." -ForegroundColor Gray
    Remove-Item -Recurse -Force $buildDir
}

New-Item -ItemType Directory -Path $buildDir | Out-Null
Write-Host "  [OK] Build-Verzeichnis: $buildDir" -ForegroundColor Green

#############################################################
# 5. UMGEBUNGSVARIABLEN SETZEN
#############################################################
Write-Host "`n[5/6] Konfiguriere Build-Umgebung..." -ForegroundColor Yellow

# Qt zum PATH hinzufuegen
$env:PATH = "$qtActualPath\bin;$jomPath;$env:PATH"
Write-Host "  [OK] Qt: $qtActualPath" -ForegroundColor Green
Write-Host "  [OK] jom: $jomPath" -ForegroundColor Green

# MSVC Architektur
$msvcArch = if ($Bits -eq "64") { "x64" } else { "x86" }
Write-Host "  [OK] Architektur: $msvcArch" -ForegroundColor Green

#############################################################
# 6. BUILD DURCHFUEHREN
#############################################################
Write-Host "`n[6/6] Starte Build-Prozess..." -ForegroundColor Yellow
Write-Host "  (Dies kann 10-20 Minuten dauern)`n" -ForegroundColor Gray

# Erstelle temporaeres Batch-Script fuer den Build
$buildScript = @"
@echo off
echo.
echo ============================================
echo   OpenRGB MSVC Build
echo ============================================
echo.

REM MSVC-Umgebung laden
echo [1/4] Lade MSVC-Umgebung...
call "$vcvarsall" $msvcArch
if errorlevel 1 (
    echo FEHLER: vcvarsall fehlgeschlagen
    exit /b 1
)

REM Qt und jom zum PATH hinzufuegen
set "PATH=$qtActualPath\bin;$jomPath;%PATH%"

REM In Build-Verzeichnis wechseln
cd /d "$buildDir"

REM qmake ausfuehren
echo.
echo [2/4] Fuehre qmake aus...
qmake "$openrgbRoot\OpenRGB.pro" CONFIG-=debug_and_release CONFIG+=release
if errorlevel 1 (
    echo FEHLER: qmake fehlgeschlagen
    exit /b 1
)

REM Kompilieren mit jom
echo.
echo [3/4] Kompiliere mit jom...
echo   (Fortschritt wird angezeigt)
echo.
jom
if errorlevel 1 (
    echo FEHLER: Kompilierung fehlgeschlagen
    exit /b 1
)

REM windeployqt ausfuehren
echo.
echo [4/4] Fuehre windeployqt aus...
windeployqt --no-patchqt --no-quick-import --no-translations --no-system-d3d-compiler --no-compiler-runtime --no-opengl-sw --no-network .\release\
if errorlevel 1 (
    echo WARNUNG: windeployqt fehlgeschlagen
)

echo.
echo ============================================
echo   BUILD ERFOLGREICH!
echo ============================================
echo.
dir release\OpenRGB.exe
echo.

exit /b 0
"@

$buildBat = Join-Path $openrgbRoot "temp_build.bat"
$buildScript | Out-File -FilePath $buildBat -Encoding ASCII

# Build ausfuehren
try {
    $process = Start-Process -FilePath "cmd.exe" -ArgumentList "/c `"$buildBat`"" -Wait -PassThru -NoNewWindow
    
    if ($process.ExitCode -eq 0) {
        Write-Host "`n============================================" -ForegroundColor Green
        Write-Host "  [OK] BUILD ERFOLGREICH!" -ForegroundColor Green
        Write-Host "============================================" -ForegroundColor Green
        
        $exePath = Join-Path $buildDir "release\OpenRGB.exe"
        if (Test-Path $exePath) {
            $exeInfo = Get-Item $exePath
            Write-Host "`n  Executable:" -ForegroundColor Yellow
            Write-Host "    Pfad:   $exePath" -ForegroundColor White
            Write-Host "    Groesse:  $([math]::Round($exeInfo.Length/1MB, 2)) MB" -ForegroundColor White
            Write-Host "    Datum:  $($exeInfo.LastWriteTime)" -ForegroundColor White
            
            Write-Host "`n  Teste die HS80-Integration:" -ForegroundColor Cyan
            Write-Host "    1. Starte HeadsetControl Server:" -ForegroundColor White
            Write-Host "       cd HeadsetControl\build" -ForegroundColor Gray
            Write-Host "       .\headsetcontrol.exe --server -d 0x1b1c:0x0a6b" -ForegroundColor Gray
            Write-Host "`n    2. Starte OpenRGB:" -ForegroundColor White
            Write-Host "       $exePath" -ForegroundColor Gray
            Write-Host "`n    3. Suche nach 'Corsair HS80' in der Geraedeliste" -ForegroundColor White
        }
    } else {
        Write-Host "`n============================================" -ForegroundColor Red
        Write-Host "  [FEHLER] BUILD FEHLGESCHLAGEN!" -ForegroundColor Red
        Write-Host "============================================" -ForegroundColor Red
        Write-Host "`n  Exit Code: $($process.ExitCode)" -ForegroundColor Yellow
        Write-Host "`n  Pruefe das Build-Log fuer Details" -ForegroundColor Gray
    }
} finally {
    # Temporaeres Script loeschen
    if (Test-Path $buildBat) {
        Remove-Item $buildBat -Force
    }
}

Write-Host ""
