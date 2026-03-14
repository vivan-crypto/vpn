#include "StatsPanel.h"
#include "PerformanceMonitor.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QDateTime>
#include <QApplication>

StatsPanel::StatsPanel(PerformanceMonitor *monitor, QWidget *parent)
    : QWidget(parent), monitor(monitor)
{
    setupUI();

    updateTimer = new QTimer(this);
    connect(updateTimer, &QTimer::timeout, this, &StatsPanel::updateUI);
    updateTimer->start(1000); // Update every second

    if (monitor) {
        connect(monitor, &PerformanceMonitor::metricsUpdated, this, &StatsPanel::onMetricsUpdated);
    }
}

StatsPanel::~StatsPanel()
{
}

void StatsPanel::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(15, 15, 15, 15);

    // System Resources Group
    QGroupBox *resourceGroup = new QGroupBox("System Resources");
    QVBoxLayout *resourceLayout = new QVBoxLayout(resourceGroup);

    // CPU
    cpuLabel = new QLabel("CPU Usage: 0%");
    cpuBar = new QProgressBar();
    cpuBar->setMaximum(100);
    cpuBar->setValue(0);
    cpuBar->setStyleSheet(
        "QProgressBar { border: 1px solid #404854; border-radius: 4px; text-align: center; }"
        "QProgressBar::chunk { background-color: #2A8E2D; }"
    );

    resourceLayout->addWidget(cpuLabel);
    resourceLayout->addWidget(cpuBar);

    // Memory
    memLabel = new QLabel("Memory Usage: 0%");
    memBar = new QProgressBar();
    memBar->setMaximum(100);
    memBar->setValue(0);
    memBar->setStyleSheet(
        "QProgressBar { border: 1px solid #404854; border-radius: 4px; text-align: center; }"
        "QProgressBar::chunk { background-color: #3498DB; }"
    );

    resourceLayout->addWidget(memLabel);
    resourceLayout->addWidget(memBar);

    mainLayout->addWidget(resourceGroup);

    // Network Group
    QGroupBox *networkGroup = new QGroupBox("Network Statistics");
    QVBoxLayout *networkLayout = new QVBoxLayout(networkGroup);

    // Upload/Download speeds
    QHBoxLayout *speedLayout = new QHBoxLayout();

    QLabel *upLabel_ = new QLabel("Upload:");
    upSpeedLabel = new QLabel("0 B/s");
    speedLayout->addWidget(upLabel_);
    speedLayout->addWidget(upSpeedLabel);
    speedLayout->addStretch();

    QLabel *downLabel_ = new QLabel("Download:");
    downSpeedLabel = new QLabel("0 B/s");
    speedLayout->addWidget(downLabel_);
    speedLayout->addWidget(downSpeedLabel);

    networkLayout->addLayout(speedLayout);

    // Total traffic
    trafficLabel = new QLabel("Total: ↑ 0 B  ↓ 0 B");
    networkLayout->addWidget(trafficLabel);

    mainLayout->addWidget(networkGroup);

    // Connection Info Group
    QGroupBox *infoGroup = new QGroupBox("Connection Info");
    QVBoxLayout *infoLayout = new QVBoxLayout(infoGroup);

    uptimeLabel = new QLabel("Uptime: 0s");
    connectionsLabel = new QLabel("Active Connections: 0");

    infoLayout->addWidget(uptimeLabel);
    infoLayout->addWidget(connectionsLabel);

    mainLayout->addWidget(infoGroup);

    mainLayout->addStretch();

    // Apply dark theme
    setStyleSheet(
        "QWidget { background-color: #212B2B; color: #E0E0E0; }"
        "QGroupBox { font-weight: bold; border: 1px solid #404854; border-radius: 5px; margin-top: 1ex; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px 0 5px; }"
        "QLabel { color: #E0E0E0; }"
    );
}

void StatsPanel::onMetricsUpdated()
{
    updateUI();
}

void StatsPanel::updateUI()
{
    if (!monitor) {
        return;
    }

    auto metrics = monitor->getCurrentMetrics();

    // Update CPU
    cpuBar->setValue((int)metrics.cpuUsage);
    cpuLabel->setText(QString("CPU Usage: %1%").arg((int)metrics.cpuUsage));

    // Update Memory
    memBar->setValue((int)metrics.memoryUsage);
    memLabel->setText(QString("Memory Usage: %1%").arg((int)metrics.memoryUsage));

    // Calculate speeds
    qint64 upDiff = metrics.bytesUp - lastBytesUp;
    qint64 downDiff = metrics.bytesDown - lastBytesDown;

    upSpeedLabel->setText(formatSpeed(upDiff));
    downSpeedLabel->setText(formatSpeed(downDiff));

    // Update total traffic
    trafficLabel->setText(QString("Total: ↑ %1  ↓ %2")
                         .arg(formatBytes(metrics.bytesUp))
                         .arg(formatBytes(metrics.bytesDown)));

    // Update connections
    connectionsLabel->setText(QString("Active Connections: %1").arg(metrics.activeConnections));

    lastBytesUp = metrics.bytesUp;
    lastBytesDown = metrics.bytesDown;
}

QString StatsPanel::formatBytes(qint64 bytes)
{
    const qint64 KB = 1024;
    const qint64 MB = KB * 1024;
    const qint64 GB = MB * 1024;

    if (bytes >= GB) {
        return QString("%1 GB").arg(bytes / (double)GB, 0, 'f', 2);
    } else if (bytes >= MB) {
        return QString("%1 MB").arg(bytes / (double)MB, 0, 'f', 2);
    } else if (bytes >= KB) {
        return QString("%1 KB").arg(bytes / (double)KB, 0, 'f', 2);
    } else {
        return QString("%1 B").arg(bytes);
    }
}

QString StatsPanel::formatSpeed(qint64 bytesPerSec)
{
    const qint64 KB = 1024;
    const qint64 MB = KB * 1024;

    if (bytesPerSec >= MB) {
        return QString("%1 MB/s").arg(bytesPerSec / (double)MB, 0, 'f', 2);
    } else if (bytesPerSec >= KB) {
        return QString("%1 KB/s").arg(bytesPerSec / (double)KB, 0, 'f', 2);
    } else {
        return QString("%1 B/s").arg(bytesPerSec);
    }
}
