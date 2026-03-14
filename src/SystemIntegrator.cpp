#include "SystemIntegrator.h"

#include <QStandardPaths>
#include <QCoreApplication>
#include <QDir>
#include <QDebug>
#include <QProcess>

#ifdef Q_OS_WIN
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#endif

SystemIntegrator::SystemIntegrator(QObject *parent)
    : QObject(parent)
{
    appPath = QCoreApplication::applicationFilePath();
    appName = QCoreApplication::applicationName();
    if (appName.isEmpty()) {
        appName = "VPNBypass";
    }

    desktopPath = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    startMenuPath = QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation);
}

SystemIntegrator::~SystemIntegrator()
{
}

bool SystemIntegrator::isAutoStartEnabled() const
{
    #ifdef Q_OS_WIN
    QString regKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    QString value = getRegistryValue(regKey, appName);
    return !value.isEmpty() && value == appPath;
    #else
    // For other platforms, check .desktop file in autostart directory
    QString autostartPath = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) +
                           "/autostart/" + appName + ".desktop";
    return QFile::exists(autostartPath);
    #endif
}

bool SystemIntegrator::setAutoStartEnabled(bool enabled)
{
    if (enabled) {
        return addToAutoStart();
    } else {
        return removeFromAutoStart();
    }
}

bool SystemIntegrator::addToAutoStart()
{
    #ifdef Q_OS_WIN
    QString regKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    bool success = setRegistryValue(regKey, appName, "\"" + appPath + "\"");
    emit integrationChanged(AutoStart, success);
    return success;
    #else
    // Create .desktop file for Linux
    QString autostartDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + "/autostart";
    QDir dir(autostartDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QString desktopFile = autostartDir + "/" + appName + ".desktop";
    QFile file(desktopFile);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << "[Desktop Entry]\n";
        stream << "Type=Application\n";
        stream << "Name=" << appName << "\n";
        stream << "Exec=" << appPath << "\n";
        stream << "Terminal=false\n";
        stream << "X-GNOME-Autostart-enabled=true\n";
        file.close();
        emit integrationChanged(AutoStart, true);
        return true;
    }
    emit integrationChanged(AutoStart, false);
    return false;
    #endif
}

bool SystemIntegrator::removeFromAutoStart()
{
    #ifdef Q_OS_WIN
    QString regKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    bool success = deleteRegistryValue(regKey, appName);
    emit integrationChanged(AutoStart, success);
    return success;
    #else
    QString desktopFile = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) +
                         "/autostart/" + appName + ".desktop";
    bool success = QFile::remove(desktopFile);
    emit integrationChanged(AutoStart, success);
    return success;
    #endif
}

bool SystemIntegrator::createDesktopShortcut()
{
    #ifdef Q_OS_WIN
    QString shortcutPath = getDesktopShortcutPath();
    bool success = createShortcut(shortcutPath, appPath, QString(), appName + " VPN Client");
    emit integrationChanged(DesktopShortcut, success);
    return success;
    #else
    // Create .desktop file on desktop
    QString desktopFile = desktopPath + "/" + appName + ".desktop";
    QFile file(desktopFile);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << "[Desktop Entry]\n";
        stream << "Type=Application\n";
        stream << "Name=" << appName << "\n";
        stream << "Exec=" << appPath << "\n";
        stream << "Terminal=false\n";
        stream << "Icon=network-vpn\n";
        file.close();
        file.setPermissions(QFile::ReadUser | QFile::WriteUser | QFile::ExeUser |
                           QFile::ReadGroup | QFile::ExeGroup |
                           QFile::ReadOther | QFile::ExeOther);
        emit integrationChanged(DesktopShortcut, true);
        return true;
    }
    emit integrationChanged(DesktopShortcut, false);
    return false;
    #endif
}

bool SystemIntegrator::createStartMenuShortcut()
{
    #ifdef Q_OS_WIN
    QString shortcutPath = getStartMenuShortcutPath();
    bool success = createShortcut(shortcutPath, appPath, QString(), appName + " VPN Client");
    emit integrationChanged(StartMenuShortcut, success);
    return success;
    #else
    // Create .desktop file in applications directory
    QString appFile = startMenuPath + "/" + appName + ".desktop";
    QFile file(appFile);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << "[Desktop Entry]\n";
        stream << "Type=Application\n";
        stream << "Name=" << appName << "\n";
        stream << "Exec=" << appPath << "\n";
        stream << "Terminal=false\n";
        stream << "Icon=network-vpn\n";
        stream << "Categories=Network;VPN;\n";
        file.close();
        file.setPermissions(QFile::ReadUser | QFile::WriteUser | QFile::ExeUser |
                           QFile::ReadGroup | QFile::ExeGroup |
                           QFile::ReadOther | QFile::ExeOther);
        emit integrationChanged(StartMenuShortcut, true);
        return true;
    }
    emit integrationChanged(StartMenuShortcut, false);
    return false;
    #endif
}

