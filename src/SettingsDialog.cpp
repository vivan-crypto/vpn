#include "SettingsDialog.h"

#include <QFileDialog>
#include <QStandardPaths>
#include <QApplication>
#include <QDir>
#include <QMessageBox>

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Settings");
    setModal(true);
    resize(500, 400);

    // Initialize settings
    settings = new QSettings("VPNBypass", "VPNBypass", this);

    setupUI();
    loadSettings();

    // Connect buttons
    connect(okBtn, &QPushButton::clicked, this, &SettingsDialog::onAccept);
    connect(cancelBtn, &QPushButton::clicked, this, &SettingsDialog::onReject);
    connect(browseBtn, &QPushButton::clicked, this, &SettingsDialog::onBrowseConfigPath);
    connect(checkUpdateBtn, &QPushButton::clicked, this, &SettingsDialog::onCheckUpdatesClicked);
}

SettingsDialog::~SettingsDialog()
{
}

void SettingsDialog::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // General Settings Group
    QGroupBox *generalGroup = new QGroupBox("General Settings");
    QVBoxLayout *generalLayout = new QVBoxLayout(generalGroup);

    // Portable mode
    portableCheck = new QCheckBox("Portable mode (store config next to executable)");
    generalLayout->addWidget(portableCheck);

    // Config path
    QHBoxLayout *pathLayout = new QHBoxLayout();
    QLabel *pathLabel = new QLabel("Config directory:");
    configPathEdit = new QLineEdit();
    configPathEdit->setReadOnly(true);
    browseBtn = new QPushButton("Browse...");

    pathLayout->addWidget(pathLabel);
    pathLayout->addWidget(configPathEdit);
    pathLayout->addWidget(browseBtn);
    generalLayout->addLayout(pathLayout);

    mainLayout->addWidget(generalGroup);

    // DPI Settings Group
    QGroupBox *dpiGroup = new QGroupBox("DPI Bypass Settings");
    QVBoxLayout *dpiLayout = new QVBoxLayout(dpiGroup);

    // Auto-start DPI
    autoStartDPICheck = new QCheckBox("Automatically start DPI bypass with VPN");
    autoStartDPICheck->setChecked(true); // Default enabled
    dpiLayout->addWidget(autoStartDPICheck);

    // Default DPI preset
    QHBoxLayout *presetLayout = new QHBoxLayout();
    QLabel *presetLabel = new QLabel("Default DPI preset:");
    defaultDPIPresetCombo = new QComboBox();
    defaultDPIPresetCombo->addItem("Russia RKN (default)", 0);
    defaultDPIPresetCombo->addItem("General", 1);
    defaultDPIPresetCombo->addItem("Maximum", 2);
    defaultDPIPresetCombo->addItem("Custom", 3);
    defaultDPIPresetCombo->setCurrentIndex(0);

    presetLayout->addWidget(presetLabel);
    presetLayout->addWidget(defaultDPIPresetCombo);
    presetLayout->addStretch();
    dpiLayout->addLayout(presetLayout);

    mainLayout->addWidget(dpiGroup);

    // Binary update settings
    QGroupBox *binGroup = new QGroupBox("Binaries & Updates");
    QVBoxLayout *binLayout = new QVBoxLayout(binGroup);
    autoUpdateCheck = new QCheckBox("Automatically download binaries on startup");
    binLayout->addWidget(autoUpdateCheck);
    checkUpdateBtn = new QPushButton("Check for Updates Now");
    binLayout->addWidget(checkUpdateBtn);
    mainLayout->addWidget(binGroup);

    // Buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    okBtn = new QPushButton("OK");
    okBtn->setDefault(true);
    cancelBtn = new QPushButton("Cancel");

    buttonLayout->addWidget(cancelBtn);
    buttonLayout->addWidget(okBtn);

    mainLayout->addLayout(buttonLayout);

    // Apply dark theme
    setStyleSheet(
        "QDialog { background-color: #212B2B; color: #E0E0E0; }"
        "QGroupBox { font-weight: bold; border: 1px solid #404854; border-radius: 5px; margin-top: 1ex; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px 0 5px; }"
        "QCheckBox { spacing: 5px; }"
        "QCheckBox::indicator { width: 13px; height: 13px; }"
        "QLineEdit { background-color: #2A3338; color: #E0E0E0; border: 1px solid #404854; padding: 4px; border-radius: 4px; }"
        "QComboBox { background-color: #2A3338; color: #E0E0E0; border: 1px solid #404854; padding: 4px; border-radius: 4px; }"
        "QComboBox::drop-down { border: none; }"
        "QComboBox::down-arrow { image: url(:/icons/down_arrow.png); width: 12px; height: 12px; }"
        "QPushButton { background-color: #2A8E2D; color: white; border: none; padding: 8px 16px; border-radius: 4px; }"
        "QPushButton:hover { background-color: #35A835; }"
        "QPushButton:pressed { background-color: #1F6920; }"
        "QLabel { color: #E0E0E0; }"
    );
}

void SettingsDialog::loadSettings()
{
    // Load from QSettings
    bool portable = settings->value("portableMode", false).toBool();
    QString configPath = settings->value("configPath",
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).toString();
    bool autoStartDPI = settings->value("autoStartDPI", true).toBool();
    int defaultPreset = settings->value("defaultDPIPreset", 0).toInt();
    bool autoUpdate = settings->value("autoUpdateBinaries", true).toBool();

    setPortableMode(portable);
    setConfigPath(configPath);
    setAutoStartDPI(autoStartDPI);
    setDefaultDPIPreset(defaultPreset);
    autoUpdateCheck->setChecked(autoUpdate);

    // Update config path based on portable mode
    if (portable) {
        QString exeDir = QCoreApplication::applicationDirPath();
        setConfigPath(exeDir);
    }
}

void SettingsDialog::saveSettings()
{
    settings->setValue("portableMode", isPortableMode());
    settings->setValue("configPath", getConfigPath());
    settings->setValue("autoStartDPI", isAutoStartDPI());
    settings->setValue("defaultDPIPreset", getDefaultDPIPreset());
    settings->setValue("autoUpdateBinaries", autoUpdateCheck->isChecked());
    settings->sync();
}

void SettingsDialog::onBrowseConfigPath()
{
    QString currentPath = configPathEdit->text();
    QString dir = QFileDialog::getExistingDirectory(this, "Select Config Directory",
                                                   currentPath,
                                                   QFileDialog::ShowDirsOnly |
                                                   QFileDialog::DontResolveSymlinks);

    if (!dir.isEmpty()) {
        configPathEdit->setText(dir);
    }
}

void SettingsDialog::onAccept()
{
    // Validate config path
    QString configPath = getConfigPath();
    QDir dir(configPath);

    if (!dir.exists()) {
        int result = QMessageBox::question(this, "Create Directory?",
                                         "Config directory does not exist. Create it?",
                                         QMessageBox::Yes | QMessageBox::No);

        if (result == QMessageBox::Yes) {
            if (!dir.mkpath(".")) {
                QMessageBox::critical(this, "Error", "Failed to create config directory");
                return;
            }
        } else {
            return;
        }
    }

    saveSettings();
    accept();
}

void SettingsDialog::onReject()
{
    reject();
}

void SettingsDialog::onCheckUpdatesClicked()
{
    emit checkUpdatesRequested();
}