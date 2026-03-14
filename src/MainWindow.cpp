#include "MainWindow.h"
#include "Logger.h"
#include "KernelManager.h"
#include "ProfileManager.h"
#include "Profile.h"
#include "SettingsDialog.h"
#include "ImportDialog.h"
#include "LatencyTester.h"
#include "SubscriptionManager.h"
#include "RoutingEditor.h"
#include "ProfileEditor.h"
#include "BinaryManager.h"
#include "SystemIntegration.h"  // we'll create shortly for auto-start/protocol
#include "SystemIntegrator.h"
#include "UpdateManager.h"
#include "PerformanceMonitor.h"
#include "StatsPanel.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QApplication>
#include <QGuiApplication>
#include <QClipboard>
#include <QMessageBox>
#include <QEvent>
#include <QCloseEvent>
#include <QSizePolicy>
#include <QDateTime>
#include <QStandardPaths>
#include <QCheckBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("VPN Bypass Manager");
    setWindowIcon(QIcon(":/icons/app.png"));
    resize(1200, 700);

    setupUI();
    setupTray();
    setupConnections();
    applyStyleSheet();

    // Initialize logger after logsTextEdit is created
    Logger::init(logsTextEdit);
    Logger::info("Application started");

    // Initialize settings
    settings = new QSettings("VPNBypass", "VPNBypass", this);

    // Initialize core managers
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    
    kernel = std::make_unique<KernelManager>(configDir, this);
    profileManager = std::make_unique<ProfileManager>(configDir, this);

    // Initialize new managers
    latencyTester = std::make_unique<LatencyTester>(this);
    subscriptionManager = std::make_unique<SubscriptionManager>(this);
    routingEditor = std::make_unique<RoutingEditor>(this);
    profileEditor = std::make_unique<ProfileEditor>(this);
    binaryManager = std::make_unique<BinaryManager>(configDir, this);
    systemIntegrator = std::make_unique<SystemIntegrator>(this);
    updateManager = std::make_unique<UpdateManager>(this);
    performanceMonitor = std::make_unique<PerformanceMonitor>(this);

    // configure binary manager signals
    connect(binaryManager.get(), &BinaryManager::updateProgress,
            this, [](const QString &binary, qint64 r, qint64 t){
                Logger::info(QString("Downloading %1: %2/%3").arg(binary).arg(r).arg(t));
            });
    connect(binaryManager.get(), &BinaryManager::updateCompleted,
            this, [](const QString &binary, bool success, const QString &msg){
                Logger::info(QString("%1 update %2: %3").arg(binary, success ? "succeeded" : "failed", msg));
            });
    connect(binaryManager.get(), &BinaryManager::allUpdatesFinished,
            this, [](){ Logger::info("All binary updates finished"); });

    // Apply auto-update preference from stored settings
    bool autoUpdate = settings->value("autoUpdateBinaries", true).toBool();
    binaryManager->setAutoUpdateEnabled(autoUpdate);
    if (autoUpdate) {
        binaryManager->ensureBinaries();
    }

    // Connect kernel signals
    connect(kernel.get(), QOverload<KernelManager::CoreStatus>::of(&KernelManager::statusChanged), 
            this, &MainWindow::onKernelStatusChanged);
    connect(kernel.get(), &KernelManager::fullStartComplete, 
            this, &MainWindow::onKernelStartComplete);
    connect(kernel.get(), &KernelManager::fullStopComplete, 
            this, &MainWindow::onKernelStopComplete);
    connect(kernel.get(), QOverload<const QString&>::of(&KernelManager::errorOccurred), 
            this, &MainWindow::onKernelError);

    // Connect profile manager signals
    connect(profileManager.get(), QOverload<int>::of(&ProfileManager::profilesLoaded), 
            this, &MainWindow::onProfilesLoaded);
    connect(profileManager.get(), QOverload<const QString&>::of(&ProfileManager::profileSelected), 
            this, &MainWindow::onProfileSelected);
    connect(profileManager.get(), QOverload<const QString&>::of(&ProfileManager::profileAdded), 
            this, [this]() { refreshProfileList(); });
    connect(profileManager.get(), QOverload<const QString&>::of(&ProfileManager::profileUpdated), 
            this, [this]() { refreshProfileList(); });
    connect(profileManager.get(), QOverload<const QString&>::of(&ProfileManager::profileDeleted), 
            this, [this]() { refreshProfileList(); });

    // Connect update manager signals
    connect(updateManager.get(), &UpdateManager::updateFound,
            this, &MainWindow::onUpdateFound);
    connect(updateManager.get(), &UpdateManager::updateCheckError,
            this, &MainWindow::onUpdateCheckError);

    // Start performance monitoring
    performanceMonitor->start();

    // Load profiles
    profileManager->loadProfiles();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    // Create central widget
    QWidget *centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);

    // Main layout
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Setup toolbar
    setupToolbar();

    // Create main splitter (sidebar | content)
    mainSplitter = new QSplitter(Qt::Horizontal);
    mainLayout->addWidget(mainSplitter);

    // Setup left sidebar
    setupSidebar();

    // Setup central area
    setupCentralArea();

    // Set splitter proportions (220px sidebar, rest for content)
    mainSplitter->setStretchFactor(0, 0);
    mainSplitter->setStretchFactor(1, 1);
    mainSplitter->setSizes({220, 980});
}

