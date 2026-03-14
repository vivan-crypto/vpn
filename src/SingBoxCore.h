#pragma once

#include <QString>
#include <QProcess>
#include <QJsonObject>
#include <QObject>
#include <memory>

/**
 * @class SingBoxCore
 * @brief Manages sing-box proxy engine process
 * 
 * Responsibilities:
 * - Download sing-box binary from GitHub releases
 * - Create and manage sing-box configuration
 * - Start/stop/monitor the sing-box process
 * - Capture stdout/stderr and relay to logging system
 * - Provide status information
 * - Handle process errors and crashes
 */
class SingBoxCore : public QObject
{
    Q_OBJECT

public:
    enum Status
    {
        Stopped,
        Running,
        Starting,
        Stopping,
        Error
    };

    explicit SingBoxCore(const QString &configPath, QObject *parent = nullptr);
    ~SingBoxCore();

    /**
     * @brief Start sing-box process
     * @return true if start requested successfully
     */
    bool start(const QString &configJson);

    /**
     * @brief Stop sing-box process gracefully
     */
    void stop();

    /**
     * @brief Kill sing-box process immediately
     */
    void kill();

    /**
     * @brief Check if sing-box is running
     */
    bool isRunning() const { return status == Running; }

    /**
     * @brief Get current status
     */
    Status getStatus() const { return status; }

    /**
     * @brief Get process ID
     */
    qint64 getPID() const;

    /**
     * @brief Get last error message
     */
    QString getLastError() const { return lastError; }

    /**
     * @brief Download sing-box binary
     * @param targetPath Where to save the binary
     * @return true if download started successfully
     */
    static bool downloadBinary(const QString &targetPath);

    /**
     * @brief Check if sing-box binary exists
     */
    static bool binaryExists(const QString &binaryPath);

    /**
     * @brief Get recommended download URL
     */
    static QString getDownloadUrl();

signals:
    /**
     * @brief Emitted when status changes
     */
    void statusChanged(Status newStatus);

    /**
     * @brief Emitted when stdout line is received
     */
    void logOutput(const QString &line);

    /**
     * @brief Emitted when stderr line is received
     */
    void logError(const QString &line);

    /**
     * @brief Emitted when process crashes or exits
     */
    void crashed(int exitCode, QProcess::ExitStatus exitStatus);

private slots:
    void onProcessOutput();
    void onProcessError();
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);

private:
    void setStatus(Status newStatus);

    QString configPath;
    QString singBoxBinaryPath;
    std::unique_ptr<QProcess> process;
    Status status = Stopped;
    QString lastError;
};
