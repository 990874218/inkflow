# InkFlow v1.0 Release Checklist

## 1) Build and Package

- [ ] `cmake --build build --config Release` succeeds
- [ ] `scripts/package_release.ps1` produces `dist/InkFlow-<version>-<timestamp>/`
- [ ] packaged `app/InkFlow.exe` launches on a clean machine
- [ ] packaged output contains `translations/`, `updates/update.json`, runtime Qt DLLs

## 2) Install and Uninstall

- [ ] installer installs to default path without errors
- [ ] silent install mode works
- [ ] app launches from Start Menu shortcut
- [ ] uninstall succeeds and does not remove `%AppData%/InkFlow` by default

## 3) Update Flow

- [ ] `updates/update.json` has correct `version`, `url`, `sha256`
- [ ] app detects newer version at startup
- [ ] update package downloads successfully
- [ ] SHA-256 validation fails on tampered package
- [ ] success path shows restart/install prompt

## 4) Crash and Logging

- [ ] unhandled exception creates `.dmp` in `%AppData%/InkFlow/logs/crash/`
- [ ] `%AppData%/InkFlow/logs/crash/latest-crash.json` is generated
- [ ] crash manifest contains app version and dump path

## 5) Upgrade and Rollback

- [ ] upgrade from v0.9 to v1.0 preserves tasks
- [ ] app opens database after upgrade
- [ ] rollback procedure documented and tested once

## 6) Release Artifacts

- [ ] release notes prepared
- [ ] checksums published
- [ ] installer and zip uploaded
- [ ] final QA sign-off recorded