void MainWindow::setupToolbar()
{
    mainToolbar = addToolBar("Main Toolbar");
    mainToolbar->setObjectName("MainToolbar");
    mainToolbar->setMovable(false);
    mainToolbar->setIconSize(QSize(24, 24));

    // Test Latency button
    testLatencyBtn = new QPushButton("Ping All");
    testLatencyBtn->setMaximumWidth(100);
    mainToolbar->addWidget(testLatencyBtn);

    mainToolbar->addSeparator();

    // Start/Stop button (large toggle)
    startStopBtn = new QPushButton("START");
    startStopBtn->setMaximumWidth(120);
    startStopBtn->setMinimumHeight(40);
    QFont fontStart = startStopBtn->font();
    fontStart.setPointSize(11);
    fontStart.setBold(true);
    startStopBtn->setFont(fontStart);
    startStopBtn->setStyleSheet(
        "QPushButton { background-color: #2A8E2D; color: white; border-radius: 4px; }"
        "QPushButton:hover { background-color: #35A835; }"
        "QPushButton:pressed { background-color: #1F6920; }"
    );
    mainToolbar->addWidget(startStopBtn);

    mainToolbar->addSeparator();

    // System Proxy toggle
    systemProxyBtn = new QPushButton("System Proxy: OFF");
    systemProxyBtn->setMaximumWidth(150);
    systemProxyBtn->setCheckable(true);
    mainToolbar->addWidget(systemProxyBtn);

    mainToolbar->addSeparator();

    // Current Mode
    QLabel *modeLabel = new QLabel("Mode:");
    mainToolbar->addWidget(modeLabel);

    modeCombo = new QComboBox();
    modeCombo->addItem("TUN");
    modeCombo->addItem("System Proxy");
    modeCombo->addItem("SOCKS5");
    modeCombo->addItem("Direct");
    modeCombo->setMaximumWidth(150);
    mainToolbar->addWidget(modeCombo);

    mainToolbar->addSeparator();

    // Status label
    statusLabel = new QLabel("Status: Idle");
    statusLabel->setStyleSheet("color: #FFB84D; font-weight: bold;");
    mainToolbar->addWidget(statusLabel);

    // Stretch to right side
    QWidget *spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    mainToolbar->addWidget(spacer);

    // Settings button
    settingsBtn = new QPushButton("Settings");
    settingsBtn->setMaximumWidth(100);
    mainToolbar->addWidget(settingsBtn);

    mainToolbar->addSeparator();

    // New feature buttons
    subscriptionsBtn = new QPushButton("Subscriptions");
    subscriptionsBtn->setMaximumWidth(120);
    mainToolbar->addWidget(subscriptionsBtn);

    routingBtn = new QPushButton("Routing");
    routingBtn->setMaximumWidth(100);
    mainToolbar->addWidget(routingBtn);

    addProfileBtn = new QPushButton("Add Profile");
    addProfileBtn->setMaximumWidth(120);
    mainToolbar->addWidget(addProfileBtn);

    mainToolbar->addSeparator();

    // Phase 6 buttons
    downloadsBtn = new QPushButton("Downloads");
    downloadsBtn->setMaximumWidth(100);
    mainToolbar->addWidget(downloadsBtn);

    systemBtn = new QPushButton("System");
    systemBtn->setMaximumWidth(80);
    mainToolbar->addWidget(systemBtn);

    advancedBtn = new QPushButton("Advanced");
    advancedBtn->setMaximumWidth(100);
    mainToolbar->addWidget(advancedBtn);

    mainToolbar->addSeparator();

    // Check Updates button
    checkUpdatesBtn = new QPushButton("Check Updates");
    checkUpdatesBtn->setMaximumWidth(120);
    mainToolbar->addWidget(checkUpdatesBtn);
}

