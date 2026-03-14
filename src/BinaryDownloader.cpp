#include "BinaryDownloader.h"

#include <QStandardPaths>
#include <QCoreApplication>
#include <QJsonArray>
#include <QSysInfo>
#include <QDebug>
#include <QDir>

BinaryDownloader::BinaryDownloader(QObject *parent)
    : QObject(parent), downloading(false), progress(0)
{
    networkManager = new QNetworkAccessManager(this);

    // Set up binary directory
    binaryDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/bin";
    QDir dir(binaryDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    connect(networkManager, &QNetworkAccessManager::finished, this, &BinaryDownloader::onNetworkReply);
}

BinaryDownloader::~BinaryDownloader()
{
    cancelDownload();
}

void BinaryDownloader::downloadBinary(BinaryType type, const QString &version)
{
    if (downloading) {
        cancelDownload();
    }

    currentType = type;
    QString binaryName = getBinaryName(type);
    QString downloadUrl = getDownloadUrl(type, version);

    if (downloadUrl.isEmpty()) {
        emit downloadError(binaryName, "Unsupported platform or binary type");
        return;
    }

    startDownload(QUrl(downloadUrl), binaryName);
}

void BinaryDownloader::cancelDownload()
{
    if (currentReply) {
        currentReply->abort();
        currentReply.reset();
    }
    if (downloadFile && downloadFile->isOpen()) {
        downloadFile->close();
        downloadFile->remove();
        downloadFile.reset();
    }
    downloading = false;
    progress = 0;
}

void BinaryDownloader::startDownload(const QUrl &url, const QString &fileName)
{
    currentFileName = fileName;
    downloading = true;
    progress = 0;

    emit downloadStarted(fileName);

    // Create download file
    QString filePath = binaryDir + "/" + fileName;
    downloadFile = std::make_unique<QFile>(filePath);
    if (!downloadFile->open(QIODevice::WriteOnly)) {
        emit downloadError(fileName, "Cannot create download file: " + downloadFile->errorString());
        downloading = false;
        return;
    }

    // Start download
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    currentReply = std::unique_ptr<QNetworkReply>(networkManager->get(request));

    connect(currentReply.get(), &QNetworkReply::downloadProgress,
            this, &BinaryDownloader::onDownloadProgress);
    connect(currentReply.get(), &QNetworkReply::readyRead,
            this, &BinaryDownloader::onReadyRead);
}

void BinaryDownloader::onNetworkReply(QNetworkReply *reply)
{
    if (!downloading || reply != currentReply.get()) {
        return;
    }

    bool success = false;
    QString errorMsg;

    if (reply->error() == QNetworkReply::NoError) {
        // Finish writing file
        if (downloadFile && downloadFile->isOpen()) {
            downloadFile->write(reply->readAll());
            downloadFile->close();

            // Verify binary
            if (verifyBinary(downloadFile->fileName())) {
                success = true;
                // Make executable on Unix
                #ifdef Q_OS_UNIX
                QFile::setPermissions(downloadFile->fileName(),
                    QFile::permissions(downloadFile->fileName()) | QFile::ExeUser | QFile::ExeGroup | QFile::ExeOther);
                #endif
            } else {
                errorMsg = "Binary verification failed";
                downloadFile->remove();
            }
        } else {
            errorMsg = "Download file not available";
        }
    } else {
        errorMsg = reply->errorString();
        if (downloadFile) {
            downloadFile->remove();
        }
    }

    finishDownload(success, errorMsg);
}

void BinaryDownloader::onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (bytesTotal > 0) {
        progress = static_cast<int>((bytesReceived * 100) / bytesTotal);
        emit downloadProgress(currentFileName, bytesReceived, bytesTotal);
    }
}

void BinaryDownloader::onReadyRead()
{
    if (downloadFile && downloadFile->isOpen()) {
        downloadFile->write(currentReply->readAll());
    }
}

void BinaryDownloader::finishDownload(bool success, const QString &error)
{
    downloading = false;
    downloadFile.reset();
    currentReply.reset();

    if (success) {
        emit downloadCompleted(currentFileName, true);
    } else {
        emit downloadError(currentFileName, error);
    }
}

QString BinaryDownloader::getBinaryName(BinaryType type) const
{
    #ifdef Q_OS_WIN
    return (type == SingBox) ? "sing-box.exe" : "goodbyedpi.exe";
    #else
    return (type == SingBox) ? "sing-box" : "goodbyedpi";
    #endif
}

QString BinaryDownloader::getDownloadUrl(BinaryType type, const QString &version) const
{
    QString platform;
    QString arch = QSysInfo::currentCpuArchitecture().toLower();

    #ifdef Q_OS_WIN
    platform = "windows";
    #elif defined(Q_OS_LINUX)
    platform = "linux";
    #elif defined(Q_OS_MACOS)
    platform = "darwin";
    #else
    return QString(); // Unsupported platform
    #endif

    if (type == SingBox) {
        // GitHub releases for sing-box
        QString ver = version.isEmpty() ? "latest" : version;
        QString assetName = QString("sing-box-%1-%2").arg(ver, platform);
        if (arch.contains("64")) {
            assetName += "-amd64";
        } else if (arch.contains("arm")) {
            assetName += "-arm64";
        }

        #ifdef Q_OS_WIN
        assetName += ".zip";
        #else
        assetName += ".tar.gz";
        #endif

        return QString("https://github.com/SagerNet/sing-box/releases/%1/download/%2")
               .arg(ver == "latest" ? "latest" : "download/" + ver, assetName);

    } else if (type == GoodbyeDPI) {
        // GitHub releases for GoodbyeDPI
        QString ver = version.isEmpty() ? "latest" : version;
        QString assetName = QString("goodbyedpi-%1-%2").arg(platform, arch);

        #ifdef Q_OS_WIN
        assetName += ".exe";
        #endif

        return QString("https://github.com/ValdikSS/GoodbyeDPI/releases/%1/download/%2")
               .arg(ver == "latest" ? "latest" : "download/" + ver, assetName);
    }

    return QString();
}

QString BinaryDownloader::getVersionUrl(BinaryType type) const
{
    if (type == SingBox) {
        return "https://api.github.com/repos/SagerNet/sing-box/releases/latest";
    } else if (type == GoodbyeDPI) {
        return "https://api.github.com/repos/ValdikSS/GoodbyeDPI/releases/latest";
    }
    return QString();
}

bool BinaryDownloader::verifyBinary(const QString &filePath) const
{
    QFile file(filePath);
    if (!file.exists() || file.size() == 0) {
        return false;
    }

    // Basic verification - check if file is not empty and has reasonable size
    return file.size() > 1000; // At least 1KB
}

QString BinaryDownloader::getBinaryPath(BinaryType type) const
{
    return binaryDir + "/" + getBinaryName(type);
}

QString BinaryDownloader::getBinaryDir() const
{
    return binaryDir;
}

bool BinaryDownloader::isBinaryAvailable(BinaryType type) const
{
    QString path = getBinaryPath(type);
    return QFile::exists(path) && verifyBinary(path);
}

QString BinaryDownloader::getLatestVersion(BinaryType type) const
{
    // This would require an API call - for now return empty
    // In production, implement version checking
    return QString();
}

QString BinaryDownloader::getCurrentVersion(BinaryType type) const
{
    // Check version file
    QString versionFile = binaryDir + "/" + getBinaryName(type) + ".version";
    QFile file(versionFile);
    if (file.open(QIODevice::ReadOnly)) {
        return QString::fromUtf8(file.readAll()).trimmed();
    }
    return QString();
}