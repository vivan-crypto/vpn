#ifndef UPDATEMANAGER_H
#define UPDATEMANAGER_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QDateTime>
#include <memory>

class UpdateManager : public QObject
{
    Q_OBJECT

public:
    struct UpdateInfo {
        QString version;
        QString releaseUrl;
        QString changelog;
        QDateTime releaseDate;
        bool isManadatory;
        qint64 downloadSize;
    };

    explicit UpdateManager(QObject *parent = nullptr);
    ~UpdateManager();

    // Check for application updates
    void checkForUpdates();

    // Download and install update
    void downloadUpdate(const UpdateInfo &info);
    void installUpdate();

    // Auto-update control
    bool isAutoUpdateEnabled() const { return autoUpdate; }
    void setAutoUpdateEnabled(bool enabled);

    UpdateInfo getLatestUpdate() const { return latestUpdate; }
    bool isUpdateAvailable() const { return updateAvailable; }
    int getDownloadProgress() const { return currentDownloadPercent; }

signals:
    void updateCheckStarted();
    void updateFound(const UpdateManager::UpdateInfo &info);
    void noUpdateAvailable();
    void updateCheckError(const QString &error);

    void downloadStarted();
    void downloadProgress(int percent);
    void downloadCompleted();
    void downloadError(const QString &error);

    void updateReadyToInstall();
    void installationStarted();
    void installationCompleted();
    void installationError(const QString &error);

private slots:
    void onCheckTimerTimeout();
    void onNetworkReply(QNetworkReply *reply);
    void onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);

private:
    void parseGitHubRelease(const QByteArray &data);
    void startAutoCheckTimer();
    QString getCurrentVersion() const;
    bool compareVersions(const QString &latest, const QString &current);

    QNetworkAccessManager *networkManager;
    QTimer *autoCheckTimer;
    QString downloadedUpdatePath;

    UpdateInfo latestUpdate;
    bool updateAvailable;
    bool autoUpdate;
    int currentDownloadPercent;

    // GitHub repository info
    const QString GITHUB_OWNER = "vivan-crypto";
    const QString GITHUB_REPO = "vpn";
    const QString GITHUB_API = "https://api.github.com/repos/vivan-crypto/vpn/releases/latest";
};

#endif // UPDATEMANAGER_H