void MainWindow::setupSidebar()
{
    QWidget *sidebarWidget = new QWidget();
    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebarWidget);
    sidebarLayout->setContentsMargins(0, 0, 0, 0);
    sidebarLayout->setSpacing(0);

    // Profiles groups tree
    profileGroups = new QTreeWidget();
    profileGroups->setHeaderLabel("Groups");
    profileGroups->setColumnCount(1);
    profileGroups->setAnimated(true);
    profileGroups->setIndentation(15);
    profileGroups->setMaximumWidth(220);

    // Add some example groups for testing
    QTreeWidgetItem *defaultGroup = new QTreeWidgetItem(profileGroups);
    defaultGroup->setText(0, "Default Group");
    defaultGroup->setIcon(0, QIcon(":/icons/group.png"));

    QTreeWidgetItem *customGroup = new QTreeWidgetItem(profileGroups);
    customGroup->setText(0, "Custom Group");
    customGroup->setIcon(0, QIcon(":/icons/group.png"));

    sidebarLayout->addWidget(profileGroups);

    // Add Group button
    addGroupBtn = new QPushButton("+ Add Group");
    addGroupBtn->setMinimumHeight(40);
    addGroupBtn->setStyleSheet(
        "QPushButton { background-color: #2A5F8E; color: white; border-radius: 4px; }"
        "QPushButton:hover { background-color: #34789C; }"
    );
    sidebarLayout->addWidget(addGroupBtn);

    mainSplitter->addWidget(sidebarWidget);
}

