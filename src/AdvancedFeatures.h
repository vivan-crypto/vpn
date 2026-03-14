#pragma once

#include <QObject>
#include <QString>
#include <QList>
#include <QTimer>
#include <QElapsedTimer>
#include <memory>

struct ProxyChain {
    QString name;
    QList<QString> profileIds; // IDs профилей в цепочке
    bool enabled;
    int failoverTimeout; // таймаут для переключения в мс
    bool loadBalancing; // балансировка нагрузки
};

struct TrafficStats {
    QString profileId;
    quint64 bytesSent;
    quint64 bytesReceived;
    quint64 packetsSent;
    quint64 packetsReceived;
    double connectionTime; // время соединения в секундах
    double latency; // средняя задержка в мс
};

class AdvancedFeatures : public QObject
{
    Q_OBJECT

public:
    explicit AdvancedFeatures(QObject *parent = nullptr);
    ~AdvancedFeatures();

    // Proxy chains
    void addProxyChain(const ProxyChain &chain);
    void removeProxyChain(const QString &chainName);
    void updateProxyChain(const QString &chainName, const ProxyChain &chain);
    QList<ProxyChain> getProxyChains() const;
    ProxyChain getProxyChain(const QString &chainName) const;
    void setActiveChain(const QString &chainName);
    QString getActiveChain() const;

    // Load balancing
    void enableLoadBalancing(bool enabled);
    bool isLoadBalancingEnabled() const;
    void setLoadBalancingInterval(int seconds);
    int getLoadBalancingInterval() const;

    // Failover
    void enableFailover(bool enabled);
    bool isFailoverEnabled() const;
    void setFailoverTimeout(int milliseconds);
    int getFailoverTimeout() const;

    // Traffic monitoring
    void startTrafficMonitoring();
    void stopTrafficMonitoring();
    bool isTrafficMonitoringEnabled() const;
    QList<TrafficStats> getTrafficStats() const;
    TrafficStats getTrafficStats(const QString &profileId) const;
    void resetTrafficStats();
    void resetTrafficStats(const QString &profileId);

    // Connection quality monitoring
    void startQualityMonitoring();
    void stopQualityMonitoring();
    bool isQualityMonitoringEnabled() const;
    double getConnectionQuality() const; // 0.0 - 1.0

    // Auto-switch based on conditions
    void enableAutoSwitch(bool enabled);
    bool isAutoSwitchEnabled() const;
    void setAutoSwitchThreshold(double qualityThreshold); // 0.0 - 1.0
    double getAutoSwitchThreshold() const;

signals:
    void proxyChainChanged(const QString &chainName);
    void activeChainChanged(const QString &chainName);
    void failoverTriggered(const QString &fromProfile, const QString &toProfile);
    void loadBalancingTriggered(const QString &newProfile);
    void trafficStatsUpdated(const QString &profileId, const TrafficStats &stats);
    void connectionQualityChanged(double quality);
    void autoSwitchTriggered(const QString &newProfile);

private slots:
    void onLoadBalancingTimer();
    void onQualityCheckTimer();
    void onTrafficUpdateTimer();

private:
    QList<ProxyChain> proxyChains;
    QString activeChainName;
    bool loadBalancingEnabled;
    bool failoverEnabled;
    bool trafficMonitoringEnabled;
    bool qualityMonitoringEnabled;
    bool autoSwitchEnabled;
    int loadBalancingInterval;
    int failoverTimeout;
    double autoSwitchThreshold;

    QTimer *loadBalancingTimer;
    QTimer *qualityCheckTimer;
    QTimer *trafficUpdateTimer;
    QElapsedTimer connectionTimer;

    QList<TrafficStats> trafficStats;

    // Helper methods
    void loadChainsFromSettings();
    void saveChainsToSettings();
    void performLoadBalancing();
    void performFailover(const QString &failedProfile);
    void checkConnectionQuality();
    void updateTrafficStats();
    double calculateConnectionQuality() const;
    QString selectBestProfile() const;
    bool testProfileConnection(const QString &profileId);
    void switchToProfile(const QString &profileId);
};