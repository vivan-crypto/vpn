# Changelog

All notable changes to this project will be documented in this file.

## [1.0.0-alpha] - 2026-03-09

### Added
- Modern Qt6 Widgets application with dark theme
- Main window with sidebar and tabbed interface
- Toolbar with VPN control (Start/Stop button)
- System tray integration with context menu
- Placeholder profile list with icons
- Real-time log viewer with color-coded messages
- Mode selector (TUN, System Proxy, SOCKS5, Direct)
- System Proxy toggle button
- Latency test button (UI only, no backend yet)
- Responsive layout with QSplitter
- CMake build system with Qt6 support
- Windows/Linux build instructions

### Coming Soon
- SingBoxCore: sing-box binary management and execution
- DpiBypassManager: GoodbyeDPI integration with presets
- KernelManager: Unified VPN + DPI startup/shutdown
- Profile import: JSON, base64, vmess://, vless://, etc.
- Subscription management with auto-update
- Real latency testing (TCP SYN + ICMP echo)
- Settings dialog with persistent configuration
- Admin elevation handler for TUN mode
- Application autostart (Windows only)
- Profile groups and tag management
- Advanced routing rules editor
- DPI bypass preset manager
- Process monitoring and auto-restart
- Import from clipboard
- Network interface detection

## Development Notes

- UI skeleton complete, ready for backend integration
- All Qt signals/slots properly connected
- Styling and theming system in place
- Build system configured and tested
- Icon placeholders created (can be replaced)
- Ready to implement core managers and process handlers
