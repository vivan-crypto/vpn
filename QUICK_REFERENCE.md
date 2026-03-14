# Quick Reference Guide

## Project Summary

**VPN Bypass Manager** — Modern Windows VPN client with integrated DPI bypass.
- **Language**: C++17/20
- **Framework**: Qt6 Widgets
- **OS**: Windows 10/11 (Linux support ready)
- **Status**: Phase 2/3 Complete, Ready for UI Integration

---

## Directory Structure

```
vpn/
├── src/
│   ├── main.cpp                 ← Application entry point
│   ├── MainWindow.h/cpp         ← UI skeleton (ready to wire)
│   ├── Logger.h/cpp             ← Centralized logging ✅
│   ├── SingBoxCore.h/cpp        ← VPN process manager ✅
│   ├── DpiBypassManager.h/cpp   ← DPI bypass manager ✅
│   ├── KernelManager.h/cpp      ← Orchestrator (VPN + DPI) ✅
│   ├── resources.qrc            ← Icons & resources
│   └── icons/                   ← App icons (16x16 PNG)
├── CMakeLists.txt               ← Build configuration
├── build/                       ← CMake output directory
├── README.md                    ← Full documentation
├── CHANGELOG.md                 ← Version history
├── ROADMAP.md                   ← Development phases
├── IMPLEMENTATION_STATUS.md     ← What's done & what's next
└── USAGE_EXAMPLES.md            ← Code examples & patterns
```

---

## Core Classes (Implemented)

### Logger
**Purpose**: Centralized logging with color support
**File**: Logger.h/cpp
**Features**:
- 5 log levels (Debug, Info, Warn, Error, DPI)
- Color-coded output in QTextEdit
- Timestamp on every message
- Auto-scroll & max lines retention

### SingBoxCore
**Purpose**: Manage sing-box proxy process
**File**: SingBoxCore.h/cpp
**Features**:
- QProcess wrapper for sing-box.exe
- Start/stop/kill methods
- Status tracking (Stopped/Running/Starting/Stopping/Error)
- Logging relay with signal emissions
- Binary existence checking

### DpiBypassManager
**Purpose**: Manage GoodbyeDPI anti-censorship
**File**: DpiBypassManager.h/cpp
**Features**:
- 4 presets (Russia RKN, General, Maximum, Custom)
- Process lifecycle management
- Logging with [DPI] prefix
- Status tracking
- Custom arguments support

### KernelManager
**Purpose**: Orchestrate VPN + DPI startup/shutdown
**File**: KernelManager.h/cpp
**Features**:
- Startup: DPI → wait 2s → VPN
- Shutdown: VPN → wait 1s → DPI
- Status: AllStopped/DpiOnly/VpnRunning/BothRunning/Error
- Admin privilege detection (Windows)
- Mode-specific handling (TUN/SystemProxy/SOCKS5/Direct)

---

## Compilation

### Windows (Recommended)
```cmd
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH="C:\Qt\6.8.0\msvc2022_64" -G "Visual Studio 17"
cmake --build . --config Release
.\Release\VPNBypass.exe
```

### Linux
```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
./VPNBypass
```

---

## Key Signals (Qt)

### SingBoxCore
```cpp
statusChanged(Status) → Emitted when status changes
logOutput(QString)     → Emitted on stdout line
logError(QString)      → Emitted on stderr line
crashed(int, ExitStatus) → Emitted on process exit
```

### DpiBypassManager
```cpp
statusChanged(Status) → Emitted when status changes
logOutput(QString)     → Emitted on stdout line
logError(QString)      → Emitted on stderr line
crashed(int, ExitStatus) → Emitted on process exit
```

### KernelManager
```cpp
statusChanged(CoreStatus) → Emitted when overall status changes
fullStartComplete()        → Emitted when both running
fullStopComplete()         → Emitted when both stopped
errorOccurred(QString)     → Emitted on error
```

---

## DPI Presets

