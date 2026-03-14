#ifndef BINARYDOWNLOADER_H
#define BINARYDOWNLOADER_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <memory>

class BinaryDownloader : public QObject
{
    Q_OBJECT

public:
    enum BinaryType {
        SingBox,
        GoodbyeDPI
    };

    explicit BinaryDownloader(QObject *parent = nullptr);
    ~BinaryDownloader();

    // Download operations
    void downloadBinary(BinaryType type, const QString &version = QString());
    void cancelDownload();

    // Version management
    QString getLatestVersion(BinaryType type) const;
    QString getCurrentVersion(BinaryType type) const;
    bool isBinaryAvailable(BinaryType type) const;

    // Paths
    QString getBinaryPath(BinaryType type) const;
    QString getBinaryDir() const;

    bool isDownloading() const { return downloading; }
    int getDownloadProgress() const { return progress; }

signals:
    void downloadStarted(const QString &binaryName);
    void downloadProgress(const QString &binaryName, qint64 bytesReceived, qint64 bytesTotal);
    void downloadCompleted(const QString &binaryName, bool success);
    void downloadError(const QString &binaryName, const QString &error);

private slots:
    void onNetworkReply(QNetworkReply *reply);
    void onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void onReadyRead();

private:
    void startDownload(const QUrl &url, const QString &fileName);
    void finishDownload(bool success, const QString &error = QString());
    QString getBinaryName(BinaryType type) const;
    QString getDownloadUrl(BinaryType type, const QString &version) const;
    QString getVersionUrl(BinaryType type) const;
    bool verifyBinary(const QString &filePath) const;

    QNetworkAccessManager *networkManager;
    std::unique_ptr<QFile> downloadFile;
    std::unique_ptr<QNetworkReply> currentReply;

    BinaryType currentType;
    QString currentFileName;
    bool downloading;
    int progress;

    QString binaryDir;
};

#endif // BINARYDOWNLOADER_H