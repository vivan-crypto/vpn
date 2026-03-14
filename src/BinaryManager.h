#ifndef BINARYMANAGER_H
#define BINARYMANAGER_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>

class BinaryManager : public QObject
{
    Q_OBJECT

public:
    explicit BinaryManager(const QString &installPath, QObject *parent = nullptr);
    ~BinaryManager();

    // Ensure both binaries exist; download if missing or outdated
    bool ensureBinaries();

    // Force check for latest releases and download updates if available
    void checkForUpdates();

    // Auto-update control
    bool isAutoUpdateEnabled() const;
    void setAutoUpdateEnabled(bool enabled);

    // Accessors
    QString singBoxPath() const { return m_singBoxPath; }
    QString dpiPath() const { return m_dpiPath; }

signals:
    void updateProgress(const QString &binary, qint64 received, qint64 total);
    void updateCompleted(const QString &binary, bool success, const QString &message);
    void allUpdatesFinished();

private slots:
    void onDownloadFinished();
    void onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);

private:
    void downloadBinary(const QString &url, const QString &destFile, const QString &name);
    void parseReleaseJson(const QByteArray &data);
    bool extractArchive(const QString &archive, const QString &destination);

    QNetworkAccessManager *networkManager;
    QString m_installPath;
    QString m_singBoxPath;
    QString m_dpiPath;

    // Temporary storage for current download
    QString m_currentBinary;
    QString m_currentDest;
    bool m_isJsonRequest = false; // whether current reply is release metadata

    bool m_autoUpdate = false;
};

#endif // BINARYMANAGER_H