void MainWindow::setupCentralArea()
{
    QWidget *centralAreaWidget = new QWidget();
    QVBoxLayout *centralLayout = new QVBoxLayout(centralAreaWidget);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);

    // Create tab widget for Profiles / Logs / Settings / DPI Bypass
    tabWidget = new QTabWidget();

    // Profiles Tab
    profilesTab = new QWidget();
    QVBoxLayout *profilesLayout = new QVBoxLayout(profilesTab);

    profilesList = new QListWidget();
    profilesList->setMinimumWidth(300);

    profilesLayout->addWidget(profilesList);
    tabWidget->addTab(profilesTab, "Profiles");

    // Logs Tab
    logsTab = new QWidget();
    QVBoxLayout *logsLayout = new QVBoxLayout(logsTab);

    logsTextEdit = new QTextEdit();
    logsTextEdit->setReadOnly(true);
    logsTextEdit->setFont(QFont("Courier New", 9));
    logsTextEdit->setStyleSheet(
        "QTextEdit { background-color: #1F1F1F; color: #E0E0E0; border: none; }"
    );

    logsLayout->addWidget(logsTextEdit);
    tabWidget->addTab(logsTab, "Logs");

    // Settings Tab
    settingsTab = new QWidget();
    QVBoxLayout *settingsLayout = new QVBoxLayout(settingsTab);
    settingsLayout->setSpacing(15);
    settingsLayout->setContentsMargins(15, 15, 15, 15);

    // General settings
    QGroupBox *generalGroup = new QGroupBox("General");
    QVBoxLayout *generalLayout = new QVBoxLayout(generalGroup);

    QPushButton *openSettingsBtn = new QPushButton("Open Settings Dialog");
    openSettingsBtn->setMaximumWidth(200);
    connect(openSettingsBtn, &QPushButton::clicked, this, &MainWindow::onSettings);
    generalLayout->addWidget(openSettingsBtn);

    QLabel *settingsDesc = new QLabel("Configure application settings, portable mode, and DPI defaults.");
    settingsDesc->setWordWrap(true);
    generalLayout->addWidget(settingsDesc);

    settingsLayout->addWidget(generalGroup);

    // Import settings
    QGroupBox *importGroup = new QGroupBox("Import Profiles");
    QVBoxLayout *importLayout = new QVBoxLayout(importGroup);

    QPushButton *importUrlBtn = new QPushButton("Import from URL");
    QPushButton *importClipboardBtn = new QPushButton("Import from Clipboard");

    connect(importUrlBtn, &QPushButton::clicked, this, &MainWindow::onImportUrl);
    connect(importClipboardBtn, &QPushButton::clicked, this, &MainWindow::onImportClipboard);

    importLayout->addWidget(importUrlBtn);
    importLayout->addWidget(importClipboardBtn);

    QLabel *importDesc = new QLabel("Import proxy profiles from URLs, clipboard, or files.");
    importDesc->setWordWrap(true);
    importLayout->addWidget(importDesc);

    settingsLayout->addWidget(importGroup);
    settingsLayout->addStretch();

    tabWidget->addTab(settingsTab, "Settings");

    // DPI Bypass Tab
    dpiBypassTab = new QWidget();
    QVBoxLayout *dpiLayout = new QVBoxLayout(dpiBypassTab);
    dpiLayout->setSpacing(15);
    dpiLayout->setContentsMargins(15, 15, 15, 15);

    // Enable DPI bypass
    QGroupBox *enableGroup = new QGroupBox("DPI Bypass Control");
    QVBoxLayout *enableLayout = new QVBoxLayout(enableGroup);

    dpiEnableCheck = new QCheckBox("Enable DPI bypass");
    dpiEnableCheck->setChecked(settings->value("dpiEnabled", true).toBool());
    connect(dpiEnableCheck, &QCheckBox::toggled, this, &MainWindow::onDPIEnableChanged);

    QLabel *enableDesc = new QLabel("Enable GoodbyeDPI to bypass censorship and deep packet inspection.");
    enableDesc->setWordWrap(true);

    enableLayout->addWidget(dpiEnableCheck);
    enableLayout->addWidget(enableDesc);

    dpiLayout->addWidget(enableGroup);

    // Preset selection
    QGroupBox *presetGroup = new QGroupBox("DPI Preset");
    QVBoxLayout *presetLayout = new QVBoxLayout(presetGroup);

    QLabel *presetLabel = new QLabel("Select DPI bypass preset:");
    dpiPresetCombo = new QComboBox();
    dpiPresetCombo->addItem("Russia RKN (default)", 0);
    dpiPresetCombo->addItem("General", 1);
    dpiPresetCombo->addItem("Maximum", 2);
    dpiPresetCombo->addItem("Custom", 3);
    dpiPresetCombo->setCurrentIndex(settings->value("dpiPreset", 0).toInt());
    connect(dpiPresetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onDPIPresetChanged);

    QLabel *presetDesc = new QLabel("Choose from predefined DPI bypass configurations or use custom arguments.");
    presetDesc->setWordWrap(true);

    presetLayout->addWidget(presetLabel);
    presetLayout->addWidget(dpiPresetCombo);
    presetLayout->addWidget(presetDesc);

    dpiLayout->addWidget(presetGroup);

    // Custom arguments
    QGroupBox *customGroup = new QGroupBox("Custom Arguments");
    QVBoxLayout *customLayout = new QVBoxLayout(customGroup);

    QLabel *customLabel = new QLabel("Custom GoodbyeDPI arguments (when Custom preset is selected):");
    dpiCustomArgsEdit = new QTextEdit();
    dpiCustomArgsEdit->setPlainText(settings->value("dpiCustomArgs", "").toString());
    dpiCustomArgsEdit->setMaximumHeight(100);
    dpiCustomArgsEdit->setPlaceholderText("--fake-sni example.com --dns-addr 8.8.8.8");
    connect(dpiCustomArgsEdit, &QTextEdit::textChanged, this, &MainWindow::onDPICustomArgsChanged);

    QLabel *customDesc = new QLabel("Advanced users can specify custom GoodbyeDPI command-line arguments.");
    customDesc->setWordWrap(true);

    customLayout->addWidget(customLabel);
    customLayout->addWidget(dpiCustomArgsEdit);
    customLayout->addWidget(customDesc);

    dpiLayout->addWidget(customGroup);
    dpiLayout->addStretch();

    tabWidget->addTab(dpiBypassTab, "DPI Bypass");

    // Stats panel tab
    statsTab = new StatsPanel(performanceMonitor.get(), this);
    tabWidget->addTab(statsTab, "Stats");

    // Set tab colors
    tabWidget->setStyleSheet(
        "QTabBar::tab { padding: 8px 16px; }"
        "QTabBar::tab:selected { background-color: #2A8E2D; color: white; }"
    );

    centralLayout->addWidget(tabWidget);
    mainSplitter->addWidget(centralAreaWidget);
}

void MainWindow::setupTray()
{
    trayIcon = new QSystemTrayIcon(this);
    trayIcon->setIcon(QIcon(":/icons/app.png"));

    trayMenu = new QMenu(this);

    QAction *actionOpen = trayMenu->addAction("Open");
    QAction *actionToggle = trayMenu->addAction("Start/Stop");
    trayMenu->addSeparator();
    QAction *actionExit = trayMenu->addAction("Exit");

    connect(actionOpen, &QAction::triggered, this, [this]() {
        showNormal();
        activateWindow();
    });

    connect(actionToggle, &QAction::triggered, this, &MainWindow::onTrayToggleVPN);
    connect(actionExit, &QAction::triggered, this, &MainWindow::onTrayQuit);

    trayIcon->setContextMenu(trayMenu);
    trayIcon->show();

    connect(trayIcon, &QSystemTrayIcon::activated, this, &MainWindow::onTrayIconActivated);
}

