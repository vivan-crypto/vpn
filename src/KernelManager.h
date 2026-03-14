#pragma once

#include <QString>
#include <QObject>
#include <memory>

class SingBoxCore;
class DpiBypassManager;

/**
 * @class KernelManager
 * @brief Orchestrates VPN and DPI bypass startup/shutdown
 * 
 * Coordinates the lifecycle of both processes:
 * - Start sequence: DPI bypass → wait 2s → VPN
 * - Stop sequence: VPN → wait 1s → DPI bypass
 * - Handles admin elevation for TUN mode
 * - Synchronizes state between components
 */
class KernelManager : public QObject
{
    Q_OBJECT

public:
    enum RunMode
    {
        TUN,
        SystemProxy,
        SOCKS5,
        Direct
    };

    enum CoreStatus
    {
        AllStopped,
        DpiOnly,
        VpnRunning,
        BothRunning,
        Error
    };

    explicit KernelManager(const QString &configBasePath, QObject *parent = nullptr);
    ~KernelManager();

    /**
     * @brief Start VPN with optional DPI bypass
     * @param configJson sing-box configuration
     * @param runMode TUN, System Proxy, SOCKS5, or Direct
     * @param enableDpi Whether to start DPI bypass before VPN
     * @param dpiPreset Which DPI preset to use
     */
    void start(const QString &configJson, RunMode runMode, 
               bool enableDpi = false, int dpiPreset = 0);

    /**
     * @brief Stop VPN and DPI bypass
     */
    void stop();

    /**
     * @brief Emergency kill all processes
     */
    void emergencyKill();

    /**
     * @brief Get current overall status
     */
    CoreStatus getStatus() const { return currentStatus; }

    /**
     * @brief Get VPN process object
     */
    SingBoxCore *getVpnCore() const { return vpnCore.get(); }

    /**
     * @brief Get DPI bypass object
     */
    DpiBypassManager *getDpiManager() const { return dpiManager.get(); }

    /**
     * @brief Check admin privileges (Windows only)
     */
    static bool hasAdminPrivileges();

    /**
     * @brief Request admin elevation (Windows only)
     */
    static bool requestAdminElevation(const QString &appPath);

signals:
    /**
     * @brief Emitted when overall status changes
     */
    void statusChanged(CoreStatus newStatus);

    /**
     * @brief Emitted when both VPN and DPI are ready
     */
    void fullStartComplete();

    /**
     * @brief Emitted when both VPN and DPI are stopped
     */
    void fullStopComplete();

    /**
     * @brief Emitted when an error occurs
     */
    void errorOccurred(const QString &message);

private slots:
    void onVpnStatusChanged(int status);
    void onDpiStatusChanged(int status);
    void onStartTimeout();
    void onDpiReadyForVpn();

private:
    void updateStatus();
    void updateOverallStatus();
    void checkTunAdminRequirement(RunMode mode);

    std::unique_ptr<SingBoxCore> vpnCore;
    std::unique_ptr<DpiBypassManager> dpiManager;
    CoreStatus currentStatus = AllStopped;
    
    bool shouldStartDpi = false;
    bool waitingForDpiStart = false;
    int dpiPresetToUse = 0;
};
