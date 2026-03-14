#include "Logger.h"
#include <QTextEdit>
#include <QTextCursor>
#include <QTextCharFormat>
#include <QScrollBar>

QTextEdit *Logger::outputWidget = nullptr;
int Logger::maxLogLines = 10000;

void Logger::init(QTextEdit *textEdit)
{
    outputWidget = textEdit;
    if (outputWidget) {
        outputWidget->setReadOnly(true);
        outputWidget->setFont(QFont("Courier New", 9));
    }
}

void Logger::debug(const QString &message)
{
    log(Debug, message);
}

void Logger::info(const QString &message)
{
    log(Info, message);
}

void Logger::warn(const QString &message)
{
    log(Warning, message);
}

void Logger::error(const QString &message)
{
    log(Error, message);
}

void Logger::dpiBypass(const QString &message)
{
    log(DpiBypass, message);
}

void Logger::log(LogLevel level, const QString &message)
{
    if (!outputWidget) {
        return;
    }

    // Create formatted message
    QString formatted = formatMessage(level, message);

    // Move cursor to end
    QTextCursor cursor(outputWidget->document());
    cursor.movePosition(QTextCursor::End);

    // Create format
    QTextCharFormat format;
    format.setFontFamily("Courier New");
    format.setFontPointSize(9);

    // Set color based on level
    switch (level) {
    case Debug:
        format.setForeground(QColor(120, 120, 120));  // Gray
        break;
    case Info:
        format.setForeground(QColor(230, 230, 230));  // Light gray/white
        break;
    case Warning:
        format.setForeground(QColor(255, 165, 0));    // Orange
        break;
    case Error:
        format.setForeground(QColor(220, 50, 50));    // Red
        break;
    case DpiBypass:
        format.setForeground(QColor(100, 200, 220));  // Cyan
        break;
    }

    // Insert text with format
    cursor.setCharFormat(format);
    cursor.insertText(formatted + "\n");

    // Trim log if exceeded max lines
    QTextDocument *doc = outputWidget->document();
    if (doc->blockCount() > maxLogLines) {
        cursor.movePosition(QTextCursor::Start);
        for (int i = 0; i < doc->blockCount() - maxLogLines + 100; ++i) {
            cursor.select(QTextCursor::BlockUnderCursor);
            cursor.removeSelectedText();
            cursor.deleteChar();
        }
    }

    // Auto-scroll to bottom
    outputWidget->verticalScrollBar()->setValue(
        outputWidget->verticalScrollBar()->maximum()
    );
}

void Logger::clear()
{
    if (outputWidget) {
        outputWidget->clear();
    }
}

void Logger::setMaxLines(int maxLines)
{
    maxLogLines = maxLines;
}

QString Logger::formatMessage(LogLevel level, const QString &message)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    QString prefix = getLevelPrefix(level);
    return QString("[%1] %2 %3").arg(timestamp, prefix, message);
}

QString Logger::getLevelPrefix(LogLevel level)
{
    switch (level) {
    case Debug:
        return "DEBUG";
    case Info:
        return "INFO";
    case Warning:
        return "WARN";
    case Error:
        return "ERROR";
    case DpiBypass:
        return "DPI";
    }
    return "LOG";
}

QString Logger::getLevelColor(LogLevel level)
{
    switch (level) {
    case Debug:
        return "#787878";  // Gray
    case Info:
        return "#E6E6E6";   // Light gray
    case Warning:
        return "#FFA500";   // Orange
    case Error:
        return "#DC3232";   // Red
    case DpiBypass:
        return "#64C8DC";   // Cyan
    }
    return "#FFFFFF";
}