void MainWindow::setupConnections()
{
    // Toolbar
    connect(testLatencyBtn, &QPushButton::clicked, this, &MainWindow::onTestLatency);
    connect(startStopBtn, &QPushButton::clicked, this, &MainWindow::onToggleVPN);
    connect(systemProxyBtn, &QPushButton::clicked, this, &MainWindow::onToggleSystemProxy);
    connect(modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onModeChanged);

    // Sidebar
    connect(addGroupBtn, &QPushButton::clicked, this, &MainWindow::onAddGroup);

    // Profile list
    connect(profilesList, &QListWidget::itemSelectionChanged, this, &MainWindow::onProfileSelectionChanged);

    // New buttons
    connect(settingsBtn, &QPushButton::clicked, this, &MainWindow::onSettings);
    connect(subscriptionsBtn, &QPushButton::clicked, this, &MainWindow::onManageSubscriptions);
    connect(routingBtn, &QPushButton::clicked, this, &MainWindow::onEditRoutingRules);
    connect(addProfileBtn, &QPushButton::clicked, this, &MainWindow::onAddProfile);

    // Phase 6 buttons (temporary connections - will be replaced with proper dialogs)
    connect(downloadsBtn, &QPushButton::clicked, this, &MainWindow::onManageDownloads);
    connect(systemBtn, &QPushButton::clicked, this, &MainWindow::onManageSystemIntegration);
    connect(advancedBtn, &QPushButton::clicked, this, &MainWindow::onManageAdvancedFeatures);

    // Check Updates button
    connect(checkUpdatesBtn, &QPushButton::clicked, this, &MainWindow::onCheckUpdates);
}

void MainWindow::applyStyleSheet()
{
    setStyleSheet(
        "QMainWindow { background-color: #212B2B; }"
        "QToolBar { background-color: #1F2B35; border-bottom: 1px solid #0A0E11; }"
        "QToolBar::separator { width: 1px; background-color: #404854; }"
        "QSplitter::handle { background-color: #333F4A; }"
        "QTreeWidget { background-color: #2A3338; color: #E0E0E0; border: none; }"
        "QTreeWidget::item:selected { background-color: #2A8E2D; }"
        "QListWidget { background-color: #2A3338; color: #E0E0E0; border: none; }"
        "QListWidget::item:selected { background-color: #2A8E2D; }"
        "QTabWidget::pane { border: none; background-color: #212B2B; }"
        "QTabBar::tab { background-color: #1F2B35; color: #A0A0A0; padding: 8px 16px; }"
        "QTabBar::tab:selected { background-color: #2A8E2D; color: white; }"
        "QTextEdit { background-color: #1F1F1F; color: #E0E0E0; border: none; }"
        "QPushButton { color: white; border-radius: 4px; padding: 4px 8px; }"
        "QComboBox { background-color: #2A3338; color: #E0E0E0; border: 1px solid #404854; padding: 4px; border-radius: 4px; }"
        "QLabel { color: #E0E0E0; }"
    );
}

// Slot implementations

void MainWindow::onToggleVPN()
{
    if (!kernel) {
        Logger::error("Kernel manager not initialized");
        return;
    }

    auto status = kernel->getStatus();

    if (status == KernelManager::AllStopped) {
        // Start VPN
        Profile *selectedProfile = profileManager->getSelectedProfile();
        if (!selectedProfile || selectedProfile->getRawConfig().isEmpty()) {
            Logger::error("No profile selected or profile has no config");
            QMessageBox::warning(this, "Error", "Please select a profile first");
            return;
        }

        bool enableDpi = true;  // TODO: Get from DPI checkbox
        int dpiPreset = 0;       // TODO: Get from DPI combo

        startStopBtn->setEnabled(false);
        statusLabel->setText("Status: Starting...");

        kernel->start(selectedProfile->getRawConfig(), 
                     static_cast<KernelManager::RunMode>(modeCombo->currentIndex()), 
                     enableDpi, dpiPreset);
    } else {
        // Stop VPN
        startStopBtn->setEnabled(false);
        statusLabel->setText("Status: Stopping...");
        kernel->stop();
    }
}

void MainWindow::onToggleSystemProxy()
{
    isSystemProxyEnabled = !isSystemProxyEnabled;

    if (isSystemProxyEnabled) {
        systemProxyBtn->setText("System Proxy: ON");
        systemProxyBtn->setChecked(true);
        Logger::info("System proxy enabled");
    } else {
        systemProxyBtn->setText("System Proxy: OFF");
        systemProxyBtn->setChecked(false);
        Logger::info("System proxy disabled");
    }
}

void MainWindow::onModeChanged(int index)
{
    QString modes[] = {"TUN", "System Proxy", "SOCKS5", "Direct"};
    Logger::info("Mode changed to: " + modes[index]);
}

