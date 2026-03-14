#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

class SystemIntegrator : public QObject
{
    Q_OBJECT

public:
    enum IntegrationType {
        AutoStart,
        DesktopShortcut,
        StartMenuShortcut,
        ContextMenu,
        FirewallRule
    };

    explicit SystemIntegrator(QObject *parent = nullptr);
    ~SystemIntegrator();

    // Auto-start functionality
    bool isAutoStartEnabled() const;
    bool setAutoStartEnabled(bool enabled);
    bool addToAutoStart();
    bool removeFromAutoStart();

    // Shortcut creation
    bool createDesktopShortcut();
    bool createStartMenuShortcut();
    bool removeDesktopShortcut();
    bool removeStartMenuShortcut();

    // Context menu integration
    bool addContextMenuEntry();
    bool removeContextMenuEntry();

    // Firewall rules
    bool addFirewallRule();
    bool removeFirewallRule();
    bool isFirewallRuleActive() const;

    // System information
    QString getAppPath() const;
    QString getAppName() const;
    QString getDesktopPath() const;
    QString getStartMenuPath() const;

    // Check administrator privileges
    bool isAdministrator() const;
    bool runAsAdministrator(const QString &command = QString());

signals:
    void integrationChanged(IntegrationType type, bool success);
    void errorOccurred(const QString &error);

private:
    QString appPath;
    QString appName;
    QString desktopPath;
    QString startMenuPath;

    // Windows-specific implementation
    #ifdef Q_OS_WIN
    bool setRegistryValue(const QString &key, const QString &valueName, const QString &value);
    QString getRegistryValue(const QString &key, const QString &valueName) const;
    bool deleteRegistryValue(const QString &key, const QString &valueName);
    bool createShortcut(const QString &shortcutPath, const QString &targetPath,
                       const QString &arguments = QString(), const QString &description = QString());
    bool deleteShortcut(const QString &shortcutPath);
    #endif

    // Common helper methods
    bool executeCommand(const QString &command, bool asAdmin = false);

    // Other helper methods
    QString getShortcutName() const;
    QString getDesktopShortcutPath() const;
    QString getStartMenuShortcutPath() const;
};