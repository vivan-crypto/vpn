# Component Usage Examples

## Logger System

### Initialization
```cpp
#include "Logger.h"

// In MainWindow constructor, after creating logsTextEdit:
Logger::init(logsTextEdit);
Logger::info("Application started");
```

### Logging
```cpp
Logger::debug("Debug message");          // Gray
Logger::info("Info message");            // White
Logger::warn("Warning message");         // Orange
Logger::error("Error message");          // Red
Logger::dpiBypass("DPI message");         // Cyan
```

### Output Format
```
[hh:mm:ss.zzz] DEBUG Debug message
[hh:mm:ss.zzz] INFO Info message
[hh:mm:ss.zzz] WARN Warning message
[hh:mm:ss.zzz] ERROR Error message
[hh:mm:ss.zzz] DPI DPI message
```

---

## SingBoxCore

### Basic Usage
```cpp
#include "SingBoxCore.h"

// Create instance
auto vpnCore = new SingBoxCore("/path/to/config.json", this);

// Connect signals
connect(vpnCore, &SingBoxCore::statusChanged, this, [](SingBoxCore::Status status) {
    switch (status) {
    case SingBoxCore::Running:
        Logger::info("VPN is running!");
        break;
    case SingBoxCore::Stopped:
        Logger::info("VPN stopped");
        break;
    case SingBoxCore::Error:
        Logger::error("VPN error!");
        break;
    }
});

// Start with config
QString configJson = R"({
    "inbounds": [...],
    "outbounds": [...]
})";

if (vpnCore->start(configJson)) {
    Logger::info("VPN started");
} else {
    Logger::error(vpnCore->getLastError());
}

// Check status
if (vpnCore->isRunning()) {
    Logger::info("VPN PID: " + QString::number(vpnCore->getPID()));
}

// Stop gracefully
vpnCore->stop();

// Emergency kill
vpnCore->kill();
```

### Signals
```cpp
// Status changes
connect(vpnCore, &SingBoxCore::statusChanged, ...);

// Stdout
connect(vpnCore, &SingBoxCore::logOutput, ...);

// Stderr
connect(vpnCore, &SingBoxCore::logError, ...);

// Process finished
connect(vpnCore, &SingBoxCore::crashed, [](int exitCode, QProcess::ExitStatus status) {
    Logger::error("VPN crashed with code: " + QString::number(exitCode));
});
```

---

## DpiBypassManager

### Basic Usage
```cpp
#include "DpiBypassManager.h"

// Create instance
auto dpiMgr = new DpiBypassManager("/path/to/config.json", this);

// Start with preset
if (dpiMgr->start(DpiBypassManager::RussiaRKN)) {
    Logger::dpiBypass("DPI bypass started!");
}

// Start with custom args
if (dpiMgr->start(DpiBypassManager::Custom, "--max-payload 1200")) {
    Logger::dpiBypass("Custom DPI bypass started!");
}

// Stop
dpiMgr->stop();

// Get status
if (dpiMgr->isRunning()) {
    Logger::dpiBypass("DPI PID: " + QString::number(dpiMgr->getPID()));
}
```

### Presets
```cpp
// Russia RKN
DpiBypassManager::RussiaRKN
// Args: -1 -e 1 --fake-sni --dns-addr 8.8.8.8 --blacklist russia-blacklist.txt

// General
DpiBypassManager::General
// Args: -p -q -r -s -e 2 --dns-addr 1.1.1.1

// Maximum
DpiBypassManager::Maximum
// Args: --max-payload 1200 --wrong-seq -f 2

// Custom
DpiBypassManager::Custom
// Args: User-provided string
```

---

## KernelManager (Orchestrator)

