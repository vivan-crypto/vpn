#pragma once

#include <QString>
#include <QProcess>
#include <QObject>
#include <memory>

/**
 * @class DpiBypassManager
 * @brief Manages GoodbyeDPI anti-censorship tool
 * 
 * Responsibilities:
 * - Download GoodbyeDPI binary from GitHub releases
 * - Manage DPI bypass presets
 * - Start/stop GoodbyeDPI process
 * - Capture and relay logs
 * - Coordinate with VPN startup
 */
class DpiBypassManager : public QObject
{
    Q_OBJECT

public:
    enum Preset
    {
        RussiaRKN,
        General,
        Maximum,
        Custom
    };

    enum Status
    {
        Stopped,
        Running,
        Starting,
        Stopping,
        Error
    };

    explicit DpiBypassManager(const QString &configPath, QObject *parent = nullptr);
    ~DpiBypassManager();

    /**
     * @brief Enable DPI bypass with preset
     * @param preset Which preset to use
     * @param customArgs For Custom preset, the custom arguments
     * @return true if start requested successfully
     */
    bool start(Preset preset, const QString &customArgs = "");

    /**
     * @brief Stop DPI bypass
     */
    void stop();

    /**
     * @brief Kill DPI bypass process immediately
     */
    void kill();

    /**
     * @brief Check if DPI bypass is running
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
     * @brief Get preset arguments
     */
    static QString getPresetArgs(Preset preset);

    /**
     * @brief Download GoodbyeDPI binary
     * @param targetPath Where to save the binary
     * @return true if download started successfully
     */
    static bool downloadBinary(const QString &targetPath);

    /**
     * @brief Check if GoodbyeDPI binary exists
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
    QString goodbyeDpiBinaryPath;
    std::unique_ptr<QProcess> process;
    Status status = Stopped;
    QString lastError;
};
