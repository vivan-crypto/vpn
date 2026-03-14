# Source Code Documentation

## Main Entry Point

### main.cpp (~70 lines)
Application entry point with Qt initialization.

**Responsibilities**:
- Create QApplication instance
- Set up dark theme (Fusion style with custom palette)
- Initialize MainWindow
- Execute event loop

**Key Functions**:
- `setupDarkTheme(QApplication &app)` — Configures dark palette

**Dependencies**: Qt Core, Gui, Widgets

---

## User Interface

### MainWindow.h (~110 lines)
Header file declaring the main application window.

**Key Members**:
- Toolbar components (buttons, selectors, status label)
- Sidebar (profile groups tree)
- Central area (tabbed interface)
- System tray icon and menu
- State variables (isVPNRunning, isSystemProxyEnabled)

**Slots**:
- Toolbar: `onTestLatency()`, `onToggleVPN()`, `onToggleSystemProxy()`, `onModeChanged()`
- Sidebar: `onAddGroup()`, `onAddProfile()`, `onRemoveProfile()`
- Profiles: `onProfileSelectionChanged()`
- Tray: `onTrayIconActivated()`, `onTrayToggleVPN()`, `onTrayQuit()`

**Virtuals**:
- `changeEvent()` — Minimize to tray on minimize
- `closeEvent()` — Hide to tray on close

### MainWindow.cpp (~550 lines)
Implementation of main window UI and event handlers.

**Key Methods**:
- `setupUI()` — Create main layout with splitter
- `setupToolbar()` — Create toolbar with controls
- `setupSidebar()` — Create left sidebar with groups
- `setupCentralArea()` — Create tab widget with 4 tabs
- `setupTray()` — Initialize system tray icon
- `setupConnections()` — Wire all signals/slots
- `applyStyleSheet()` — Apply dark theme CSS

**Slot Implementations**:
- All slot methods log via Logger class
- State changes update title, button text, colors
- No actual process management (will be done via KernelManager in Phase 3)

**UI Layout**:
```
┌─ Toolbar (Start/Stop, Mode, Status) ─────────┐
├─ Left Sidebar │ Central Tab Widget ──────────┤
│ + Groups     │ ├─ Profiles Tab              │
│   ├─ Group1  │ ├─ Logs Tab                  │
│   └─ Group2  │ ├─ Settings Tab              │
│              │ └─ DPI Bypass Tab            │
└──────────────┴─────────────────────────────┘
```

---

## Logging System

### Logger.h (~70 lines)
Static logging utility class declaration.

