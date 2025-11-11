# OpenRGB mit Corsair HS80 RGB Headset Support

Dieses Build enthält vollständige Integration des Corsair HS80 RGB Wireless Headsets in OpenRGB.

## Features

- ✅ **3-Zonen RGB Steuerung**
  - Logo (Corsair Logo auf der Seite)
  - Power Button (An/Aus-Taste)
  - Mikrofon (Mikrofonspitze)
  
- ✅ **Battery Status Anzeige**
  - Aktueller Ladestand wird in OpenRGB angezeigt
  - Automatische Updates alle 30 Sekunden

- ✅ **ZeroMQ Integration**
  - Kommunikation mit HeadsetControl Server
  - Keep-Alive Mechanismus (alle 15 Sekunden)
  - Automatische Wiederverbindung bei Verbindungsabbruch

## Voraussetzungen

### Software

1. **Qt 5.15.0 MSVC2019 64-bit**
   - Download: https://www.qt.io/download-qt-installer
   - Installationspfad: `C:\Qt\5.15.0\msvc2019_64`
   - ⚠️ **Wichtig**: Qt5 ist erforderlich! Qt6 hat Windows Command-Line-Length Probleme

2. **Visual Studio 2022 Build Tools**
   - Download: https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022
   - Komponenten: "Desktop development with C++"
   - MSVC 2022 ist abwärtskompatibel mit Qt5 msvc2019_64 Binaries

3. **jom (Parallel Make Tool)**
   - Download: https://wiki.qt.io/Jom
   - Installationspfad: `C:\Qt\jom\jom.exe`

4. **vcpkg mit ZeroMQ**
   ```powershell
   # Installiere vcpkg
   git clone https://github.com/Microsoft/vcpkg.git
   cd vcpkg
   .\bootstrap-vcpkg.bat
   
   # Installiere ZeroMQ
   .\vcpkg install zeromq:x64-windows
   ```

5. **HeadsetControl mit ZeroMQ Server**
   - Siehe `../HeadsetControl/` für Build-Anleitung
   - Muss mit `--server` Option gestartet werden

### Drive Mappings

Um Windows Command-Line-Length Limits zu umgehen, werden Subst-Mappings verwendet:

```batch
# O: -> Workspace Root (reduziert Pfad von ~80 auf ~10 Zeichen)
subst O: C:\Users\<username>\Documents\Programming\HS80_OpenRGB_HEADSET_CONTROL

# V: -> vcpkg\installed\x64-windows (reduziert vcpkg Pfad drastisch)
subst V: O:\vcpkg\installed\x64-windows
```

Diese Mappings müssen **vor** dem Build gesetzt werden!

## Build-Anleitung

### Option 1: PowerShell Script (Empfohlen)

```powershell
# Normaler Build
.\Build-OpenRGB-HS80.ps1

# Clean Build
.\Build-OpenRGB-HS80.ps1 -Action Clean

# Vollständiger Rebuild
.\Build-OpenRGB-HS80.ps1 -Action Rebuild

# Mit 8 parallelen Jobs
.\Build-OpenRGB-HS80.ps1 -Jobs 8

# Hilfe anzeigen
.\Build-OpenRGB-HS80.ps1 -Action Help
```

### Option 2: Batch Script

```batch
# Normaler Build
build_openrgb_hs80.bat

# Clean Build
build_openrgb_hs80.bat clean

# Vollständiger Rebuild
build_openrgb_hs80.bat rebuild

# Hilfe anzeigen
build_openrgb_hs80.bat help
```

### Option 3: Manueller Build

```batch
# 1. Drive Mappings setzen
subst O: %CD%\..
subst V: O:\vcpkg\installed\x64-windows

# 2. Ins openrgb Verzeichnis wechseln
cd openrgb

# 3. Makefile generieren
C:\Qt\5.15.0\msvc2019_64\bin\qmake.exe OpenRGB.pro

# 4. MSVC Environment initialisieren und builden
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x64
C:\Qt\jom\jom.exe /J 4
```

### Build-Ausgabe

Nach erfolgreichem Build:
- **Executable**: `openrgb\release\OpenRGB.exe` (~7.5 MB)
- **Dependencies**: DLLs werden automatisch ins `release\` Verzeichnis kopiert

## Verwendung

### 1. HeadsetControl Server starten

```batch
cd HeadsetControl\build
headsetcontrol.exe --server -d 0x1b1c:0x0a6b
```

Der Server muss **vor** OpenRGB gestartet werden und laufen bleiben!

### 2. OpenRGB starten

```batch
cd openrgb\release
OpenRGB.exe
```

### 3. Corsair HS80 in OpenRGB finden

- Das Headset erscheint als **"Corsair HS80 RGB Wireless"** in der Geräteliste
- Es werden 3 Zonen angezeigt: Logo, Power Button, Microphone
- Der Batteriestand wird im Device-Info-Bereich angezeigt

### 4. RGB Effekte anwenden

- Wähle das Corsair HS80 aus der Geräteliste
- Wähle eine der 3 Zonen
- Stelle Farbe und Modus ein
- Klicke "Apply" oder "Save Profile"

## Technische Details

### Dateistruktur

```
openrgb/
├── Build-OpenRGB-HS80.ps1               # PowerShell Build Script
├── build_openrgb_hs80.bat               # Batch Build Script
├── HeadsetControlClient.cpp             # ZeroMQ Client Implementation
├── HeadsetControlClient.h               # Client Header
├── zmq_compat.h                         # cppzmq Compatibility Layer
├── OpenRGB.pro                          # Qt Projekt-Datei (modifiziert)
└── Controllers/
    └── CorsairPeripheralController/
        ├── CorsairHS80Controller.cpp    # HS80 Controller Implementation
        ├── CorsairHS80Controller.h      # Controller Header
        ├── CorsairHS80ControllerDetect.cpp
        └── RGBController_CorsairHS80.cpp/h
