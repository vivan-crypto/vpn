#pragma once

#include <QString>
#include <QDateTime>
#include <functional>

class QTextEdit;

/**
 * @class Logger
 * @brief Centralized logging system with color coding support
 * 
 * Supports multiple log levels with automatic coloring:
 * - [DEBUG] - Gray
 * - [INFO] - White
 * - [WARN] - Yellow/Orange
 * - [ERROR] - Red
 * - [DPI] - Cyan (for GoodbyeDPI logs)
 */
class Logger
{
public:
    enum LogLevel
    {
        Debug,
        Info,
        Warning,
        Error,
        DpiBypass
    };

    /**
     * @brief Initialize logger with output widget
     * @param textEdit QTextEdit to append logs to
     */
    static void init(QTextEdit *textEdit);

    /**
     * @brief Log a debug message
     */
    static void debug(const QString &message);

    /**
     * @brief Log an info message
     */
    static void info(const QString &message);

    /**
     * @brief Log a warning message
     */
    static void warn(const QString &message);

    /**
     * @brief Log an error message
     */
    static void error(const QString &message);

    /**
     * @brief Log a DPI bypass message
     */
    static void dpiBypass(const QString &message);

    /**
     * @brief Log with custom level
     */
    static void log(LogLevel level, const QString &message);

    /**
     * @brief Clear all logs
     */
    static void clear();

    /**
     * @brief Set maximum number of lines to keep in log
     * @param maxLines Maximum lines (default: 10000)
     */
    static void setMaxLines(int maxLines);

private:
    Logger() = default;

    static QTextEdit *outputWidget;
    static int maxLogLines;

    static QString formatMessage(LogLevel level, const QString &message);
    static QString getLevelPrefix(LogLevel level);
    static QString getLevelColor(LogLevel level);
};