bool SystemIntegrator::removeDesktopShortcut()
{
    #ifdef Q_OS_WIN
    QString shortcutPath = getDesktopShortcutPath();
    bool success = deleteShortcut(shortcutPath);
    emit integrationChanged(DesktopShortcut, success);
    return success;
    #else
    QString desktopFile = desktopPath + "/" + appName + ".desktop";
    bool success = QFile::remove(desktopFile);
    emit integrationChanged(DesktopShortcut, success);
    return success;
    #endif
}

bool SystemIntegrator::removeStartMenuShortcut()
{
    #ifdef Q_OS_WIN
    QString shortcutPath = getStartMenuShortcutPath();
    bool success = deleteShortcut(shortcutPath);
    emit integrationChanged(StartMenuShortcut, success);
    return success;
    #else
    QString appFile = startMenuPath + "/" + appName + ".desktop";
    bool success = QFile::remove(appFile);
    emit integrationChanged(StartMenuShortcut, success);
    return success;
    #endif
}

bool SystemIntegrator::addContextMenuEntry()
{
    #ifdef Q_OS_WIN
    // Add context menu for .v2ray files or similar
    QString regKey = "HKEY_CLASSES_ROOT\\Directory\\Background\\shell\\" + appName;
    bool success = setRegistryValue(regKey, QString(), "Open with " + appName) &&
                   setRegistryValue(regKey + "\\command", QString(), "\"" + appPath + "\" \"%V\"");
    emit integrationChanged(ContextMenu, success);
    return success;
    #else
    // Not implemented for other platforms
    emit integrationChanged(ContextMenu, false);
    return false;
    #endif
}

bool SystemIntegrator::removeContextMenuEntry()
{
    #ifdef Q_OS_WIN
    QString regKey = "HKEY_CLASSES_ROOT\\Directory\\Background\\shell\\" + appName;
    bool success = deleteRegistryValue(regKey + "\\command", QString()) &&
                   deleteRegistryValue(regKey, QString());
    emit integrationChanged(ContextMenu, success);
    return success;
    #else
    emit integrationChanged(ContextMenu, false);
    return false;
    #endif
}

bool SystemIntegrator::addFirewallRule()
{
    #ifdef Q_OS_WIN
    QString command = QString("netsh advfirewall firewall add rule name=\"%1\" dir=in action=allow program=\"%2\" enable=yes")
                     .arg(appName, appPath);
    bool success = executeCommand(command, true);
    emit integrationChanged(FirewallRule, success);
    return success;
    #else
    // For Linux, use ufw or firewalld
    QString command = QString("ufw allow from any to any app %1").arg(appName.toLower());
    bool success = executeCommand(command, true);
    emit integrationChanged(FirewallRule, success);
    return success;
    #endif
}

bool SystemIntegrator::removeFirewallRule()
{
    #ifdef Q_OS_WIN
    QString command = QString("netsh advfirewall firewall delete rule name=\"%1\"").arg(appName);
    bool success = executeCommand(command, true);
    emit integrationChanged(FirewallRule, success);
    return success;
    #else
    QString command = QString("ufw delete allow %1").arg(appName.toLower());
    bool success = executeCommand(command, true);
    emit integrationChanged(FirewallRule, success);
    return success;
    #endif
}

bool SystemIntegrator::isFirewallRuleActive() const
{
    #ifdef Q_OS_WIN
    QString command = QString("netsh advfirewall firewall show rule name=\"%1\"").arg(appName);
    QProcess process;
    process.start("cmd", QStringList() << "/c" << command);
    process.waitForFinished();
    return process.exitCode() == 0;
    #else
    QString command = QString("ufw status | grep %1").arg(appName.toLower());
    QProcess process;
    process.start("bash", QStringList() << "-c" << command);
    process.waitForFinished();
    return process.exitCode() == 0;
    #endif
}

QString SystemIntegrator::getAppPath() const
{
    return appPath;
}

QString SystemIntegrator::getAppName() const
{
    return appName;
}

QString SystemIntegrator::getDesktopPath() const
{
    return desktopPath;
}

QString SystemIntegrator::getStartMenuPath() const
{
    return startMenuPath;
}

bool SystemIntegrator::isAdministrator() const
{
    #ifdef Q_OS_WIN
    BOOL isAdmin = FALSE;
    PSID adminGroup = NULL;
    SID_IDENTIFIER_AUTHORITY ntAuthority = SECURITY_NT_AUTHORITY;

    if (AllocateAndInitializeSid(&ntAuthority, 2, SECURITY_BUILTIN_DOMAIN_RID,
                                DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &adminGroup)) {
        if (!CheckTokenMembership(NULL, adminGroup, &isAdmin)) {
            isAdmin = FALSE;
        }
        FreeSid(adminGroup);
    }
    return isAdmin;
    #else
    return getuid() == 0;
    #endif
}