void MainWindow::onAddGroup()
{
    bool ok;
    QString groupName = "New Group";  // TODO: Use input dialog

    QTreeWidgetItem *newGroup = new QTreeWidgetItem(profileGroups);
    newGroup->setText(0, groupName);
    newGroup->setIcon(0, QIcon(":/icons/group.png"));

    Logger::info("Group added: " + groupName);
}

void MainWindow::onProfileSelectionChanged()
{
    auto selectedItems = profilesList->selectedItems();
    if (!selectedItems.isEmpty()) {
        QString profileId = selectedItems[0]->data(Qt::UserRole).toString();
        Logger::debug("Profile selected: " + selectedItems[0]->text());
        profileManager->selectProfile(profileId);
    }
}

void MainWindow::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::DoubleClick || reason == QSystemTrayIcon::Trigger) {
        if (isVisible()) {
            hide();
        } else {
            showNormal();
            activateWindow();
        }
    }
}

void MainWindow::onTrayToggleVPN()
{
    onToggleVPN();
}

void MainWindow::onTrayQuit()
{
    QApplication::quit();
}

void MainWindow::onImportUrl()
{
    if (!importDialog) {
        importDialog = new ImportDialog(this);
        connect(importDialog, &ImportDialog::importProfiles,
                this, [this](const QStringList &urls, const QString &group) {
            // Import profiles
            for (const QString &url : urls) {
                QString id = profileManager->importFromUrl(url, group);
                if (id.isEmpty()) {
                    Logger::error("Failed to import: " + url);
                } else {
                    Logger::info("Imported profile: " + url);
                }
            }
            Logger::info(QString("Imported %1 profiles to group '%2'").arg(urls.size()).arg(group));
        });
    }

    // Switch to URL tab
    //importDialog->tabWidget->setCurrentIndex(0);
    importDialog->exec();
}

void MainWindow::onImportClipboard()
{
    if (!importDialog) {
        importDialog = new ImportDialog(this);
        connect(importDialog, &ImportDialog::importProfiles,
                this, [this](const QStringList &urls, const QString &group) {
            // Import profiles
            for (const QString &url : urls) {
                QString id = profileManager->importFromUrl(url, group);
                if (id.isEmpty()) {
                    Logger::error("Failed to import: " + url);
                } else {
                    Logger::info("Imported profile: " + url);
                }
            }
            Logger::info(QString("Imported %1 profiles to group '%2'").arg(urls.size()).arg(group));
        });
    }

    // Switch to clipboard tab and paste
    //importDialog->tabWidget->setCurrentIndex(1);
    //importDialog->onImportFromClipboard(); // Paste clipboard content
    importDialog->exec();
}

void MainWindow::onSettings()
{
    if (!settingsDialog) {
        settingsDialog = new SettingsDialog(this);
        // hook update request signal
        connect(settingsDialog, &SettingsDialog::checkUpdatesRequested,
                this, &MainWindow::onCheckUpdatesRequested);
    }

    // Load current settings into dialog
    settingsDialog->setPortableMode(settings->value("portableMode", false).toBool());
    settingsDialog->setConfigPath(settings->value("configPath",
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).toString());
    settingsDialog->setAutoStartDPI(settings->value("autoStartDPI", true).toBool());
    settingsDialog->setDefaultDPIPreset(settings->value("defaultDPIPreset", 0).toInt());
    settingsDialog->setAutoUpdateEnabled(settings->value("autoUpdateBinaries", true).toBool());

    if (settingsDialog->exec() == QDialog::Accepted) {
        // Save settings
        settings->setValue("portableMode", settingsDialog->isPortableMode());
        settings->setValue("configPath", settingsDialog->getConfigPath());
        settings->setValue("autoStartDPI", settingsDialog->isAutoStartDPI());
        settings->setValue("defaultDPIPreset", settingsDialog->getDefaultDPIPreset());
        settings->setValue("autoUpdateBinaries", settingsDialog->isAutoUpdateEnabled());
        settings->sync();

        Logger::info("Settings saved");

        // Update DPI enable checkbox if changed
        dpiEnableCheck->setChecked(settingsDialog->isAutoStartDPI());
        // apply binary manager auto-update
        if (binaryManager) {
            binaryManager->setAutoUpdateEnabled(settingsDialog->isAutoUpdateEnabled());
        }
    }
}

void MainWindow::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::WindowStateChange) {
        if (isMinimized()) {
            hide();
            event->ignore();
        }
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (trayIcon->isVisible()) {
        hide();
        event->ignore();
    } else {
        event->accept();
    }
}