```

### Wichtige Code-Änderungen

#### OpenRGB.pro

```qmake
# ZeroMQ Include Paths (V: Drive für kurzen Pfad)
win32:INCLUDEPATH += \
    V:/include

# ZeroMQ Library
LIBS += \
    -L"V:/lib" -llibzmq-mt-4_3_5

# HeadsetControlClient
SOURCES += HeadsetControlClient.cpp
HEADERS += HeadsetControlClient.h
```

#### zmq_compat.h

```cpp
// Relativer Pfad zu cppzmq um INCLUDEPATH kurz zu halten
#include "dependencies/cppzmq/zmq.hpp"
```

### Windows Command-Line-Length Problem

**Problem**: Windows CMD hat ein 8,191 Zeichen Limit für Befehlszeilen. OpenRGB mit Qt6 überschreitet dieses Limit durch lange Include-Pfade.

**Lösung**:
1. **Qt5 statt Qt6**: Qt 5.15.0 hat kürzere mkspec-Pfade als Qt6
2. **Subst Drive Mappings**: `O:` und `V:` reduzieren Pfadlängen drastisch
3. **Relativer cppzmq Pfad**: `dependencies/cppzmq/zmq.hpp` statt INCLUDEPATH

### ZeroMQ Kommunikation

**Protokoll**: Request-Reply Pattern (REQ-REP)

**Kommandos**:
```
SET_LED <r> <g> <b>        # Setze RGB für aktuelle Zone
GET_INFO                    # Hole Device-Info (inkl. Battery)
PING                        # Keep-Alive
```

**Server Address**: `tcp://localhost:5555`

**Keep-Alive**: Alle 15 Sekunden automatisch

## Fehlerbehebung

### Build-Fehler: "Die Befehlszeile ist zu lang"

**Ursache**: Include-Pfade sind zu lang für Windows CMD

**Lösung**:
1. Prüfe dass V: Drive gemappt ist: `subst V: O:\vcpkg\installed\x64-windows`
2. Verwende Qt5, nicht Qt6
3. Stelle sicher dass `zmq_compat.h` den relativen Pfad nutzt

### Linker-Fehler: "unresolved external symbol HeadsetControlClient"

**Ursache**: `HeadsetControlClient.cpp` nicht in SOURCES

**Lösung**: Prüfe `OpenRGB.pro` enthält:
```qmake
SOURCES += HeadsetControlClient.cpp
```

### Headset wird nicht erkannt

**Ursache**: HeadsetControl Server läuft nicht oder falsche Device-ID

**Lösung**:
1. Starte HeadsetControl Server: `headsetcontrol.exe --server -d 0x1b1c:0x0a6b`
2. Prüfe dass Headset eingeschaltet und verbunden ist
3. Prüfe ZeroMQ Port: `netstat -an | findstr 5555`

### Farben ändern sich nicht

**Ursache**: Headset muss im Software-Modus sein

**Lösung**: 
- HeadsetControl Server sendet automatisch Software-Modus Kommando
- Keep-Alive hält Software-Modus aktiv
- Prüfe HeadsetControl Server Logs

## Performance

- **Build-Zeit**: 5-10 Minuten (vollständig), 30 Sekunden (inkrementell)
- **Binary-Größe**: ~7.5 MB
- **RAM-Nutzung**: ~50-100 MB
- **CPU-Nutzung**: Minimal (nur bei Farbänderungen)
- **ZeroMQ Overhead**: <1ms pro Kommando

## Bekannte Einschränkungen

1. **Windows Only**: ZeroMQ Socket-Code ist Windows-spezifisch
2. **USB Required**: HS80 muss USB-verbunden sein (kein Bluetooth)
3. **Firmware**: Getestet mit HS80 Firmware v0.17
4. **Zones**: Nur einfarbig pro Zone (kein Gradient)
5. **Modes**: Nur "Direct" Modus (kein Rainbow/Wave)

## Credits

- **OpenRGB**: https://openrgb.org
- **HeadsetControl**: https://github.com/Sapd/HeadsetControl
- **ZeroMQ**: https://zeromq.org
- **cppzmq**: https://github.com/zeromq/cppzmq

## Changelog

### 2025-01-11 - Initial Release

- Corsair HS80 Controller Implementation
- ZeroMQ Client Integration
- HeadsetControl Server Communication
- 3-Zone RGB Support
- Battery Status Display
- Keep-Alive Mechanismus
- Qt5 + MSVC 2022 Build System
- Build Scripts (PowerShell + Batch)

## Lizenz

Siehe `LICENSE` Datei im OpenRGB Repository.
