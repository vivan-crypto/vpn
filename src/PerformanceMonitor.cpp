#include "PerformanceMonitor.h"

#include <QDateTime>
#include <QProcess>
#include <QDebug>

#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#include <pdh.h>
#pragma comment(lib, "pdh.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "kernel32.lib")
#elif defined(Q_OS_LINUX)
#include <fstream>
#include <QString>
#endif

PerformanceMonitor::PerformanceMonitor(QObject *parent)
    : QObject(parent), monitoring(false)
{
    monitorTimer = new QTimer(this);
    connect(monitorTimer, &QTimer::timeout, this, &PerformanceMonitor::onMonitoringTimer);
}

PerformanceMonitor::~PerformanceMonitor()
{
    if (monitoring) {
        stop();
    }
}

void PerformanceMonitor::start()
{
    if (!monitoring) {
        monitoring = true;
        monitorTimer->start(1000); // Update every second
    }
}

void PerformanceMonitor::stop()
{
    if (monitoring) {
        monitoring = false;
        monitorTimer->stop();
    }
}

PerformanceMetrics PerformanceMonitor::getCurrentMetrics() const
{
    if (metricsHistory.isEmpty()) {
        return PerformanceMetrics();
    }
    return metricsHistory.last();
}

QList<PerformanceMetrics> PerformanceMonitor::getMetricsHistory(int seconds) const
{
    QList<PerformanceMetrics> result;
    QDateTime cutoff = QDateTime::currentDateTime().addSecs(-seconds);

    for (const auto &metric : metricsHistory) {
        QDateTime metricTime = QDateTime::fromString(metric.timestamp, Qt::ISODate);
        if (metricTime >= cutoff) {
            result.append(metric);
        }
    }

    return result;
}

double PerformanceMonitor::getAverageCpuUsage(int seconds) const
{
    auto history = getMetricsHistory(seconds);
    if (history.isEmpty()) {
        return 0.0;
    }

    double total = 0.0;
    for (const auto &metric : history) {
        total += metric.cpuUsage;
    }

    return total / history.size();
}

double PerformanceMonitor::getAverageMemoryUsage(int seconds) const
{
    auto history = getMetricsHistory(seconds);
    if (history.isEmpty()) {
        return 0.0;
    }

    double total = 0.0;
    for (const auto &metric : history) {
        total += metric.memoryUsage;
    }

    return total / history.size();
}

qint64 PerformanceMonitor::getTotalBytesUp() const
{
    if (metricsHistory.isEmpty()) {
        return 0;
    }
    return metricsHistory.last().bytesUp;
}

qint64 PerformanceMonitor::getTotalBytesDown() const
{
    if (metricsHistory.isEmpty()) {
        return 0;
    }
    return metricsHistory.last().bytesDown;
}

void PerformanceMonitor::onMonitoringTimer()
{
    collectMetrics();
}

void PerformanceMonitor::collectMetrics()
{
    PerformanceMetrics metrics;
    metrics.timestamp = QDateTime::currentDateTime().toString(Qt::ISODate);
    metrics.cpuUsage = getCpuUsage();
    metrics.memoryUsage = getMemoryUsage();
    metrics.bytesUp = 0;       // TODO: Get from network stats
    metrics.bytesDown = 0;     // TODO: Get from network stats
    metrics.activeConnections = 0; // TODO: Count active connections

    // Maintain history
    metricsHistory.append(metrics);
    if (metricsHistory.size() > MAX_HISTORY) {
        metricsHistory.removeFirst();
    }

    emit metricsUpdated(metrics);
}

double PerformanceMonitor::getCpuUsage()
{
#ifdef Q_OS_WIN
    // Windows CPU usage
    static HANDLE cpuQuery = NULL;
    static HANDLE cpuTotal = NULL;
    static HANDLE cpuKernel = NULL;
    static HANDLE cpuUser = NULL;

    if (!cpuQuery) {
        PdhOpenQuery(nullptr, 0, &cpuQuery);
        PdhAddEnglishCounter(cpuQuery, "\\Processor(_Total)\\% Processor Time", 0, &cpuTotal);
        PdhCollectQueryData(cpuQuery);
    }

    PdhCollectQueryData(cpuQuery);

    PDH_FMT_COUNTERVALUE counterVal;
    if (PdhGetFormattedCounterValue(cpuTotal, PDH_FMT_DOUBLE, nullptr, &counterVal) == ERROR_SUCCESS) {
        return counterVal.doubleValue;
    }
    return 0.0;

#elif defined(Q_OS_LINUX)
    // Linux CPU usage from /proc/stat
    static long lastTotal = 0;
    static long lastIdle = 0;

    std::ifstream stat("/proc/stat");
    std::string line;
    std::getline(stat, line);

    // Parse: cpu  user nice system idle iowait irq softirq...
    long user, nice, system, idle, iowait, irq, softirq;
    sscanf(line.c_str(), "cpu %ld %ld %ld %ld %ld %ld %ld",
           &user, &nice, &system, &idle, &iowait, &irq, &softirq);

    long total = user + nice + system + idle + iowait + irq + softirq;
    long totalDiff = total - lastTotal;
    long idleDiff = idle - lastIdle;

    lastTotal = total;
    lastIdle = idle;

    if (totalDiff == 0) return 0.0;
    return (1.0 - (double)idleDiff / totalDiff) * 100.0;

#else
    return 0.0;
#endif
}

double PerformanceMonitor::getMemoryUsage()
{
#ifdef Q_OS_WIN
    // Windows memory usage
    MEMORYSTATUSEX stat;
    stat.dwLength = sizeof(stat);
    GlobalMemoryStatusEx(&stat);
    return (double)stat.dwMemoryLoad;

#elif defined(Q_OS_LINUX)
    // Linux memory usage from /proc/meminfo
    std::ifstream meminfo("/proc/meminfo");
    std::string line;

    long memTotal = 0, memAvailable = 0;

    while (std::getline(meminfo, line)) {
        if (line.find("MemTotal:") == 0) {
            sscanf(line.c_str(), "MemTotal: %ld", &memTotal);
        } else if (line.find("MemAvailable:") == 0) {
            sscanf(line.c_str(), "MemAvailable: %ld", &memAvailable);
        }
    }

    if (memTotal == 0) return 0.0;
    return (1.0 - (double)memAvailable / memTotal) * 100.0;

#else
    return 0.0;
#endif
}