void MainWindow::onKernelStatusChanged(int status)
{
    KernelManager::CoreStatus coreStatus = static_cast<KernelManager::CoreStatus>(status);

    startStopBtn->setEnabled(true);

    switch (coreStatus) {
    case KernelManager::AllStopped:
        startStopBtn->setText("START");
        startStopBtn->setStyleSheet(
            "QPushButton { background-color: #2A8E2D; color: white; border-radius: 4px; }"
            "QPushButton:hover { background-color: #35A835; }"
            "QPushButton:pressed { background-color: #1F6920; }"
        );
        statusLabel->setText("Status: Idle");
        statusLabel->setStyleSheet("color: #FFB84D; font-weight: bold;");
        trayIcon->setToolTip("VPN Bypass Manager - STOPPED");
        break;

    case KernelManager::DpiOnly:
        statusLabel->setText("Status: DPI Only");
        statusLabel->setStyleSheet("color: #64C8DC; font-weight: bold;");
        trayIcon->setToolTip("VPN Bypass Manager - DPI Running");
        break;

    case KernelManager::VpnRunning:
        startStopBtn->setText("STOP");
        startStopBtn->setStyleSheet(
            "QPushButton { background-color: #C1392B; color: white; border-radius: 4px; }"
            "QPushButton:hover { background-color: #E74C3C; }"
            "QPushButton:pressed { background-color: #A93226; }"
        );
        statusLabel->setText("Status: VPN Running");
        statusLabel->setStyleSheet("color: #2ECC71; font-weight: bold;");
        trayIcon->setToolTip("VPN Bypass Manager - RUNNING");
        break;

    case KernelManager::BothRunning:
        startStopBtn->setText("STOP");
        startStopBtn->setStyleSheet(
            "QPushButton { background-color: #C1392B; color: white; border-radius: 4px; }"
            "QPushButton:hover { background-color: #E74C3C; }"
            "QPushButton:pressed { background-color: #A93226; }"
        );
        statusLabel->setText("Status: VPN + DPI Running");
        statusLabel->setStyleSheet("color: #2ECC71; font-weight: bold;");
        trayIcon->setToolTip("VPN Bypass Manager - RUNNING (VPN+DPI)");
        break;

    case KernelManager::Error:
        statusLabel->setText("Status: Error");
        statusLabel->setStyleSheet("color: #E74C3C; font-weight: bold;");
        trayIcon->setToolTip("VPN Bypass Manager - ERROR");
        break;
    }
}

void MainWindow::onKernelStartComplete()
{
    Logger::info("VPN startup complete!");
    QMessageBox::information(this, "Success", "VPN and DPI bypass started successfully");
}

void MainWindow::onKernelStopComplete()
{
    Logger::info("VPN shutdown complete");
}

void MainWindow::onKernelError(const QString &message)
{
    Logger::error("Kernel error: " + message);
    QMessageBox::critical(this, "VPN Error", message);
}

void MainWindow::onProfilesLoaded(int count)
{
    Logger::info("Loaded " + QString::number(count) + " profiles");
    refreshProfileList();
}

void MainWindow::onProfileSelected(const QString &id)
{
    Profile *profile = profileManager->getProfile(id);
    if (profile) {
        Logger::info("Selected profile: " + profile->getName());
    }
}

void MainWindow::refreshProfileList()
{
    profilesList->clear();

    const auto &profiles = profileManager->getAllProfiles();
    for (const auto &profile : profiles) {
        QListWidgetItem *item = new QListWidgetItem();
        item->setText(profile.displayName());
        item->setData(Qt::UserRole, profile.getId());
        
        // Set color based on profile color
        QColor displayColor = profile.getColor();
        item->setBackground(displayColor.darker(150));
        item->setForeground(displayColor.lighter(200));

        // Set icon based on protocol
        QString protocolName = Profile::protocolName(profile.getProtocol());
        if (protocolName == "VLESS" || protocolName == "VMess") {
            item->setIcon(QIcon(":/icons/vpn.png"));
        } else if (protocolName == "Shadowsocks" || protocolName == "Trojan") {
            item->setIcon(QIcon(":/icons/proxy.png"));
        } else {
            item->setIcon(QIcon(":/icons/tunnel.png"));
        }

        profilesList->addItem(item);
    }

    Logger::debug("Profile list refreshed: " + QString::number(profiles.size()) + " profiles");
}

void MainWindow::onDPIEnableChanged(bool enabled)
{
    settings->setValue("dpiEnabled", enabled);
    Logger::info(enabled ? "DPI bypass enabled" : "DPI bypass disabled");
}

void MainWindow::onDPIPresetChanged(int index)
{
    settings->setValue("dpiPreset", index);
    QString presetName = dpiPresetCombo->itemText(index);
    Logger::info("DPI preset changed to: " + presetName);
}

