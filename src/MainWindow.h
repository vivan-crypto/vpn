#pragma once

#include <QMainWindow>
#include <QSplitter>
#include <QTreeWidget>
#include <QListWidget>
#include <QToolBar>
#include <QPushButton>
#include <QTabWidget>
#include <QTextEdit>
#include <QComboBox>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QLabel>
#include <QCheckBox>
#include <QSettings>
#include <memory>
#include "UpdateManager.h"

class KernelManager;
class ProfileManager;
class Profile;
class SettingsDialog;
class ImportDialog;
class LatencyTester;
class SubscriptionManager;
class RoutingEditor;
class ProfileEditor;
class BinaryManager;
class SystemIntegrator;
class PerformanceMonitor;
class StatsPanel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    // Toolbar actions
    void onTestLatency();
    void onToggleVPN();
    void onToggleSystemProxy();
    void onModeChanged(int index);

    // Sidebar actions
    void onAddGroup();
    void onAddProfile();
    void onRemoveProfile();
    void onProfileSelectionChanged();

    // Tray actions
    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);
    void onTrayQuit();
    void onTrayToggleVPN();

    // Menu actions
    void onImportUrl();
    void onImportClipboard();
    void onSettings();
    void onCheckUpdatesRequested();

    // DPI Bypass actions
    void onDPIEnableChanged(bool enabled);
    void onDPIPresetChanged(int index);
    void onDPICustomArgsChanged();

    // Subscription actions
    void onManageSubscriptions();

    // Routing actions
    void onEditRoutingRules();

    // Profile editing actions
    void onEditProfile();

    // Phase 6 actions
    void onManageDownloads();
    void onManageSystemIntegration();
    void onManageAdvancedFeatures();

    // Update manager actions
    void onCheckUpdates();
    void onUpdateFound(const UpdateManager::UpdateInfo &info);
    void onUpdateCheckError(const QString &error);

private slots:
    // Kernel manager slots
    void onKernelStatusChanged(int status);
    void onKernelStartComplete();
    void onKernelStopComplete();
    void onKernelError(const QString &message);

    // Profile manager slots
    void onProfilesLoaded(int count);
    void onProfileSelected(const QString &id);
    void refreshProfileList();

private:
    void setupUI();
    void setupToolbar();
    void setupSidebar();
    void setupCentralArea();
    void setupTray();
    void setupConnections();
    void applyStyleSheet();

    // UI Components - Left sidebar
    QTreeWidget *profileGroups = nullptr;
    QPushButton *addGroupBtn = nullptr;

    // UI Components - Central area
    QSplitter *mainSplitter = nullptr;
    QListWidget *profilesList = nullptr;
    QTabWidget *tabWidget = nullptr;

    // Tabs
    QWidget *profilesTab = nullptr;
    QWidget *logsTab = nullptr;
    QWidget *settingsTab = nullptr;
    QWidget *dpiBypassTab = nullptr;
    StatsPanel *statsTab = nullptr;

    // Toolbar components
    QToolBar *mainToolbar = nullptr;
    QPushButton *testLatencyBtn = nullptr;
    QPushButton *startStopBtn = nullptr;
    QPushButton *systemProxyBtn = nullptr;
    QComboBox *modeCombo = nullptr;
    QLabel *statusLabel = nullptr;

    // New toolbar buttons
    QPushButton *settingsBtn = nullptr;
    QPushButton *subscriptionsBtn = nullptr;
    QPushButton *routingBtn = nullptr;
    QPushButton *addProfileBtn = nullptr;
    QPushButton *checkUpdatesBtn = nullptr;

    // Phase 6 toolbar buttons
    QPushButton *downloadsBtn = nullptr;
    QPushButton *systemBtn = nullptr;
    QPushButton *advancedBtn = nullptr;

    // Logs
    QTextEdit *logsTextEdit = nullptr;

    // Settings
    QSettings *settings = nullptr;

    // Dialogs
    SettingsDialog *settingsDialog = nullptr;
    ImportDialog *importDialog = nullptr;

    // DPI Bypass controls
    QCheckBox *dpiEnableCheck = nullptr;
    QComboBox *dpiPresetCombo = nullptr;
    QTextEdit *dpiCustomArgsEdit = nullptr;

    // New managers
    std::unique_ptr<LatencyTester> latencyTester;
    std::unique_ptr<SubscriptionManager> subscriptionManager;
    std::unique_ptr<RoutingEditor> routingEditor;
    std::unique_ptr<ProfileEditor> profileEditor;
    std::unique_ptr<BinaryManager> binaryManager;
    std::unique_ptr<SystemIntegrator> systemIntegrator;
    std::unique_ptr<UpdateManager> updateManager;
    std::unique_ptr<PerformanceMonitor> performanceMonitor;
    // System tray
    QSystemTrayIcon *trayIcon = nullptr;
    QMenu *trayMenu = nullptr;

    // Core managers
    std::unique_ptr<KernelManager> kernel;
    std::unique_ptr<ProfileManager> profileManager;

    // State
    bool isVPNRunning = false;
    bool isSystemProxyEnabled = false;
};
