#include "UpdateManager.h"

#include <QNetworkRequest>
#include <QUrl>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QStandardPaths>
#include <QDir>
#include <QSettings>
#include <QDebug>
#include <QProcess>
#include <QCoreApplication>

UpdateManager::UpdateManager(QObject *parent)
    : QObject(parent), updateAvailable(false), currentDownloadPercent(0)
{
    networkManager = new QNetworkAccessManager(this);
    autoCheckTimer = new QTimer(this);

    connect(networkManager, &QNetworkAccessManager::finished, this, &UpdateManager::onNetworkReply);
    connect(autoCheckTimer, &QTimer::timeout, this, &UpdateManager::onCheckTimerTimeout);

    QSettings settings("VPNBypass", "VPNBypass");
    autoUpdate = settings.value("autoUpdate", true).toBool();

    startAutoCheckTimer();
}

UpdateManager::~UpdateManager()
{
}

void UpdateManager::checkForUpdates()
{
    emit updateCheckStarted();

    QNetworkRequest request{QUrl(GITHUB_API)};
    request.setHeader(QNetworkRequest::UserAgentHeader, "VPNBypass/1.0");

    networkManager->get(request);
}

void UpdateManager::downloadUpdate(const UpdateInfo &info)
{
    latestUpdate = info;
    emit downloadStarted();

    QNetworkRequest request(QUrl(info.releaseUrl));
    request.setHeader(QNetworkRequest::UserAgentHeader, "VPNBypass/1.0");

    QNetworkReply *reply = networkManager->get(request);
    connect(reply, QOverload<qint64, qint64>::of(&QNetworkReply::downloadProgress),
            this, &UpdateManager::onDownloadProgress);
}

void UpdateManager::installUpdate()
{
    if (downloadedUpdatePath.isEmpty()) {
        emit installationError("No update downloaded");
        return;
    }

    emit installationStarted();

#ifdef Q_OS_WIN
    // On Windows, run the installer
    QString installerPath = downloadedUpdatePath;
    if (!QProcess::startDetached(installerPath)) {
        emit installationError("Failed to start installer");
        return;
    }
    // Exit current application to allow installer to proceed
    QCoreApplication::quit();
#else
    // On Linux, extract and replace binary
    QString appPath = QCoreApplication::applicationFilePath();
    QString backupPath = appPath + ".backup";

    // Create backup
    if (!QFile::copy(appPath, backupPath)) {
        emit installationError("Failed to create backup");
        return;
    }

    // Replace binary
    if (!QFile::copy(downloadedUpdatePath, appPath)) {
        emit installationError("Failed to replace binary");
        // Restore backup
        QFile::copy(backupPath, appPath);
        return;
    }

    emit installationCompleted();
    // Restart application
    QCoreApplication::quit();
#endif
}

void UpdateManager::setAutoUpdateEnabled(bool enabled)
{
    autoUpdate = enabled;
    QSettings settings("VPNBypass", "VPNBypass");
    settings.setValue("autoUpdate", enabled);
    settings.sync();

    if (enabled) {
        startAutoCheckTimer();
    } else {
        autoCheckTimer->stop();
    }
}

void UpdateManager::onCheckTimerTimeout()
{
    // Check for updates daily
    checkForUpdates();
}

void UpdateManager::onNetworkReply(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        emit updateCheckError(reply->errorString());
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();

    parseGitHubRelease(data);
}

void UpdateManager::onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (bytesTotal > 0) {
        currentDownloadPercent = (bytesReceived * 100) / bytesTotal;
        emit downloadProgress(currentDownloadPercent);
    }
}

void UpdateManager::parseGitHubRelease(const QByteArray &data)
{
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        emit updateCheckError("Invalid JSON response");
        return;
    }

    QJsonObject release = doc.object();
    QString tagName = release["tag_name"].toString();
    QString currentVersion = getCurrentVersion();

    if (compareVersions(tagName, currentVersion)) {
        UpdateInfo info;
        info.version = tagName;
        info.changelog = release["body"].toString();
        info.releaseDate = QDateTime::fromString(
            release["published_at"].toString(), Qt::ISODate);

        // Get download URL for this platform
#ifdef Q_OS_WIN
        QString assetName = "VPNBypass-win-x64.exe";
#elif defined(Q_OS_LINUX)
        QString assetName = "VPNBypass-linux-x64";
#elif defined(Q_OS_MAC)
        QString assetName = "VPNBypass-macos-x64.dmg";
#else
        assetName = "";
#endif

        QJsonArray assets = release["assets"].toArray();
        for (const QJsonValue &asset : assets) {
            if (asset.isObject() && asset.toObject()["name"].toString() == assetName) {
                info.releaseUrl = asset.toObject()["browser_download_url"].toString();
                info.downloadSize = asset.toObject()["size"].toInt();
                break;
            }
        }

        if (info.releaseUrl.isEmpty()) {
            emit updateCheckError("No suitable download found for this platform");
            return;
        }

        updateAvailable = true;
        latestUpdate = info;
        emit updateFound(info);
    } else {
        updateAvailable = false;
        emit noUpdateAvailable();
    }
}

void UpdateManager::startAutoCheckTimer()
{
    if (autoUpdate) {
        // Check for updates every 24 hours
        autoCheckTimer->start(24 * 60 * 60 * 1000);
        // Also check on startup
        checkForUpdates();
    }
}

QString UpdateManager::getCurrentVersion() const
{
    return "1.0.0"; // Should read from app version resource
}

bool UpdateManager::compareVersions(const QString &latest, const QString &current)
{
    // Parse semantic versions: v1.2.3 -> (1, 2, 3)
    auto parseVersion = [](const QString &v) -> std::tuple<int, int, int> {
        QString clean = v.startsWith('v') ? v.mid(1) : v;
        QStringList parts = clean.split('.');
        int major = parts.size() > 0 ? parts[0].toInt() : 0;
        int minor = parts.size() > 1 ? parts[1].toInt() : 0;
        int patch = parts.size() > 2 ? parts[2].toInt() : 0;
        return std::make_tuple(major, minor, patch);
    };

    auto [latestMajor, latestMinor, latestPatch] = parseVersion(latest);
    auto [currentMajor, currentMinor, currentPatch] = parseVersion(current);

    if (latestMajor > currentMajor) return true;
    if (latestMajor < currentMajor) return false;
    if (latestMinor > currentMinor) return true;
    if (latestMinor < currentMinor) return false;
    if (latestPatch > currentPatch) return true;
    return false;
}
