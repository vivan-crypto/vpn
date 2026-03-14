# Development Roadmap

## Phase 1: Foundation ✅ DONE
- [x] Qt6 project setup with CMake
- [x] Main window with QSplitter layout
- [x] Left sidebar with profile groups (QTreeWidget)
- [x] Central area with tabbed interface
- [x] Toolbar with buttons and controls
- [x] System tray integration
- [x] Dark theme and styling
- [x] Basic signal/slot connections
- [x] Placeholder icons

## Phase 2: Core Managers (NEXT)
- [ ] SingBoxCore class
  - [ ] sing-box binary download (check release tag)
  - [ ] Config file generation from JSON
  - [ ] QProcess start/stop/kill
  - [ ] Stdout/stderr logging
  - [ ] Status tracking (running/stopped/error)

- [ ] DpiBypassManager class
  - [ ] GoodbyeDPI binary download
  - [ ] Preset management (4 presets)
  - [ ] Custom arguments handler
  - [ ] QProcess execution
  - [ ] [DPI] prefixed logging

- [ ] KernelManager class
  - [ ] Startup sequence (DPI → wait 2s → VPN)
  - [ ] Shutdown sequence
  - [ ] State synchronization
  - [ ] Error handling and recovery

## Phase 3: Data Models
- [ ] Profile class (name, url, protocol, tags, color)
- [ ] ProxyConfig class (JSON parser for sing-box)
- [ ] Group class (name, profiles list)
- [ ] ProfileManager (CRUD operations, storage)
- [ ] SubscriptionManager (auto-update, URL parsing)

## Phase 4: UI Improvements
- [ ] Settings dialog
  - [ ] General settings (language, theme, startup behavior)
  - [ ] Network settings (proxy mode options)
  - [ ] DPI bypass presets selector
  - [ ] Latency test interval
  - [ ] Log level selector
  
- [ ] Import dialogs
  - [ ] Import from URL (subscription)
  - [ ] Import from clipboard
  - [ ] Import from file
  - [ ] URL validity checker
  
- [ ] Profile editor
  - [ ] Name, URL, tags, color editing
  - [ ] Protocol-specific options
  - [ ] Test connection button
  
- [ ] Profile list enhancements
  - [ ] Drag-drop reordering
  - [ ] Right-click context menu
  - [ ] Group filtering
  - [ ] Tag filtering
  - [ ] Search box

- [ ] Log viewer improvements
  - [ ] Search/filter by level (Info/Debug/Warning/Error)
  - [ ] Export logs to file
  - [ ] Clear logs button
  - [ ] Max log size limit (+ rotation)

## Phase 5: Features
- [ ] Real latency testing
  - [ ] TCP SYN ping (port 80/443)
  - [ ] ICMP echo (fallback)
  - [ ] Batch test all profiles
  - [ ] Display results in profile list
  
- [ ] Routing modes
  - [ ] TUN mode (requires admin)
  - [ ] System Proxy mode
  - [ ] SOCKS5 inbound (for apps)
  - [ ] Direct passthrough

- [ ] Advanced routing
  - [ ] Global whitelist/blacklist
  - [ ] China IP bypass rules
  - [ ] Custom rule editor
  - [ ] Route by domain/IP/process

- [ ] Windows integration
  - [ ] Admin elevation for TUN
  - [ ] Autostart option
  - [ ] Context menu: "Open with VPN"
  - [ ] Protocol handler: vpn:// URLs

- [ ] Auto-update
  - [ ] Check for new sing-box releases
  - [ ] Check for app updates
  - [ ] Background update downloads

## Phase 6: Polish & Optimization
- [ ] Performance optimization
  - [ ] Config lazy-loading
  - [ ] Log buffer optimization
  - [ ] Process polling improvement
  
- [ ] UI/UX refinements
  - [ ] Animation polish
  - [ ] Keyboard shortcuts
  - [ ] Drag-drop support
  - [ ] Recent profiles quick menu
  
- [ ] Error handling
  - [ ] Network error recovery
  - [ ] Binary not found handling
  - [ ] Permission error messages
  - [ ] Crash recovery
  
- [ ] Testing
  - [ ] Unit tests for managers
  - [ ] Integration tests
  - [ ] UI tests
  - [ ] Windows/Linux compatibility

## Phase 7: Distribution
- [ ] Creating installer
- [ ] Code signing (Windows)
- [ ] Version tagging
- [ ] Release notes
- [ ] GitHub Releases

## Notes
- All phases subject to change based on feedback
- Estimated timeline: 4-6 weeks for MVP
- MVP = Phase 1 (done) + Phase 2 + Phase 5 (basic)
