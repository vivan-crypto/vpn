#include "SystemIntegration.h"
#include "Logger.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#endif

bool SystemIntegration::registerAutoStart(bool enable)
{
#ifdef Q_OS_WIN
    HKEY hKey;
    LPCWSTR subKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    if (RegOpenKeyExW(HKEY_CURRENT_USER, subKey, 0, KEY_WRITE, &hKey) != ERROR_SUCCESS) {
        Logger::error("Failed to open registry key for autostart");
        return false;
    }

    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    std::wstring value(exePath);

    if (enable) {
        if (RegSetValueExW(hKey, L"VPNBypass", 0, REG_SZ,
                           (const BYTE*)value.c_str(),
                           (value.size()+1)*sizeof(wchar_t)) != ERROR_SUCCESS) {
            Logger::error("Failed to set autostart registry value");
            RegCloseKey(hKey);
            return false;
        }
    } else {
        RegDeleteValueW(hKey, L"VPNBypass");
    }
    RegCloseKey(hKey);
    return true;
#elif defined(Q_OS_LINUX)
    // create .desktop autostart file in ~/.config/autostart
    QString autostartDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + "/autostart";
    QDir dir(autostartDir);
    if (!dir.exists()) dir.mkpath(".");
    QString desktopFile = autostartDir + "/vpnbypass.desktop";
    if (enable) {
        QFile file(desktopFile);
        if (file.open(QIODevice::WriteOnly)) {
            QTextStream out(&file);
            out << "[Desktop Entry]\n";
            out << "Type=Application\n";
            out << "Exec=" << QCoreApplication::applicationFilePath() << "\n";
            out << "Hidden=false\n";
            out << "NoDisplay=false\n";
            out << "X-GNOME-Autostart-enabled=true\n";
            out << "Name=VPNBypass\n";
            file.close();
        }
    } else {
        dir.remove("vpnbypass.desktop");
    }
    return true;
#else
    Q_UNUSED(enable);
    return false;
#endif
}

bool SystemIntegration::registerProtocolHandler(bool enable)
{
#ifdef Q_OS_WIN
    // Register vpn:// protocol in registry
    HKEY hKey;
    wchar_t subKey[256];
    wcscpy(subKey, L"Software\\Classes\\vpn");
    if (enable) {
        if (RegCreateKeyExW(HKEY_CURRENT_USER, subKey, 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) != ERROR_SUCCESS) {
            Logger::error("Failed to create protocol registry key");
            return false;
        }
        RegSetValueExW(hKey, NULL, 0, REG_SZ, (const BYTE*)L"URL:VPN Bypass Protocol", sizeof(L"URL:VPN Bypass Protocol"));
        RegSetValueExW(hKey, L"URL Protocol", 0, REG_SZ, (const BYTE*)L"", sizeof(L""));
        RegCloseKey(hKey);

        wchar_t commandSub[512];
        swprintf(commandSub, 512, L"Software\\Classes\\vpn\\shell\\open\\command");
        if (RegCreateKeyExW(HKEY_CURRENT_USER, commandSub, 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
            wchar_t exePath[MAX_PATH];
            GetModuleFileNameW(NULL, exePath, MAX_PATH);
            wchar_t cmd[MAX_PATH+64];
            swprintf(cmd, MAX_PATH+64, L"\"%s\" \"%%1\"", exePath);
            RegSetValueExW(hKey, NULL, 0, REG_SZ, (const BYTE*)cmd, (wcslen(cmd)+1)*sizeof(wchar_t));
            RegCloseKey(hKey);
        }
    } else {
        SHDeleteKeyW(HKEY_CURRENT_USER, L"Software\\Classes\\vpn");
    }
    return true;
#elif defined(Q_OS_LINUX)
    // Create xdg mime and .desktop entry
    QString desktopDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + "/applications";
    QDir dir(desktopDir);
    if (!dir.exists()) dir.mkpath(".");
    QString desktopFile = desktopDir + "/vpnbypass.desktop";
    if (enable) {
        QFile file(desktopFile);
        if (file.open(QIODevice::WriteOnly)) {
            QTextStream out(&file);
            out << "[Desktop Entry]\n";
            out << "Name=VPN Bypass\n";
            out << "Exec=" << QCoreApplication::applicationFilePath() << " %u\n";
            out << "Type=Application\n";
            out << "MimeType=x-scheme-handler/vpn;\n";
            file.close();
            // update mime database
            QProcess::execute("xdg-mime", {"default", "vpnbypass.desktop", "x-scheme-handler/vpn"});
        }
    } else {
        dir.remove("vpnbypass.desktop");
        QProcess::execute("xdg-mime", {"default", "", "x-scheme-handler/vpn"});
    }
    return true;
#else
    Q_UNUSED(enable);
    return false;
#endif
}