### Basic Usage
```cpp
#include "KernelManager.h"

// Create kernel manager
auto kernel = new KernelManager(configBasePath, this);

// Connect signals
connect(kernel, &KernelManager::statusChanged, this, [](KernelManager::CoreStatus status) {
    switch (status) {
    case KernelManager::AllStopped:
        Logger::info("All services stopped");
        break;
    case KernelManager::DpiOnly:
        Logger::info("Only DPI running");
        break;
    case KernelManager::VpnRunning:
        Logger::info("Only VPN running");
        break;
    case KernelManager::BothRunning:
        Logger::info("VPN + DPI running!");
        break;
    }
});

// Start VPN with DPI
QString configJson = R"({...})";
kernel->start(configJson, KernelManager::TUN, true, 0);  // TUN mode + Russia RKN preset

// Or start VPN only
kernel->start(configJson, KernelManager::SystemProxy, false);

// Stop both
kernel->stop();

// Emergency kill
kernel->emergencyKill();

// Get current status
auto status = kernel->getStatus();

// Access individual components
kernel->getVpnCore();
kernel->getDpiManager();
```

### Startup Sequence
```
User clicks START button
    ↓
KernelManager::start() called
    ↓
Check TUN admin? → Request elevation if needed
    ↓
DPI enabled? → Start DPI Bypass
    ↓
Wait 2 seconds
    ↓
Start VPN
    ↓
emit fullStartComplete()
```

### Shutdown Sequence
```
User clicks STOP button
    ↓
Stop VPN
    ↓
Wait 1 second
    ↓
Stop DPI Bypass
    ↓
emit fullStopComplete()
```

### Admin Check (Windows)
```cpp
if (KernelManager::hasAdminPrivileges()) {
    Logger::info("Running as admin");
} else {
    Logger::warn("Not running as admin");
    if (KernelManager::requestAdminElevation(appPath)) {
        Logger::info("Elevation requested");
    }
}
```

---

## Integration Example

```cpp
// In MainWindow constructor:
kernel = new KernelManager(configPath, this);
Logger::init(logsTextEdit);

connect(startStopBtn, &QPushButton::clicked, this, [this]() {
    if (kernel->getStatus() == KernelManager::AllStopped) {
        // Start
        bool enableDpi = dpiBypassCheckBox->isChecked();
        int preset = dpiPresetCombo->currentIndex();
        kernel->start(configJson, modeCombo->currentIndex(), enableDpi, preset);
    } else {
        // Stop
        kernel->stop();
    }
});

connect(modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, 
    [this](int index) {
        Logger::info("Mode changed to: " + modeCombo->currentText());
    });

connect(kernel, &KernelManager::statusChanged, this, [this](KernelManager::CoreStatus status) {
    switch (status) {
    case KernelManager::BothRunning:
        statusLabel->setText("Status: Running (VPN + DPI)");
        startStopBtn->setText("STOP");
        break;
    case KernelManager::VpnRunning:
        statusLabel->setText("Status: Running (VPN only)");
        startStopBtn->setText("STOP");
        break;
    case KernelManager::AllStopped:
        statusLabel->setText("Status: Idle");
        startStopBtn->setText("START");
        break;
    }
});
```

---

## Tips & Best Practices

### Logging
- Use Logger instead of direct append to QTextEdit
- Include prefixes like "[sing-box]" or "[DPI]" for clarity
- Choose appropriate log level for better filtering

### Process Management
- Always call stop() before destructing managers
- Use kill() only for emergencies
- Wait for stopped status before restarting

### UI Synchronization
- Connect all status changes to UI updates
- Disable buttons appropriately (e.g., no STOP while starting)
- Show clear error messages to users

### Configuration
- Store config paths in app data directory
- Support portable mode with .flag file
- Use QSettings for persistent preferences

### Error Handling
- Always check return values from start()
- Read getLastError() for details
- Show statusChanged signals to user
- Log all errors for debugging

---

## Typical User Workflow

```
1. User opens app → MainWindow shown, all stopped, Logger initialized
2. User selects profile with config
3. User selects mode (TUN/System Proxy/etc)
4. User optionally enables DPI Bypass + selects preset
5. User clicks START
6. KernelManager starts DPI (if enabled)
7. After 2 seconds, starts VPN
8. Status updates to "Running", logs show progress
9. User sees "VPN Running + DPI" in status label
10. User can click STOP to shut down gracefully
11. Both services stop sequentially with 1s delay
```
