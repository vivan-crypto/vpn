#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QCheckBox>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QGroupBox>
#include <QSettings>

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget *parent = nullptr);
    ~SettingsDialog();

    // Settings access
    bool isPortableMode() const { return portableCheck->isChecked(); }
    QString getConfigPath() const { return configPathEdit->text(); }
    bool isAutoStartDPI() const { return autoStartDPICheck->isChecked(); }
    int getDefaultDPIPreset() const { return defaultDPIPresetCombo->currentIndex(); }

    void setPortableMode(bool enabled) { portableCheck->setChecked(enabled); }
    void setConfigPath(const QString &path) { configPathEdit->setText(path); }
    void setAutoStartDPI(bool enabled) { autoStartDPICheck->setChecked(enabled); }
    void setDefaultDPIPreset(int preset) { defaultDPIPresetCombo->setCurrentIndex(preset); }    bool isAutoUpdateEnabled() const { return autoUpdateCheck->isChecked(); }
    void setAutoUpdateEnabled(bool enabled) { autoUpdateCheck->setChecked(enabled); }
signals:
    void checkUpdatesRequested();

private slots:
    void onBrowseConfigPath();
    void onAccept();
    void onReject();
    void onCheckUpdatesClicked();

private:
    void setupUI();
    void loadSettings();
    void saveSettings();

    // General settings
    QCheckBox *portableCheck;
    QLineEdit *configPathEdit;
    QPushButton *browseBtn;

    // DPI settings
    QCheckBox *autoStartDPICheck;
    QComboBox *defaultDPIPresetCombo;

    // Binary update settings
    QCheckBox *autoUpdateCheck;
    QPushButton *checkUpdateBtn;

    // Buttons
    QPushButton *okBtn;
    QPushButton *cancelBtn;

    QSettings *settings;
};

#endif // SETTINGSDIALOG_H