| Name | Preset | Arguments |
|------|--------|-----------|
| Russia RKN | `RussiaRKN` | `-1 -e 1 --fake-sni --dns-addr 8.8.8.8 --blacklist russia-blacklist.txt` |
| General | `General` | `-p -q -r -s -e 2 --dns-addr 1.1.1.1` |
| Maximum | `Maximum` | `--max-payload 1200 --wrong-seq -f 2` |
| Custom | `Custom` | User-provided |

---

## Running Modes

| Mode | Value | Description |
|------|-------|-------------|
| TUN | 0 | System tunnel (requires admin) |
| System Proxy | 1 | Global Windows proxy |
| SOCKS5 | 2 | App-level proxy |
| Direct | 3 | Bypass proxy |

---

## Common Code Patterns

### Initialize Managers
```cpp
auto vpnCore = new SingBoxCore(configPath, this);
auto dpiMgr = new DpiBypassManager(configPath, this);
auto kernel = new KernelManager(configPath, this);
Logger::init(logsTextEdit);
```

### Start VPN with DPI
```cpp
QString config = R"({...})";
kernel->start(config, KernelManager::TUN, true, 0);
```

### Stop All Services
```cpp
kernel->stop();
```

### Check Status
```cpp
if (kernel->getStatus() == KernelManager::BothRunning) {
    Logger::info("Both VPN and DPI running!");
}
```

---

## Next Steps (Phase 3)

- [ ] Create Profile data model
- [ ] Implement ProfileManager (save/load to JSON)
- [ ] Add profile import dialogs
- [ ] Implement Settings dialog
- [ ] Connect MainWindow buttons to KernelManager
- [ ] Add DPI preset selector
- [ ] Implement auto-save configuration

---

## File Size Estimates

| Component | Header | Implementation | Total |
|-----------|--------|-----------------|-------|
| MainWindow | 60 | 700 | 760 |
| Logger | 50 | 160 | 210 |
| SingBoxCore | 100 | 180 | 280 |
| DpiBypassManager | 110 | 200 | 310 |
| KernelManager | 120 | 270 | 390 |
| **Total** | **440** | **1510** | **1950** |

**Executable Size**: ~2-3 MB (Release, static Qt6)

---

## Configuration Files

### Location
- **Windows**: `%APPDATA%\VPNBypass\` or `.` (portable)
- **Linux**: `~/.config/VPNBypass/`

### Files
- `config.json` — Main settings
- `profiles.json` — Saved profiles
- `bin/sing-box.exe` — VPN binary
- `bin/goodbyedpi.exe` — DPI bypass binary

---

## Troubleshooting

### "sing-box binary not found"
- Download from https://github.com/SagerNet/sing-box/releases
- Place in `%APPDATA%\VPNBypass\bin\`

### "GoodbyeDPI binary not found"
- Download from https://github.com/ValdikSS/GoodbyeDPI/releases
- Place in `%APPDATA%\VPNBypass\bin\`

### TUN mode won't start
- Requires admin privileges (Windows)
- KernelManager will request elevation automatically

### Process won't stop
- Use `kill()` instead of `stop()` for emergency termination
- Or use `KernelManager::emergencyKill()`

---

## Performance Notes

- Log viewer auto-truncates at 10,000 lines
- Low memory footprint (~50 MB at runtime)
- Processes run with normal priority
- No heavy background operations

---

## Windows Compatibility

- ✅ Windows 10 (any build after 1909)
- ✅ Windows 11 (all versions)
- ❌ Windows 7/8 (no TUN mode available)

---

## Development Tips

1. **Logging**: Always use Logger class, never cout/qDebug
2. **Signals**: Connect all status changes to UI immediately
3. **Errors**: Check return values from start() methods
4. **Testing**: Use test profiles with mock configs
5. **Performance**: Don't block with waitForFinished in UI thread

---

## Resources

- [Qt6 Documentation](https://doc.qt.io/qt-6/)
- [sing-box GitHub](https://github.com/SagerNet/sing-box)
- [GoodbyeDPI GitHub](https://github.com/ValdikSS/GoodbyeDPI)

---

**Last Updated**: March 2026
**Status**: Phase 2 Complete, Ready for Phase 3
