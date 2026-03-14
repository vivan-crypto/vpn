#include "SingBoxCore.h"
#include "Logger.h"

#include <QFile>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonArray>

SingBoxCore::SingBoxCore(const QString &configPath, QObject *parent)
    : QObject(parent), configPath(configPath)
{
    // Determine sing-box binary path
    #ifdef Q_OS_WIN
    singBoxBinaryPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/bin/sing-box.exe";
    #else
    singBoxBinaryPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/bin/sing-box";
    #endif
}

SingBoxCore::~SingBoxCore()
{
    if (process && process->state() == QProcess::Running) {
        process->kill();
        process->waitForFinished(3000);
    }
}

bool SingBoxCore::start(const QString &configJson)
{
    if (status == Running) {
        Logger::warn("sing-box already running");
        return false;
    }

    // Check if binary exists
    if (!QFile::exists(singBoxBinaryPath)) {
        lastError = "sing-box binary not found at: " + singBoxBinaryPath;
        Logger::error(lastError);
        setStatus(Error);
        return false;
    }

    // Create process if not exists
    if (!process) {
        process = std::make_unique<QProcess>();

        // Connect signals
        connect(process.get(), &QProcess::readyReadStandardOutput,
                this, &SingBoxCore::onProcessOutput);
        connect(process.get(), &QProcess::readyReadStandardError,
                this, &SingBoxCore::onProcessError);
        connect(process.get(), QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), 
                this, &SingBoxCore::onProcessFinished);
    }

    // Write config to file
    QString tempConfigPath = configPath;
    QFile configFile(tempConfigPath);
    if (!configFile.open(QIODevice::WriteOnly)) {
        lastError = "Failed to write config file";
        Logger::error(lastError);
        setStatus(Error);
        return false;
    }
    configFile.write(configJson.toUtf8());
    configFile.close();

    // Start sing-box
    QStringList arguments;
    arguments << "run" << "-c" << tempConfigPath;

    setStatus(Starting);
    Logger::info("Starting sing-box: " + singBoxBinaryPath);

    process->start(singBoxBinaryPath, arguments);

    if (!process->waitForStarted(5000)) {
        lastError = "Failed to start sing-box process";
        Logger::error(lastError);
        setStatus(Error);
        return false;
    }

    setStatus(Running);
    Logger::info("sing-box started successfully (PID: " + QString::number(process->processId()) + ")");
    return true;
}

void SingBoxCore::stop()
{
    if (status != Running && status != Error) {
        return;
    }

    if (!process || process->state() != QProcess::Running) {
        setStatus(Stopped);
        Logger::info("sing-box stopped");
        return;
    }

    setStatus(Stopping);
    Logger::info("Stopping sing-box gracefully...");

    process->terminate();
    if (!process->waitForFinished(3000)) {
        Logger::warn("sing-box did not stop gracefully, killing...");
        process->kill();
        process->waitForFinished(1000);
    }
}

void SingBoxCore::kill()
{
    if (!process || process->state() != QProcess::Running) {
        return;
    }

    Logger::warn("Killing sing-box process...");
    process->kill();
    process->waitForFinished(1000);
    setStatus(Stopped);
}

qint64 SingBoxCore::getPID() const
{
    if (process) {
        return process->processId();
    }
    return -1;
}

bool SingBoxCore::downloadBinary(const QString &targetPath)
{
    // TODO: Implement actual download from GitHub
    Logger::info("TODO: Download sing-box binary to: " + targetPath);
    return false;
}

bool SingBoxCore::binaryExists(const QString &binaryPath)
{
    return QFile::exists(binaryPath);
}

QString SingBoxCore::getDownloadUrl()
{
    #ifdef Q_OS_WIN
    return "https://github.com/SagerNet/sing-box/releases/download/v1.8.0/sing-box-1.8.0-windows-amd64.zip";
    #else
    return "https://github.com/SagerNet/sing-box/releases/download/v1.8.0/sing-box-1.8.0-linux-amd64.tar.gz";
    #endif
}

void SingBoxCore::setStatus(Status newStatus)
{
    if (status != newStatus) {
        status = newStatus;
        emit statusChanged(newStatus);
    }
}

void SingBoxCore::onProcessOutput()
{
    if (!process) return;

    while (process->canReadLine()) {
        QString line = QString::fromUtf8(process->readLine()).trimmed();
        if (!line.isEmpty()) {
            Logger::info("[sing-box] " + line);
            emit logOutput(line);
        }
    }
}

void SingBoxCore::onProcessError()
{
    if (!process) return;

    while (process->canReadLine()) {
        QString line = QString::fromUtf8(process->readLine()).trimmed();
        if (!line.isEmpty()) {
            Logger::warn("[sing-box ERROR] " + line);
            emit logError(line);
        }
    }
}

void SingBoxCore::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    setStatus(Stopped);

    if (exitStatus == QProcess::CrashExit) {
        Logger::error("sing-box crashed with exit code: " + QString::number(exitCode));
    } else {
        Logger::info("sing-box exited with code: " + QString::number(exitCode));
    }

    emit crashed(exitCode, exitStatus);
}
