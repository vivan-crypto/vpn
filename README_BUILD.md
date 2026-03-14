# VPN Bypass Manager - Build Instructions

## Project Structure

```
vpn/
├── CMakeLists.txt          # CMake configuration
├── src/
│   ├── main.cpp           # Application entry point
│   ├── MainWindow.h       # Main window header
│   ├── MainWindow.cpp     # Main window implementation
│   ├── resources.qrc      # Qt resource file (icons)
│   └── icons/             # Icon directory
│       ├── app.png
│       ├── proxy.png
│       ├── vpn.png
│       ├── tunnel.png
│       └── group.png
└── build/                 # Build directory (CMake)
```

## Prerequisites

### Windows (Recommended)

1. **Visual Studio 2022 Community** or **MSVC** compiler
2. **Qt 6.x** - Download from https://www.qt.io/download
3. **CMake 3.24+** - https://cmake.org/download/
4. **vcpkg** (optional) - https://github.com/Microsoft/vcpkg

### Linux (Development/Testing)

Ubuntu 24.04 or later:
```bash
sudo apt-get update
sudo apt-get install qt6-base-dev qt6-declarative-dev cmake build-essential
```

## Building on Windows

### Method 1: Using Visual Studio

1. Install Qt6 (e.g., to `C:\Qt\6.8.0`)
2. Open Command Prompt (or PowerShell)
3. Navigate to project directory:
   ```cmd
   cd C:\path\to\vpn
   ```

4. Create build directory and configure:
   ```cmd
   mkdir build && cd build
   cmake .. -DCMAKE_PREFIX_PATH="C:\Qt\6.8.0\msvc2022_64" -G "Visual Studio 17"
   ```

5. Build the project:
   ```cmd
   cmake --build . --config Release
   ```

6. Run the application:
   ```cmd
   .\Release\VPNBypass.exe
   ```

### Method 2: Using Qt Creator

1. Open Qt Creator
2. Open `CMakeLists.txt` as a project
3. Configure with Qt 6.x
4. Click "Build Project"
5. Run the application

### Method 3: Using vcpkg + CMake

```cmd
# Install vcpkg
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat

# Install Qt6
.\vcpkg install qt6:x64-windows

# Build project
cd ..\vpn
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE="path\to\vcpkg\scripts\buildsystems\vcpkg.cmake" -G "Visual Studio 17"
cmake --build . --config Release
```

## Building on Linux

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
./VPNBypass
```

## Architecture Overview

### Main Components

1. **MainWindow** - Central UI with sidebar, toolbar, and tabs
   - Sidebar: Profile groups management
   - Toolbar: VPN control, mode selection
   - TabWidget: Profiles, Logs, Settings, DPI Bypass

2. **SingBoxCore** (TODO) - sing-box process manager
   - Download & manage sing-box binary
   - Parse configuration
   - Start/stop process with logging
   - Real-time log streaming

3. **DpiBypassManager** (TODO) - GoodbyeDPI integration
   - Download GoodbyeDPI binary
   - Manage presets (Russia RKN, General, Maximum, Custom)
   - Start/stop process with logging
   - Coordinate with VPN startup

4. **KernelManager** (TODO) - Unified process control
   - Synchronous start/stop sequence
   - DPI → wait 2s → VPN (on startup)
   - VPN → DPI (on shutdown)
   - Admin elevation for TUN mode

### UI Structure

- **Dark Theme** - System-wide dark palette (inspired by NekoRay)
- **Responsive Layout** - Resizable splitter between sidebar and content
- **Real-time Logging** - Color-coded logs with search capability
- **System Tray Integration** - Minimize to tray, quick access menu

## Key Features (Implemented)

✅ Modern dark UI with Qt6 Fusion style
✅ Main window with splitter (sidebar + content)
✅ Toolbar with Start/Stop button and mode selector
✅ Profile list with icons
✅ Real-time log viewer with color formatting
✅ System tray integration with double-click toggle
✅ Responsive layout and theming

## Features (TODO)

⬜ sing-box integration (download, config, start/stop)
⬜ DPI Bypass with GoodbyeDPI
⬜ Profile import (multiple formats + subscriptions)
⬜ Real-time latency testing
⬜ Route management
⬜ TUN mode with admin elevation
⬜ Application settings dialog
⬜ Windows autostart integration

## Configuration

All settings are stored in:
- **Windows**: `%APPDATA%\VPNBypass\config.ini` or portable mode
- **Linux**: `~/.config/VPNBypass/config.ini`

Portable mode: Create `portable.flag` next to executable

## Notes

- Supports Windows 10/11 only for TUN mode
- GoodbyeDPI and sing-box are downloaded on first run
- Logs are automatically archived
- All processes run with proper privilege escalation on Windows
