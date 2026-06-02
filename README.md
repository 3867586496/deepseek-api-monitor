<p align="center">
  <img src="https://img.shields.io/badge/Qt-6.8.3-brightgreen?logo=qt" alt="Qt 6.8.3">
  <img src="https://img.shields.io/badge/C%2B%2B-17-blue?logo=c%2B%2B" alt="C++17">
  <img src="https://img.shields.io/badge/platform-Windows-inactive?logo=windows" alt="Windows">
  <img src="https://img.shields.io/badge/license-MIT-green" alt="MIT">
</p>

# DeepSeek API Monitor

A sleek desktop dashboard that monitors your DeepSeek API balance in real-time. Built with Qt 6 and C++17 — stays in your system tray, polls the API, and charts your spending over time.

![screenshot](screenshot.png)

## Features

**Real-time balance tracking** — Total, granted, and topped-up balances at a glance, with live status indicator and session usage delta since app launch.

**Auto-refresh with configurable interval** — Toggle monitoring on/off, pick any interval from 3 to 300 seconds. Locks the API key input while monitoring to prevent accidental changes.

**Interactive balance chart** — Custom-painted line chart with gradient fill, smooth antialiasing, and time range filter (1h / 6h / 24h / all). Hover to see exact values, cross-day labels when needed.

**History table with persistence** — All balance records saved to JSON (`%APPDATA%/DeepSeekMonitor/balance_history.json`), restored on startup. Clear history when you want a fresh start.

**System tray integration** — Minimize to tray, double-click to restore, context menu for quick refresh and quit. Runs quietly in the background.

**Auto-start with Windows** — One checkbox to register in `HKCU\...\Run`. Clean unregistration when unchecked.

**Session usage delta** — Shows exactly how much you've spent since opening the app, right on the status card. Turns into cumulative history delta on reload.

## Screenshot

> Run the app and take a screenshot — drop it as `screenshot.png` in the repo root.

## Build

### Prerequisites

- Qt 6.8.3 (MinGW 64-bit)
- CMake 3.16+
- Ninja (or any CMake generator)

### Steps

```bash
git clone https://github.com/3867586496/deepseek-api-monitor.git
cd deepseek-api-monitor

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="D:/Qt/6.8.3/mingw_64"
cmake --build build --config Release
```

The executable will be at `build/DeepSeekMonitor.exe`.

### Deployment (Windows)

```bash
windeployqt --release --no-translations build/DeepSeekMonitor.exe
```

This copies all required Qt DLLs into the build directory. The folder is then self-contained and can be distributed.

## Architecture

```
main.cpp              → App entry, global QSS stylesheet
mainwindow.h/.cpp     → Main window, card layout, tray icon, settings, data persistence
apiclient.h/.cpp      → HTTP client (QNetworkAccessManager), timer-based auto-refresh
balancechart.h/.cpp   → Custom QWidget — antialiased line chart with gradient fill
```

Design decisions:
- **Self-painted chart** — no QChart dependency. Keeps the build light and avoids the Qt Charts module entirely.
- **QSettings for config** — API key and preferences go to Windows registry, no config file clutter.
- **JSON persistence** — balance history stored as flat JSON array, capped at 500 records.
- **Signal-driven updates** — `ApiClient::balanceUpdated` drives chart, table, and card updates in one pass.

## License

MIT — do whatever you want with it.
