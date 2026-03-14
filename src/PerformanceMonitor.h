#ifndef PERFORMANCEMONITOR_H
#define PERFORMANCEMONITOR_H

#include <QObject>
#include <QTimer>
#include <QList>

struct PerformanceMetrics {
    QString timestamp;
    double cpuUsage;         // percentage 0-100
    double memoryUsage;      // percentage 0-100
    qint64 bytesUp;          // bytes uploaded
    qint64 bytesDown;        // bytes downloaded
    int activeConnections;   // number of active connections
};

class PerformanceMonitor : public QObject
{
    Q_OBJECT

public:
    explicit PerformanceMonitor(QObject *parent = nullptr);
    ~PerformanceMonitor();

    // Monitor control
    void start();
    void stop();
    bool isMonitoring() const { return monitoring; }

    // Get metrics
    PerformanceMetrics getCurrentMetrics() const;
    QList<PerformanceMetrics> getMetricsHistory(int seconds = 300) const;

    // Statistics
    double getAverageCpuUsage(int seconds = 60) const;
    double getAverageMemoryUsage(int seconds = 60) const;
    qint64 getTotalBytesUp() const;
    qint64 getTotalBytesDown() const;

signals:
    void metricsUpdated(const PerformanceMetrics &metrics);

private slots:
    void onMonitoringTimer();

private:
    void collectMetrics();
    double getCpuUsage();
    double getMemoryUsage();

    QTimer *monitorTimer;
    bool monitoring;

    QList<PerformanceMetrics> metricsHistory;
    const int MAX_HISTORY = 3600; // 1 hour of metrics at 1-second intervals
};

#endif // PERFORMANCEMONITOR_H
