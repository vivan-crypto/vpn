#include "BinaryManager.h"
#include "Logger.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QProcess>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QSettings>
#include <QUrl>

BinaryManager::BinaryManager(const QString &installPath, QObject *parent)
    : QObject(parent), networkManager(new QNetworkAccessManager(this)), m_installPath(installPath)
{
    QDir dir(m_installPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

#ifdef Q_OS_WIN
    m_singBoxPath = m_installPath + "/bin/sing-box.exe";
    m_dpiPath = m_installPath + "/bin/goodbyedpi.exe";
#else
    m_singBoxPath = m_installPath + "/bin/sing-box";
    m_dpiPath = m_installPath + "/bin/goodbyedpi";
#endif

    // load auto update setting
    QSettings settings;
    m_autoUpdate = settings.value("autoUpdateBinaries", true).toBool();

    connect(networkManager, &QNetworkAccessManager::finished,
            this, &BinaryManager::onDownloadFinished);
}

BinaryManager::~BinaryManager()
{
}

bool BinaryManager::isAutoUpdateEnabled() const
{
    return m_autoUpdate;
}

void BinaryManager::setAutoUpdateEnabled(bool enabled)
{
    m_autoUpdate = enabled;
    QSettings settings;
    settings.setValue("autoUpdateBinaries", enabled);
}

bool BinaryManager::ensureBinaries()
{
    bool ok = true;
    if (!QFile::exists(m_singBoxPath)) {
        Logger::info("sing-box not found, downloading...");
        ok = false; // will be signalled later
    }
    if (!QFile::exists(m_dpiPath)) {
        Logger::info("GoodbyeDPI not found, downloading...");
        ok = false;
    }

    // if anything missing or auto-update enabled, trigger a check
    if (!ok || m_autoUpdate) {
        checkForUpdates();
    }
    return ok;
}

void BinaryManager::checkForUpdates()
{
    // Query GitHub API for latest releases of sing-box
    QNetworkRequest req1(QUrl("https://api.github.com/repos/SagerNet/sing-box/releases/latest"));
    req1.setHeader(QNetworkRequest::UserAgentHeader, "VPNBypass/1.0");
    m_isJsonRequest = true;
    networkManager->get(req1);

    // Also query for goodbyedpi
    QNetworkRequest req2(QUrl("https://api.github.com/repos/ValdikSS/GoodbyeDPI/releases/latest"));
    req2.setHeader(QNetworkRequest::UserAgentHeader, "VPNBypass/1.0");
    networkManager->get(req2);
}

void BinaryManager::onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    emit updateProgress(m_currentBinary, bytesReceived, bytesTotal);
}

void BinaryManager::downloadBinary(const QString &url, const QString &destFile, const QString &name)
{
    m_currentBinary = name;
    m_currentDest = destFile;

    QNetworkRequest req{QUrl(url)};
    req.setHeader(QNetworkRequest::UserAgentHeader, "VPNBypass/1.0");
    QNetworkReply *reply = networkManager->get(req);
    connect(reply, &QNetworkReply::downloadProgress, this, &BinaryManager::onDownloadProgress);
}

bool BinaryManager::extractArchive(const QString &archive, const QString &destination)
{
    QDir dir(destination);
    if (!dir.exists()) dir.mkpath(".");

#ifdef Q_OS_WIN
    // use powershell Expand-Archive
    QStringList args;
    args << "-Command" << QString("Expand-Archive -Force -LiteralPath '%1' -DestinationPath '%2'")
                     .arg(archive, destination);
    QProcess proc;
    proc.start("powershell", args);
    proc.waitForFinished();
    return proc.exitCode() == 0;
#else
    // assume unzip available
    QProcess proc;
    proc.start("unzip", QStringList() << "-o" << archive << "-d" << destination);
    proc.waitForFinished();
    return proc.exitCode() == 0;
#endif
}

void BinaryManager::onDownloadFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply)
        return;

    if (reply->error() != QNetworkReply::NoError) {
        if (m_isJsonRequest) {
            Logger::error("Failed to fetch release metadata: " + reply->errorString());
        } else {
            emit updateCompleted(m_currentBinary, false, reply->errorString());
        }
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    if (m_isJsonRequest) {
        // parse release info and kick off downloads
        parseReleaseJson(data);
        m_isJsonRequest = false;
        reply->deleteLater();
        return;
    }

    QFile file(m_currentDest);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(data);
        file.close();

        // if we downloaded a zip (goodbyedpi on windows), extract
        if (m_currentDest.endsWith(".zip", Qt::CaseInsensitive)) {
            QString outDir = QDir(m_installPath).filePath("bin");
            bool ok = extractArchive(m_currentDest, outDir);
            if (ok) {
                // update path to extracted exe
#ifdef Q_OS_WIN
                m_dpiPath = QDir(outDir).filePath("goodbyedpi.exe");
#else
                m_dpiPath = QDir(outDir).filePath("goodbyedpi");
#endif
                emit updateCompleted(m_currentBinary, true, "Downloaded and extracted");
            } else {
                emit updateCompleted(m_currentBinary, false, "Extraction failed");
            }
            QFile::remove(m_currentDest);
        } else {
#ifdef Q_OS_UNIX
            file.setPermissions(QFile::ExeOwner | QFile::ReadOwner | QFile::WriteOwner);
#endif
            emit updateCompleted(m_currentBinary, true, "Downloaded");
        }
    } else {
        emit updateCompleted(m_currentBinary, false, "Failed to write file");
    }

    reply->deleteLater();
}

void BinaryManager::parseReleaseJson(const QByteArray &data)
{
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        Logger::error("Invalid release JSON");
        return;
    }
    QJsonObject obj = doc.object();
    QJsonArray assets = obj["assets"].toArray();
    for (const QJsonValue &val : assets) {
        QJsonObject asset = val.toObject();
        QString name = asset["name"].toString();
        QString url = asset["browser_download_url"].toString();

        if (name.contains("sing-box") && !name.contains(".zip")) {
            // choose appropriate binary by OS
#ifdef Q_OS_WIN
            if (name.endsWith("windows-amd64.exe")) {
                downloadBinary(url, m_singBoxPath, "sing-box");
            }
#else
            if (name.contains("linux")) {
                downloadBinary(url, m_singBoxPath, "sing-box");
            }
#endif
        }
        if (name.contains("goodbyedpi")) {
#ifdef Q_OS_WIN
            if (name.endsWith("-windows.zip")) {
                QString tmp = QDir(m_installPath).filePath("goodbyedpi.zip");
                downloadBinary(url, tmp, "goodbyedpi");
            }
#else
            if (name.endsWith(".tar.gz")) {
                QString tmp = QDir(m_installPath).filePath("goodbyedpi.tar.gz");
                downloadBinary(url, tmp, "goodbyedpi");
            }
#endif
        }
    }
}