**Log Levels**:
- `Debug` — Gray (#787878)
- `Info` — White (#E6E6E6)
- `Warning` — Orange (#FFA500)
- `Error` — Red (#DC3232)
- `DpiBypass` — Cyan (#64C8DC)

**Static Methods**:
- `init(QTextEdit*)` — Initialize with output widget
- `debug()`, `info()`, `warn()`, `error()`, `dpiBypass()` — Log messages
- `log(LogLevel, QString)` — Log with custom level
- `clear()` — Clear all logs
- `setMaxLines(int)` — Set max retention

### Logger.cpp (~150 lines)
Logger implementation with color formatting.

**Key Features**:
- Automatic timestamp: `[hh:mm:ss.zzz]`
- QTextCharFormat for color coding
- Auto-scroll to bottom on new message
- Auto-truncate when exceeding max lines (default 10,000)
- Thread-safe (uses QTextCursor)

**Output Example**:
```
[12:34:56.789] INFO Application started
[12:34:57.123] DEBUG UI initialized
[12:34:58.456] WARN TUN mode requires admin
[12:34:59.789] ERROR Failed to start VPN
[12:35:00.012] DPI GoodbyeDPI started
```

---

## Core Process Managers

### SingBoxCore.h (~110 lines)
sing-box proxy engine manager declaration.

**Status Enum**:
- `Stopped` — Process not running
- `Running` — Process running normally
- `Starting` — Connection established, starting up
- `Stopping` — Graceful shutdown in progress
- `Error` — Process crashed or failed to start

**Public Methods**:
- `start(QString configJson)` → bool — Start sing-box process
- `stop()` → void — Graceful shutdown (terminate + wait 3s)
- `kill()` → void — Immediate termination
- `isRunning()` → bool — Status check
- `getStatus()` → Status — Current status
- `getPID()` → qint64 — Process ID
- `getLastError()` → QString — Last error message
- `downloadBinary()`, `binaryExists()`, `getDownloadUrl()` — Static helpers

**Signals**:
- `statusChanged(Status)` — Status changes
- `logOutput(QString)` — Stdout line received
- `logError(QString)` — Stderr line received
- `crashed(int, ExitStatus)` — Process exited

### SingBoxCore.cpp (~180 lines)
sing-box process manager implementation.

**Key Features**:
- Creates config file at runtime
- Launches: `sing-box.exe run -c config.json`
- Captures stdout/stderr line-by-line
- Graceful shutdown: terminate → wait 3s → kill if needed
- Logs all output through Logger class
- Binary path: `%APPDATA%/VPNBypass/bin/sing-box.exe`

**Process Workflow**:
```
1. Check binary exists
2. Create QProcess
3. Write config to file
4. Start: sing-box.exe run -c config.json
5. Monitor stdout/stderr
6. On stop: terminate → wait 3s → kill
7. On finished: emit crashed signal
```

---

### DpiBypassManager.h (~110 lines)
GoodbyeDPI anti-censorship manager declaration.

**Preset Enum**:
- `RussiaRKN` — Russia-specific settings
- `General` — General purpose anti-DPI
- `Maximum` — Aggressive settings
- `Custom` — User-provided arguments

**Status Enum**:
- Stopped, Running, Starting, Stopping, Error

**Public Methods**:
- `start(Preset, customArgs)` → bool — Start GoodbyeDPI
- `stop()` → void — Graceful shutdown
- `kill()` → void — Immediate termination
- `isRunning()` → bool
- `getStatus()` → Status
- `getPID()` → qint64
- `getPresetArgs(Preset)` → QString — Get preset command line
- `downloadBinary()`, `binaryExists()`, `getDownloadUrl()` — Static helpers

**Signals**: Same as SingBoxCore

### DpiBypassManager.cpp (~200 lines)
GoodbyeDPI process manager implementation.

**Preset Configurations**:
```cpp
RussiaRKN:  -1 -e 1 --fake-sni --dns-addr 8.8.8.8 --blacklist russia-blacklist.txt
General:    -p -q -r -s -e 2 --dns-addr 1.1.1.1
Maximum:    --max-payload 1200 --wrong-seq -f 2
Custom:     <user provided>
```

**Key Features**:
- Similar design to SingBoxCore
- Logs with [DPI] prefix for easy filtering
- Binary path: `%APPDATA%/VPNBypass/bin/goodbyedpi.exe`
- Argument parsing and command-line building
- Same graceful shutdown mechanism

---

## Orchestrator

### KernelManager.h (~120 lines)
Master orchestrator for VPN + DPI coordination.

**RunMode Enum**:
- `TUN` — System tunnel (requires admin Windows)
- `SystemProxy` — Global Windows proxy
- `SOCKS5` — Application-level proxy
- `Direct` — No proxy

**CoreStatus Enum**:
- `AllStopped` — Both services stopped
- `DpiOnly` — Only DPI running
- `VpnRunning` — Only VPN running
- `BothRunning` — Both services running
- `Error` — Error state

**Public Methods**:
- `start(configJson, mode, enableDpi, dpiPreset)` — Start VPN with optional DPI
- `stop()` → void — Stop both services
- `emergencyKill()` → void — Kill all processes immediately
- `getStatus()` → CoreStatus
- `getVpnCore()`, `getDpiManager()` → Access to components
- `hasAdminPrivileges()`, `requestAdminElevation()` → Windows admin support

**Signals**:
- `statusChanged(CoreStatus)` — Overall status changed
- `fullStartComplete()` — Both services running
- `fullStopComplete()` — Both services stopped
- `errorOccurred(QString)` — Error occurred

### KernelManager.cpp (~270 lines)
Master orchestrator implementation.

**Start Sequence**:
```
1. Check TUN admin requirement (Windows)
2. If DPI enabled: Start DPI Bypass
3. Wait 2 seconds
4. Start VPN
5. Monitor both until running
6. Emit fullStartComplete()
```

**Stop Sequence**:
```
1. Stop VPN gracefully
2. Wait 1 second
3. Stop DPI gracefully
4. Emit fullStopComplete()
```

**Key Features**:
- Admin privilege detection (Windows only)
- Admin elevation request with ShellExecute "runas"
- Mode-specific handling (TUN checks admin)
- Coordinated startup/shutdown timing
- Status aggregation from both components
- Error propagation to UI

**Windows Admin Detection**:
```cpp
// Check if process has admin token
OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken);
GetTokenInformation(hToken, TokenElevation, &elevation);
bool isAdmin = elevation.TokenIsElevated;
```

---

## Resource Files

### resources.qrc
Qt resource collection file for project assets.

**Referenced Resources**:
```
:/icons/app.png       — Application icon
:/icons/proxy.png     — Proxy protocol icon
:/icons/vpn.png       — VPN icon
:/icons/tunnel.png    — Tunnel icon
:/icons/group.png     — Group folder icon
```

**Note**: Current icons are 16x16 placeholder PNGs. Can be upgraded to higher quality.

### icons/
Directory containing application icons.

**Files**:
- `app.png` (16x16) — Blue, main app icon
- `proxy.png` (16x16) — Orange, for proxy profiles
- `vpn.png` (16x16) — Green, for VPN profiles
- `tunnel.png` (16x16) — Purple, for tunnel profiles
- `group.png` (16x16) — Light blue, for profile groups

---

## Build Configuration

### CMakeLists.txt (~60 lines)
CMake build configuration for Qt6 project.

**Key Settings**:
- C++20 standard required
- Qt6 components: Core, Gui, Widgets, Network, Concurrent
- AUTOMOC, AUTORCC, AUTOUIC enabled for Qt
- Platform-specific: Windows executable

**Linked Libraries**:
- Qt6::Core, Gui, Widgets, Network, Concurrent
- shell32, ole32 (Windows only, for admin API)

**Project Structure**:
```cmake
project(VPNBypass VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 20)
find_package(Qt6 COMPONENTS ... REQUIRED)
add_executable(${PROJECT_NAME} src/*.cpp src/*.h resources.qrc)
target_link_libraries(${PROJECT_NAME} Qt6::Widgets ...)
```

---

## Summary

| File | Lines | Purpose |
|------|-------|---------|
| main.cpp | 70 | App startup, dark theme |
| MainWindow.h | 60 | UI declaration |
| MainWindow.cpp | 550 | UI implementation |
| Logger.h | 70 | Logging interface |
| Logger.cpp | 150 | Logging implementation |
| SingBoxCore.h | 110 | VPN manager interface |
| SingBoxCore.cpp | 180 | VPN manager implementation |
| DpiBypassManager.h | 110 | DPI manager interface |
| DpiBypassManager.cpp | 200 | DPI manager implementation |
| KernelManager.h | 120 | Orchestrator interface |
| KernelManager.cpp | 270 | Orchestrator implementation |
| CMakeLists.txt | 60 | Build configuration |
| **Total** | **1900** | **Core functionality** |

---

**All code follows**:
- C++17/20 best practices
- Qt signal/slot patterns
- RAII memory management (std::unique_ptr)
- Proper error handling
- Comprehensive logging throughout
