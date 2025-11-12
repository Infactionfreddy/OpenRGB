# Git Configuration für HS80 OpenRGB Integration

## Status

✅ **Backups-Ordner wird von Git ignoriert**

## Änderungen an .gitignore

### 1. openrgb/.gitignore
```gitignore
# Backups (source code backups - not for git)
backups/
../backups/
```

### 2. HS80_OpenRGB_HEADSET_CONTROL/.gitignore (neu erstellt)
```gitignore
# Backup directory (created by backup-sources.bat)
backups/
```

## Struktur

```
HS80_OpenRGB_HEADSET_CONTROL/          # Kein Git-Repo (oder separates Repo)
├── .gitignore                         # Ignoriert backups/
├── backups/                           # ✅ VON GIT IGNORIERT
│   ├── backup_20251112_143052/
│   └── backup_20251112_150000/
└── openrgb/                           # Git-Repository
    ├── .git/
    ├── .gitignore                     # Ignoriert ../backups/
    └── scripts/
        ├── backup-sources.bat         # Im Git enthalten
        ├── restore-backup.bat         # Im Git enthalten
        └── BACKUP_README.md           # Im Git enthalten
```

## Was wird getrackt?

### ✅ Im Git Repository (openrgb/):
- Backup-Scripts (.bat Dateien)
- Backup-Dokumentation (BACKUP_README.md)
- Source Code Änderungen
- Build-Scripts

### ❌ NICHT im Git Repository:
- `backups/` Ordner und Inhalt
- Build-Artefakte (release/, debug/)
- Kompilierte Dateien (.exe, .dll, .obj)
- Temporäre Dateien

## Verwendung

### Normales Git-Workflow:
```bash
cd openrgb
git status                    # Zeigt keine backups/
git add .gitignore
git add scripts/*.bat
git add scripts/BACKUP_README.md
git commit -m "Add backup system"
```

### Backup-System parallel zu Git:
```bash
# Backup erstellen (nicht in Git)
cd scripts
backup-sources.bat "Before major changes"

# Git commit (parallel)
cd ..
git add -A
git commit -m "Implemented timeout fixes"

# Später: Backup wiederherstellen falls nötig
cd scripts
restore-backup.bat backup_20251112_143052
```

## Best Practice

1. **Git für permanente Änderungen**
   - Feature-Branches
   - Commits mit Messages
   - Remote Repository

2. **Backups für schnelle Snapshots**
   - Vor Experimenten
   - Lokale Wiederherstellungspunkte
   - Ohne Git-Overhead

3. **Kombination nutzen**
   - Git Commit nach erfolgreicher Änderung
   - Backup vor risikoreichen Experimenten
   - Safety-Backup bei Restore

## Hinweis

Die Backup-Scripts selbst werden von Git getrackt, damit andere Entwickler sie nutzen können. Nur der `backups/` Ordner mit den eigentlichen Backups wird ignoriert.