bool SystemIntegrator::runAsAdministrator(const QString &command)
{
    #ifdef Q_OS_WIN
    if (isAdministrator()) {
        return executeCommand(command, false);
    }

    SHELLEXECUTEINFO sei = { sizeof(sei) };
    sei.lpVerb = "runas";
    sei.lpFile = "cmd.exe";
    sei.lpParameters = QString("/c " + command).toStdWString().c_str();
    sei.hwnd = NULL;
    sei.nShow = SW_NORMAL;

    return ShellExecuteEx(&sei);
    #else
    QString cmd = "pkexec " + command;
    return executeCommand(cmd, false);
    #endif
}

#ifdef Q_OS_WIN
bool SystemIntegrator::setRegistryValue(const QString &key, const QString &valueName, const QString &value)
{
    HKEY hKey;
    QString fullKey = key;
    fullKey.replace("HKEY_CURRENT_USER", "HKCU");
    fullKey.replace("HKEY_CLASSES_ROOT", "HKCR");

    LONG result = RegOpenKeyEx(HKEY_CURRENT_USER, fullKey.mid(5).toStdWString().c_str(),
                              0, KEY_SET_VALUE, &hKey);
    if (result != ERROR_SUCCESS) {
        return false;
    }

    result = RegSetValueEx(hKey, valueName.toStdWString().c_str(), 0, REG_SZ,
                          (BYTE*)value.toStdWString().c_str(),
                          (value.length() + 1) * sizeof(wchar_t));

    RegCloseKey(hKey);
    return result == ERROR_SUCCESS;
}

QString SystemIntegrator::getRegistryValue(const QString &key, const QString &valueName) const
{
    HKEY hKey;
    QString fullKey = key;
    fullKey.replace("HKEY_CURRENT_USER", "HKCU");

    LONG result = RegOpenKeyEx(HKEY_CURRENT_USER, fullKey.mid(5).toStdWString().c_str(),
                              0, KEY_QUERY_VALUE, &hKey);
    if (result != ERROR_SUCCESS) {
        return QString();
    }

    DWORD type;
    DWORD size = 0;
    result = RegQueryValueEx(hKey, valueName.toStdWString().c_str(), NULL, &type, NULL, &size);
    if (result != ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return QString();
    }

    QByteArray data(size, 0);
    result = RegQueryValueEx(hKey, valueName.toStdWString().c_str(), NULL, &type,
                            (BYTE*)data.data(), &size);

    RegCloseKey(hKey);

    if (result == ERROR_SUCCESS && type == REG_SZ) {
        return QString::fromWCharArray((const wchar_t*)data.data());
    }

    return QString();
}

bool SystemIntegrator::deleteRegistryValue(const QString &key, const QString &valueName)
{
    HKEY hKey;
    QString fullKey = key;
    fullKey.replace("HKEY_CURRENT_USER", "HKCU");

    LONG result = RegOpenKeyEx(HKEY_CURRENT_USER, fullKey.mid(5).toStdWString().c_str(),
                              0, KEY_SET_VALUE, &hKey);
    if (result != ERROR_SUCCESS) {
        return false;
    }

    result = RegDeleteValue(hKey, valueName.toStdWString().c_str());
    RegCloseKey(hKey);
    return result == ERROR_SUCCESS;
}

bool SystemIntegrator::createShortcut(const QString &shortcutPath, const QString &targetPath,
                                    const QString &arguments, const QString &description)
{
    HRESULT hres;
    IShellLink* psl;

    hres = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLink, (LPVOID*)&psl);
    if (SUCCEEDED(hres)) {
        psl->SetPath(targetPath.toStdWString().c_str());
        if (!arguments.isEmpty()) {
            psl->SetArguments(arguments.toStdWString().c_str());
        }
        if (!description.isEmpty()) {
            psl->SetDescription(description.toStdWString().c_str());
        }

        IPersistFile* ppf;
        hres = psl->QueryInterface(IID_IPersistFile, (LPVOID*)&ppf);
        if (SUCCEEDED(hres)) {
            hres = ppf->Save(shortcutPath.toStdWString().c_str(), TRUE);
            ppf->Release();
        }
        psl->Release();
    }

    return SUCCEEDED(hres);
}

bool SystemIntegrator::deleteShortcut(const QString &shortcutPath)
{
    return QFile::remove(shortcutPath);
}
#endif

bool SystemIntegrator::executeCommand(const QString &command, bool asAdmin)
{
    QProcess process;
    #ifdef Q_OS_WIN
    if (asAdmin && !isAdministrator()) {
        return runAsAdministrator(command);
    }
    process.start("cmd", QStringList() << "/c" << command);
    #else
    // Linux implementation
    if (asAdmin) {
        // Use sudo for Linux
        process.start("sudo", QStringList() << "-c" << command);
    } else {
        process.start("sh", QStringList() << "-c" << command);
    }
    #endif
    
    process.waitForFinished(30000); // 30 second timeout
    return process.exitCode() == 0;
}

QString SystemIntegrator::getShortcutName() const
{
    return appName + ".lnk";
}

QString SystemIntegrator::getDesktopShortcutPath() const
{
    return desktopPath + "/" + getShortcutName();
}

QString SystemIntegrator::getStartMenuShortcutPath() const
{
    return startMenuPath + "/" + getShortcutName();
}