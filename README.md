# VPN Bypass Manager

A modern Windows VPN client application with built-in DPI bypass capability, combining sing-box proxy engine with GoodbyeDPI anti-censorship tool. Interface inspired by NekoRay 4.x with dark theme and minimalist design.

## Features

### Core VPN (sing-box)
- 🔌 Multiple protocols: VLESS, VMess, Hysteria2, Shadowsocks, Trojan, SOCKS5
- 📋 Profile grouping and tagging with color labels
- 🌍 Multiple routing modes: TUN, System Proxy, Direct
- 🎯 Real-time latency testing (TCP/ICMP ping)
- 📦 Subscription support with auto-update
- ⚙️ Advanced routing rules (China bypass, LAN detection)

### DPI Bypass (GoodbyeDPI)
- 🚀 One-click activation with preset configurations
- 🏴 Russia RKN preset: fragmentation + fake SNI + DNS override
- 🔧 General purpose preset: multi-method obfuscation
- 📊 Maximum payload preset: aggressive anti-DPI settings
- 🎛️ Custom arguments editor for power users
- 🔄 Automatic coordination with VPN startup

### UI/UX
- 🎨 Dark theme inspired by NekoRay
- 📱 Responsive layout with resizable sidebar
- 🖥️ System tray integration with hotkeys
- 📊 Real-time log viewer with color coding
- ⚡ Fast, lightweight implementation in Qt6
- 🔒 Admin elevation for TUN mode

## System Requirements

- **OS**: Windows 10/11 (64-bit)
- **RAM**: 256 MB minimum
- **Disk**: 100 MB free space
- **Network**: Internet connection for downloads

## Quick Start

### Building

See [BUILD INSTRUCTIONS](README_BUILD.md) for detailed compilation guide.

```bash
# Windows with Visual Studio
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH="C:\Qt\6.8.0\msvc2022_64" -G "Visual Studio 17"
cmake --build . --config Release
.\Release\VPNBypass.exe
```

### First Run

1. Launch `VPNBypass.exe`
2. Add a proxy subscription (Menu → Import from URL)
3. Select a profile
4. Click **START** button
5. Choose routing mode (TUN recommended for Windows)
6. (Optional) Configure DPI bypass in Settings

## Project Structure

```
vpn/
├── CMakeLists.txt              # CMake build configuration
├── CHANGELOG.md               # Version history
├── README.md                  # This file
├── README_BUILD.md            # Build instructions
├── src/
│   ├── main.cpp              # Application entry point
│   ├── MainWindow.h/.cpp     # Main window UI
│   ├── core/                 # (TODO)
│   │   ├── SingBoxCore.h
│   │   ├── DpiBypassManager.h
│   │   └── KernelManager.h
│   ├── models/               # (TODO)
│   │   ├── Profile.h
│   │   ├── Group.h
│   │   └── ProxyConfig.h
│   ├── utils/                # (TODO)
│   │   ├── FileManager.h
│   │   ├── ProcessManager.h
│   │   └── Logger.h
│   ├── ui/                   # (TODO)
│   │   ├── SettingsDialog.h
│   │   ├── ImportDialog.h
│   │   └── ProfileEditor.h
│   └── resources.qrc         # Qt resource file
└── build/                    # CMake build output
```

## Architecture

### MainWindow
Central UI container with 3 main areas:
- **Left Sidebar**: Profile group tree with add button
- **Toolbar**: VPN control, mode selector, status indicator
- **Central Area**: Tab widget with Profiles, Logs, Settings, DPI Bypass

### SingBoxCore (TODO)
Handles sing-box proxy engine:
- Binary download and management
- Configuration generation
- Process lifecycle (start/stop/monitor)
- Real-time log streaming
- Latency testing

### DpiBypassManager (TODO)
Manages GoodbyeDPI anti-censorship:
- Binary download
- Preset management
- Process control
- Coordinated startup with VPN

### KernelManager (TODO)
Unified controller for VPN system:
- Start sequence: DPI → wait 2s → VPN
- Stop sequence: VPN → DPI
- Admin elevation handling
- State synchronization

## Configuration

### Storage Paths
- **Windows** (Normal): `%APPDATA%\VPNBypass\`
- **Windows** (Portable): Create `portable.flag` next to .exe
- **Linux**: `~/.config/VPNBypass/`

### Settings
All settings saved in `config.json`:
```json
{
  "profiles": [...],
  "lastProfile": "profile-id",
  "vpnMode": "TUN",
  "dpiBypassEnabled": true,
  "dpiPreset": "russia-rkn",
  "systemProxyEnabled": false
}
```

## Keybindings

- `Ctrl+T` - Test latency
- `Ctrl+V` - Toggle VPN
- `Ctrl+P` - Toggle system proxy
- `Ctrl+N` - New profile
- `Ctrl+K` - Kill process (emergency)
- `Alt+F4` / `Esc` - Minimize to tray

## Known Issues

- TUN mode requires administrator privileges
- GoodbyeDPI binary not signed (Windows Defender may warn)
- First startup downloads ~50 MB (sing-box + GoodbyeDPI)

## Contributing

Contributions welcome! Please follow Qt/C++ coding standards and include tests.

## License

MIT License - See LICENSE file

## Credits

- Based on architecture of **NekoRay** by MatsuriDayo
- Uses **sing-box** by SagerNet
- DPI bypass by **GoodbyeDPI** by ValdikSS
- UI framework: **Qt6**

---

**Version**: 1.0.0 Alpha
**Last Updated**: March 2026