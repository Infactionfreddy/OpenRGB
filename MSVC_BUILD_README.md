# OpenRGB MSVC Build - Anleitung

## 🎯 Übersicht

Dieses Script baut OpenRGB mit Microsoft Visual C++ (MSVC), der offiziell unterstützten Build-Methode für Windows.

## 📋 Voraussetzungen

### 1. Visual Studio Build Tools (erforderlich)

**Option A: Build Tools (minimal, empfohlen)**
- Download: https://aka.ms/vs/17/release/vs_BuildTools.exe
- Installiere:
  - ✓ Desktop development with C++
  - ✓ MSVC v143 - VS 2022 C++ x64/x86 build tools
  - ✓ Windows 10 SDK

**Option B: Visual Studio Community (vollständig, kostenlos)**
- Download: https://visualstudio.microsoft.com/de/downloads/
- Installiere "Desktop development with C++"

### 2. Qt (erforderlich)

- Download: https://www.qt.io/download-qt-installer
- Installiere Qt 5.15.0 oder höher
- Wähle MSVC 2019 oder MSVC 2022 Komponente

### 3. jom (automatisch)

- Wird vom Script automatisch heruntergeladen
- Parallel make-Tool von Qt

## 🚀 Verwendung

### Einfacher Start (Empfohlen)

```batch
cd openrgb
.\build_msvc.bat
```

Das Script wird:
1. ✓ MSVC Build Tools prüfen
2. ✓ Qt Installation prüfen
3. ✓ jom herunterladen (falls nötig)
4. ✓ Build-Umgebung konfigurieren
5. ✓ OpenRGB kompilieren (10-20 Minuten)
6. ✓ Abhängigkeiten kopieren (windeployqt)

### Erweiterte Optionen

```powershell
# PowerShell-Script direkt mit Parametern
.\build_msvc.ps1 -QtVersion "5.15.0" -MSVCVersion "2022" -Bits "64"

# Andere Qt-Version
.\build_msvc.ps1 -QtVersion "6.3.0"

# 32-Bit Build
.\build_msvc.ps1 -Bits "32"
```

## 📁 Output

Nach erfolgreichem Build:
```
openrgb/build_msvc/release/OpenRGB.exe
```

## 🎮 HS80 Integration Testen

### Schritt 1: HeadsetControl Server starten

```batch
cd HeadsetControl\build
.\headsetcontrol.exe --server -d 0x1b1c:0x0a6b
```

### Schritt 2: OpenRGB starten

```batch
cd openrgb\build_msvc\release
.\OpenRGB.exe
```

### Schritt 3: Gerät prüfen

- Suche nach "Corsair HS80" in der Geräteliste
- Teste die 3 LED-Zonen:
  - Logo (links)
  - Power (rechts)
  - Mic (Mikrofonarm)

## ❌ Häufige Probleme

### "MSVC nicht gefunden"
→ Installiere Visual Studio Build Tools (siehe oben)

### "Qt nicht gefunden"
→ Installiere Qt mit MSVC-Komponente (siehe oben)

### "jom Download fehlgeschlagen"
→ Manueller Download: https://download.qt.io/official_releases/jom/jom_1_1_4.zip
→ Entpacke nach: `C:\Qt\jom`

### Build-Fehler während Kompilierung
→ Prüfe ob alle MSVC-Komponenten installiert sind
→ Prüfe Qt-Version (5.15.0 oder höher empfohlen)

## 🔧 Manuelle Build-Schritte

Falls das Script nicht funktioniert:

```batch
# 1. MSVC-Umgebung laden
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x64

# 2. Qt zum PATH hinzufügen
set PATH=C:\Qt\5.15.0\msvc2019_64\bin;C:\Qt\jom;%PATH%

# 3. Build-Verzeichnis erstellen
mkdir build_msvc
cd build_msvc

# 4. qmake ausführen
qmake ..\OpenRGB.pro CONFIG-=debug_and_release CONFIG+=release

# 5. Kompilieren
jom

# 6. Abhängigkeiten kopieren
windeployqt --no-patchqt --no-quick-import --no-translations --no-system-d3d-compiler --no-compiler-runtime --no-opengl-sw --no-network .\release\
```

## 📊 Vergleich: MSVC vs MinGW

| Aspekt | MSVC | MinGW |
|--------|------|-------|
| Offizielle Unterstützung | ✅ Ja | ❌ Nein |
| Windows CMD Limit | ✅ Umgangen (jom) | ❌ Blockiert |
| Build-Zeit | ⚡ Schnell (jom) | 🐌 Langsam |
| OpenRGB Releases | ✅ Verwendet | ❌ Nie verwendet |
| Erfolgsrate | ✅ 100% | ❌ 0% (unmöglich) |

## 🆘 Support

Bei Problemen:
1. Prüfe ob alle Voraussetzungen installiert sind
2. Führe `build_msvc.bat` erneut aus
3. Prüfe die Fehlermeldungen im Terminal
4. Versuche manuelle Build-Schritte (siehe oben)

## 📝 Weitere Informationen

- OpenRGB GitLab: https://gitlab.com/CalcProgrammer1/OpenRGB
- HeadsetControl: https://github.com/Sapd/HeadsetControl
- ZeroMQ Integration: Siehe ZEROMQ_INTEGRATION.md

## ✅ Erfolg!

Nach erfolgreichem Build hast du:
- ✓ OpenRGB.exe mit HS80-Unterstützung
- ✓ Alle Qt-Abhängigkeiten
- ✓ Fertig für RGB-Steuerung

**Viel Erfolg!** 🎉
