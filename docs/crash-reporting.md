# Crash Reporting Design (v1.0)

## Scope

- Capture unhandled crashes on Windows
- Persist minidump and metadata locally
- Keep upload optional and privacy-friendly

## Local Artifacts

- Dump file: `%AppData%/InkFlow/logs/crash/inkflow-<timestamp>.dmp`
- Manifest: `%AppData%/InkFlow/logs/crash/latest-crash.json`

## Upload Flow (v1.0 manual / v1.1 automatic)

1. App crashes and writes local dump + manifest
2. On next launch, app detects previous crash artifact
3. User can choose:
   - Export crash bundle manually (v1.0)
   - Auto-upload anonymized bundle (planned v1.1)
4. Bundle includes:
   - app version
   - timestamp
   - crash dump
   - latest application logs

## Privacy Rules

- Default behavior: local-only, no auto-upload in v1.0
- Explicit user opt-in required for future auto-upload
- Do not include task content in crash metadata by default