void MainWindow::onDPICustomArgsChanged()
{
    QString customArgs = dpiCustomArgsEdit->toPlainText();
    settings->setValue("dpiCustomArgs", customArgs);
    // Don't log every keystroke, just save silently
}

void MainWindow::onTestLatency()
{
    if (!latencyTester) {
        Logger::error("Latency tester not initialized");
        return;
    }

    statusLabel->setText("Status: Testing latency...");
    Logger::info("Testing latency for all profiles...");

    // Get all profiles and test them
    const auto &profiles = profileManager->getAllProfiles();
    QList<QPair<QString, QPair<QString, int>>> testList;

    for (const auto &profile : profiles) {
        // For now, just test a few known ports
        // In production, this would parse the actual server/port from profile
        QString host = "8.8.8.8"; // Google DNS as example
        int port = 53; // DNS port
        testList.append(qMakePair(profile.getId(), qMakePair(host, port)));
    }

    connect(latencyTester.get(), &LatencyTester::allTestsCompleted, this, [this]() {
        statusLabel->setText("Status: Idle");
        Logger::info("Latency testing completed");
    });

    latencyTester->testProfiles(testList);
}

void MainWindow::onManageSubscriptions()
{
    Logger::info("Opening subscription manager...");
    // TODO: Implement subscription management dialog
    QMessageBox::information(this, "Subscriptions", "Subscription management coming soon!");
}

void MainWindow::onEditRoutingRules()
{
    if (!routingEditor) {
        routingEditor = std::make_unique<RoutingEditor>(this);
    }

    if (routingEditor->exec() == QDialog::Accepted) {
        Logger::info("Routing rules updated");
        // TODO: Apply routing rules to VPN configuration
    }
}

void MainWindow::onAddProfile()
{
    if (!profileEditor) {
        profileEditor = std::make_unique<ProfileEditor>(this);
    }

    profileEditor->setEditMode(false);
    profileEditor->setWindowTitle("Add Profile");

    if (profileEditor->exec() == QDialog::Accepted) {
        Profile newProfile = profileEditor->getProfile();
        profileManager->addProfile(newProfile);
        Logger::info("Added new profile: " + newProfile.getName());
    }
}

void MainWindow::onEditProfile()
{
    // TODO: Implement profile editing
    Logger::info("Profile editing not yet implemented");
}

void MainWindow::onRemoveProfile()
{
    // TODO: Implement profile removal
    Logger::info("Profile removal not yet implemented");
}

void MainWindow::onManageDownloads()
{
    QMessageBox::information(this, "Binary Downloads",
                           "Binary download management will be implemented here.\n"
                           "This will allow downloading sing-box and GoodbyeDPI binaries from GitHub releases.");
}

void MainWindow::onCheckUpdatesRequested()
{
    if (binaryManager) {
        Logger::info("User requested update check");
        binaryManager->checkForUpdates();
    }
}

void MainWindow::onManageSystemIntegration()
{
    QMessageBox::information(this, "System Integration",
                           "System integration management will be implemented here.\n"
                           "This includes auto-start, desktop shortcuts, and firewall rules.");
}

void MainWindow::onManageAdvancedFeatures()
{
    QMessageBox::information(this, "Advanced Features",
                           "Advanced features management will be implemented here.\n"
                           "This includes proxy chains, load balancing, and traffic monitoring.");
}

void MainWindow::onCheckUpdates()
{
    statusLabel->setText("Status: Checking for updates...");
    Logger::info("Checking for software updates...");
    if (updateManager) {
        updateManager->checkForUpdates();
    }
}

void MainWindow::onUpdateFound(const UpdateManager::UpdateInfo &info)
{
    statusLabel->setText("Status: Update available");
    QString message = QString("Version %1 is available!\n\n"
                             "Release Date: %2\n"
                             "Download Size: %3 MB\n\n"
                             "Changelog:\n%4\n\n"
                             "Would you like to download and install this update?")
        .arg(info.version)
        .arg(info.releaseDate.toString("yyyy-MM-dd hh:mm:ss"))
        .arg(info.downloadSize / (1024 * 1024))
        .arg(info.changelog);

    QMessageBox::StandardButton reply = QMessageBox::question(this, "Update Available", message,
                                                               QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        Logger::info("User agreed to update. Starting download...");
        if (updateManager) {
            updateManager->downloadUpdate(info);
        }
    }
}

void MainWindow::onUpdateCheckError(const QString &error)
{
    statusLabel->setText("Status: Update check failed");
    Logger::error("Update check failed: " + error);
    QMessageBox::warning(this, "Update Check Failed", "Failed to check for updates:\n" + error);
}
