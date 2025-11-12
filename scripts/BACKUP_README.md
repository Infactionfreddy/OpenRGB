# Source Code Backup System

Dieses System ermöglicht einfache Backups und Wiederherstellung des Source Codes.

## 📦 Backup erstellen

### Schnelles Backup (ohne Beschreibung)
```batch
cd scripts
backup-sources.bat
```

### Backup mit Beschreibung
```batch
cd scripts
backup-sources.bat "Before timeout fixes"
backup-sources.bat "ZeroMQ integration completed"
backup-sources.bat "Working state 2025-11-12"
```

## 📋 Backups anzeigen

Liste alle verfügbaren Backups:
```batch
cd scripts
restore-backup.bat
```

Oder manuell:
```batch
dir ..\backups
```

## 🔄 Backup wiederherstellen

### 1. Verfügbare Backups anzeigen
```batch
cd scripts
restore-backup.bat
```

### 2. Backup auswählen und wiederherstellen
```batch
restore-backup.bat backup_20251112_143052
```

**Hinweis:** Das System erstellt automatisch ein Safety-Backup des aktuellen Zustands vor der Wiederherstellung!

## 📁 Backup-Struktur

```
HS80_OpenRGB_HEADSET_CONTROL/
├── openrgb/
│   ├── Controllers/
│   ├── HeadsetControlClient.cpp/h
│   ├── OpenRGB.pro
│   └── scripts/
│       ├── backup-sources.bat      ← Backup erstellen
│       ├── restore-backup.bat      ← Backup wiederherstellen
│       └── build-windows-vs2022-nmake.bat
└── backups/                         ← Backup-Verzeichnis
    ├── backup_20251112_143052/
    ├── backup_20251112_150000_Before_timeout_fixes/
    └── backup_20251112_160000_before_restore/  ← Safety backup
```

## 📝 Was wird gesichert?

- ✅ **Controllers** - Alle Controller-Implementierungen
- ✅ **HeadsetControl Integration** - Client-Code für ZeroMQ
- ✅ **OpenRGB.pro** - Projekt-Konfiguration
- ✅ **Build Scripts** - Alle Scripts im scripts/ Ordner
- ✅ **Dependencies Config** - cppzmq und andere Konfigurationen
- ✅ **Dokumentation** - README und .md Dateien

## ⚠️ Was wird NICHT gesichert?

- ❌ Build-Artefakte (release/, debug/, Makefile, .obj)
- ❌ Qt Dependencies (dependencies/ außer cppzmq)
- ❌ vcpkg Installation
- ❌ Git Repository (.git/)

## 🎯 Workflow-Beispiele

### Vor größeren Änderungen
```batch
cd scripts
backup-sources.bat "Before refactoring CorsairHS80Controller"
# ... mache Änderungen ...
# Falls etwas schiefgeht:
restore-backup.bat backup_20251112_143052
```

### Regelmäßige Snapshots
```batch
# Am Ende des Tages
backup-sources.bat "Working state 2025-11-12"

# Nach erfolgreicher Funktion
backup-sources.bat "ZeroMQ timeout fix working"

# Vor Experimenten
backup-sources.bat "Stable before API changes"
```

### Nach Wiederherstellung
```batch
cd scripts
restore-backup.bat backup_20251112_143052
cd ..
scripts\build-windows-vs2022-nmake.bat 5.15.0 64
```

## 🔍 Backup-Info anzeigen

Jedes Backup enthält eine `BACKUP_INFO.txt`:
```batch
type ..\backups\backup_20251112_143052\BACKUP_INFO.txt
```

## 💡 Tipps

1. **Beschreibende Namen verwenden**
   - ✅ `"Before timeout fixes"`
   - ✅ `"Working ZeroMQ integration"`
   - ❌ `"test"` oder `"backup1"`

2. **Regelmäßig aufräumen**
   - Alte Backups manuell löschen aus `backups/`
   - Behalte nur wichtige Milestone-Backups

3. **Vor großen Änderungen**
   - Immer erst Backup erstellen
   - Beschreibung mit Datum und Zweck

4. **Git Alternative**
   - Für Versionskontrolle besser Git verwenden
   - Backups sind für schnelle Snapshots gedacht

## 🚀 Integration mit Build-Script

Das Build-Script kann optional vor dem Build ein Backup erstellen:
```batch
# Manuell vor dem Build
backup-sources.bat "Before rebuild"
build-windows-vs2022-nmake.bat 5.15.0 64
```

## 📞 Troubleshooting

**Problem:** "Backup directory already exists"
- Lösung: Warte 1 Minute (Zeitstempel-Konflikt) oder lösche altes Backup

**Problem:** "No backups found"
- Lösung: Erstelle zuerst ein Backup mit `backup-sources.bat`

**Problem:** Nach Restore funktioniert Build nicht
- Lösung: Lösche Makefile und rebuilde: `del Makefile && nmake`
