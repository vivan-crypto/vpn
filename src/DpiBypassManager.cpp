#include "DpiBypassManager.h"
#include "Logger.h"

#include <QFile>
#include <QStandardPaths>

DpiBypassManager::DpiBypassManager(const QString &configPath, QObject *parent)
    : QObject(parent), configPath(configPath)
{
    // Determine GoodbyeDPI binary path
    #ifdef Q_OS_WIN
    goodbyeDpiBinaryPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/bin/goodbyedpi.exe";
    #else
    goodbyeDpiBinaryPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/bin/goodbyedpi";
    #endif
}

DpiBypassManager::~DpiBypassManager()
{
    if (process && process->state() == QProcess::Running) {
        process->kill();
        process->waitForFinished(3000);
    }
}

bool DpiBypassManager::start(Preset preset, const QString &customArgs)
{
    if (status == Running) {
        Logger::warn("GoodbyeDPI already running");
        return false;
    }

    // Check if binary exists
    if (!QFile::exists(goodbyeDpiBinaryPath)) {
        lastError = "GoodbyeDPI binary not found at: " + goodbyeDpiBinaryPath;
        Logger::error(lastError);
        setStatus(Error);
        return false;
    }

    // Create process if not exists
    if (!process) {
        process = std::make_unique<QProcess>();

        // Connect signals
        connect(process.get(), &QProcess::readyReadStandardOutput, 
                this, &DpiBypassManager::onProcessOutput);
        connect(process.get(), &QProcess::readyReadStandardError, 
                this, &DpiBypassManager::onProcessError);
        connect(process.get(), QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), 
                this, &DpiBypassManager::onProcessFinished);
    }

    // Get arguments based on preset
    QString args;
    if (preset == Custom) {
        args = customArgs;
    } else {
        args = getPresetArgs(preset);
    }

    // Build command line
    QStringList arguments = args.split(" ", Qt::SkipEmptyParts);

    setStatus(Starting);
    Logger::dpiBypass("Starting GoodbyeDPI: " + goodbyeDpiBinaryPath + " " + args);

    process->start(goodbyeDpiBinaryPath, arguments);

    if (!process->waitForStarted(5000)) {
        lastError = "Failed to start GoodbyeDPI process";
        Logger::error(lastError);
        setStatus(Error);
        return false;
    }

    setStatus(Running);
    Logger::dpiBypass("GoodbyeDPI started successfully (PID: " + QString::number(process->processId()) + ")");
    return true;
}

void DpiBypassManager::stop()
{
    if (status != Running && status != Error) {
        return;
    }

    if (!process || process->state() != QProcess::Running) {
        setStatus(Stopped);
        Logger::dpiBypass("GoodbyeDPI stopped");
        return;
    }

    setStatus(Stopping);
    Logger::dpiBypass("Stopping GoodbyeDPI...");

    process->terminate();
    if (!process->waitForFinished(3000)) {
        Logger::warn("GoodbyeDPI did not stop gracefully, killing...");
        process->kill();
        process->waitForFinished(1000);
    }
}

void DpiBypassManager::kill()
{
    if (!process || process->state() != QProcess::Running) {
        return;
    }

    Logger::warn("Killing GoodbyeDPI process...");
    process->kill();
    process->waitForFinished(1000);
    setStatus(Stopped);
}

qint64 DpiBypassManager::getPID() const
{
    if (process) {
        return process->processId();
    }
    return -1;
}

QString DpiBypassManager::getPresetArgs(Preset preset)
{
    switch (preset) {
    case RussiaRKN:
        return "-1 -e 1 --fake-sni --dns-addr 8.8.8.8 --blacklist russia-blacklist.txt";
    
    case General:
        return "-p -q -r -s -e 2 --dns-addr 1.1.1.1";
    
    case Maximum:
        return "--max-payload 1200 --wrong-seq -f 2";
    
    case Custom:
        return "";
    }
    return "";
}

bool DpiBypassManager::downloadBinary(const QString &targetPath)
{
    // TODO: Implement actual download from GitHub
    Logger::info("TODO: Download GoodbyeDPI binary to: " + targetPath);
    return false;
}

bool DpiBypassManager::binaryExists(const QString &binaryPath)
{
    return QFile::exists(binaryPath);
}

QString DpiBypassManager::getDownloadUrl()
{
    #ifdef Q_OS_WIN
    return "https://github.com/ValdikSS/GoodbyeDPI/releases/download/0.3.1/goodbyedpi-windows-x64-0.3.1.zip";
    #else
    return "https://github.com/ValdikSS/GoodbyeDPI/releases/download/0.3.1/goodbyedpi-linux-x64-0.3.1.tar.gz";
    #endif
}

void DpiBypassManager::setStatus(Status newStatus)
{
    if (status != newStatus) {
        status = newStatus;
        emit statusChanged(newStatus);
    }
}

void DpiBypassManager::onProcessOutput()
{
    if (!process) return;

    while (process->canReadLine()) {
        QString line = QString::fromUtf8(process->readLine()).trimmed();
        if (!line.isEmpty()) {
            Logger::dpiBypass(line);
            emit logOutput(line);
        }
    }
}

void DpiBypassManager::onProcessError()
{
    if (!process) return;

    while (process->canReadLine()) {
        QString line = QString::fromUtf8(process->readLine()).trimmed();
        if (!line.isEmpty()) {
            Logger::warn("[DPI ERROR] " + line);
            emit logError(line);
        }
    }
}

void DpiBypassManager::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    setStatus(Stopped);

    if (exitStatus == QProcess::CrashExit) {
        Logger::error("GoodbyeDPI crashed with exit code: " + QString::number(exitCode));
    } else {
        Logger::dpiBypass("GoodbyeDPI exited with code: " + QString::number(exitCode));
    }

    emit crashed(exitCode, exitStatus);
}
