#include "KernelManager.h"
#include "SingBoxCore.h"
#include "DpiBypassManager.h"
#include "Logger.h"

#include <QTimer>
#include <QCoreApplication>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#pragma comment(lib, "shell32.lib")
#endif

KernelManager::KernelManager(const QString &configBasePath, QObject *parent)
    : QObject(parent)
{
    // Create sing-box core
    vpnCore = std::make_unique<SingBoxCore>(configBasePath + "/config.json", this);
    
    // Create DPI bypass manager
    dpiManager = std::make_unique<DpiBypassManager>(configBasePath + "/dpi.json", this);

    // Connect VPN signals
    connect(vpnCore.get(), &SingBoxCore::statusChanged, this, &KernelManager::onVpnStatusChanged);

    // Connect DPI signals
    connect(dpiManager.get(), &DpiBypassManager::statusChanged, this, &KernelManager::onDpiStatusChanged);

    Logger::info("KernelManager initialized");
}

KernelManager::~KernelManager()
{
    stop();
}

void KernelManager::start(const QString &configJson, RunMode runMode, 
                         bool enableDpi, int dpiPreset)
{
    Logger::info("Starting kernel with mode: " + QString::number(runMode));

    // Check admin privileges for TUN mode
    if (runMode == TUN) {
        checkTunAdminRequirement(runMode);
    }

    shouldStartDpi = enableDpi;
    dpiPresetToUse = dpiPreset;

    if (enableDpi) {
        // Start DPI first
        Logger::info("Starting DPI bypass first...");
        waitingForDpiStart = true;
        
        if (!dpiManager->start(static_cast<DpiBypassManager::Preset>(dpiPreset))) {
            Logger::error("Failed to start DPI bypass");
            emit errorOccurred("Failed to start DPI bypass");
            waitingForDpiStart = false;
            return;
        }

        // Set timer to wait 2 seconds before starting VPN
        QTimer::singleShot(2000, this, [this, configJson]() {
            if (vpnCore && !configJson.isEmpty()) {
                Logger::info("Starting VPN after DPI bypass...");
                if (!vpnCore->start(configJson)) {
                    Logger::error("Failed to start VPN");
                    emit errorOccurred("Failed to start VPN");
                }
            }
            waitingForDpiStart = false;
        });
    } else {
        // Start VPN directly
        Logger::info("Starting VPN directly (no DPI bypass)...");
        if (!vpnCore->start(configJson)) {
            Logger::error("Failed to start VPN");
            emit errorOccurred("Failed to start VPN");
        }
    }

    updateOverallStatus();
}

void KernelManager::stop()
{
    Logger::info("Stopping kernel...");

    // Stop VPN first
    if (vpnCore && vpnCore->isRunning()) {
        Logger::info("Stopping VPN...");
        vpnCore->stop();
    }

    // Wait 1 second before stopping DPI
    QTimer::singleShot(1000, this, [this]() {
        if (dpiManager && dpiManager->isRunning()) {
            Logger::info("Stopping DPI bypass...");
            dpiManager->stop();
        }
        updateOverallStatus();
        emit fullStopComplete();
    });

    updateOverallStatus();
}

void KernelManager::emergencyKill()
{
    Logger::error("EMERGENCY KILL - terminating all processes");

    if (vpnCore) {
        vpnCore->kill();
    }

    if (dpiManager) {
        dpiManager->kill();
    }

    updateOverallStatus();
}

bool KernelManager::hasAdminPrivileges()
{
    #ifdef Q_OS_WIN
    BOOL isAdmin = FALSE;
    HANDLE hToken = NULL;

    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
        TOKEN_ELEVATION elevation;
        DWORD dwSize = sizeof(TOKEN_ELEVATION);

        if (GetTokenInformation(hToken, TokenElevation, &elevation, dwSize, &dwSize)) {
            isAdmin = elevation.TokenIsElevated;
        }
        CloseHandle(hToken);
    }

    return isAdmin == TRUE;
    #else
    return getuid() == 0;
    #endif
}

bool KernelManager::requestAdminElevation(const QString &appPath)
{
    #ifdef Q_OS_WIN
    SHELLEXECUTEINFO shExInfo = {0};
    shExInfo.cbSize = sizeof(shExInfo);
    shExInfo.fMask = SEE_MASK_NOCLOSEPROCESS;
    shExInfo.hwnd = NULL;
    shExInfo.lpVerb = L"runas";
    shExInfo.lpFile = reinterpret_cast<LPCWSTR>(appPath.utf16());
    shExInfo.nShow = SW_NORMAL;

    if (ShellExecuteEx(&shExInfo)) {
        Logger::info("Admin elevation requested");
        return true;
    } else {
        Logger::error("Failed to request admin elevation");
        return false;
    }
    #else
    Logger::info("Admin elevation not needed on Linux");
    return true;
    #endif
}

void KernelManager::updateOverallStatus()
{
    CoreStatus newStatus = AllStopped;

    bool vpnRunning = vpnCore && vpnCore->isRunning();
    bool dpiRunning = dpiManager && dpiManager->isRunning();

    if (vpnRunning && dpiRunning) {
        newStatus = BothRunning;
    } else if (vpnRunning) {
        newStatus = VpnRunning;
    } else if (dpiRunning) {
        newStatus = DpiOnly;
    } else {
        newStatus = AllStopped;
    }

    if (newStatus != currentStatus) {
        currentStatus = newStatus;
        Logger::info("Kernel status: " + QString::number(newStatus));
        emit statusChanged(newStatus);

        if (newStatus == BothRunning) {
            emit fullStartComplete();
        }
    }
}

void KernelManager::onVpnStatusChanged(int status)
{
    Logger::debug("VPN status changed: " + QString::number(status));
    updateOverallStatus();
}

void KernelManager::onDpiStatusChanged(int status)
{
    Logger::debug("DPI status changed: " + QString::number(status));
    updateOverallStatus();
}

void KernelManager::onStartTimeout()
{
    Logger::warn("Start timeout - VPN did not start within timeout period");
    emit errorOccurred("VPN startup timeout");
}

void KernelManager::onDpiReadyForVpn()
{
    Logger::info("DPI bypass ready, starting VPN...");
    // This is handled by QTimer in the start() method
}

void KernelManager::checkTunAdminRequirement(RunMode mode)
{
    if (mode == TUN && !hasAdminPrivileges()) {
        Logger::warn("TUN mode requires administrator privileges");
        if (!requestAdminElevation(QCoreApplication::applicationFilePath())) {
            emit errorOccurred("Admin elevation failed");
        }
    }
}
