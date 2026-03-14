#ifndef STATSPANEL_H
#define STATSPANEL_H

#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <QTimer>
#include <memory>

class PerformanceMonitor;

class StatsPanel : public QWidget
{
    Q_OBJECT

public:
    explicit StatsPanel(PerformanceMonitor *monitor, QWidget *parent = nullptr);
    ~StatsPanel();

private slots:
    void onMetricsUpdated();
    void updateUI();

private:
    void setupUI();
    QString formatBytes(qint64 bytes);
    QString formatSpeed(qint64 bytesPerSec);

    // UI Components
    QLabel *cpuLabel = nullptr;
    QProgressBar *cpuBar = nullptr;

    QLabel *memLabel = nullptr;
    QProgressBar *memBar = nullptr;

    QLabel *upLabel = nullptr;
    QLabel *downLabel = nullptr;

    QLabel *upSpeedLabel = nullptr;
    QLabel *downSpeedLabel = nullptr;

    QLabel *uptimeLabel = nullptr;
    QLabel *connectionsLabel = nullptr;

    QLabel *trafficLabel = nullptr;

    PerformanceMonitor *monitor;
    QTimer *updateTimer;

    qint64 lastBytesUp = 0;
    qint64 lastBytesDown = 0;
};

#endif // STATSPANEL_H
