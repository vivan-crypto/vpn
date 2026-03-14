#include "AdvancedFeatures.h"

#include <QSettings>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>
#include <QRandomGenerator>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTcpSocket>
#include <QEventLoop>

AdvancedFeatures::AdvancedFeatures(QObject *parent)
    : QObject(parent),
      loadBalancingEnabled(false),
      failoverEnabled(false),
      trafficMonitoringEnabled(false),
      qualityMonitoringEnabled(false),
      autoSwitchEnabled(false),
      loadBalancingInterval(300), // 5 minutes
      failoverTimeout(5000), // 5 seconds
      autoSwitchThreshold(0.3) // 30% quality threshold
{
    loadBalancingTimer = new QTimer(this);
    qualityCheckTimer = new QTimer(this);
    trafficUpdateTimer = new QTimer(this);

    connect(loadBalancingTimer, &QTimer::timeout, this, &AdvancedFeatures::onLoadBalancingTimer);
    connect(qualityCheckTimer, &QTimer::timeout, this, &AdvancedFeatures::onQualityCheckTimer);
    connect(trafficUpdateTimer, &QTimer::timeout, this, &AdvancedFeatures::onTrafficUpdateTimer);

    loadChainsFromSettings();
}

AdvancedFeatures::~AdvancedFeatures()
{
    saveChainsToSettings();
}

void AdvancedFeatures::addProxyChain(const ProxyChain &chain)
{
    // Remove existing chain with same name
    for (int i = 0; i < proxyChains.size(); ++i) {
        if (proxyChains[i].name == chain.name) {
            proxyChains.removeAt(i);
            break;
        }
    }

    proxyChains.append(chain);
    saveChainsToSettings();
    emit proxyChainChanged(chain.name);
}

void AdvancedFeatures::removeProxyChain(const QString &chainName)
{
    for (int i = 0; i < proxyChains.size(); ++i) {
        if (proxyChains[i].name == chainName) {
            proxyChains.removeAt(i);
            saveChainsToSettings();
            emit proxyChainChanged(chainName);
            break;
        }
    }
}

void AdvancedFeatures::updateProxyChain(const QString &chainName, const ProxyChain &chain)
{
    for (int i = 0; i < proxyChains.size(); ++i) {
        if (proxyChains[i].name == chainName) {
            proxyChains[i] = chain;
            saveChainsToSettings();
            emit proxyChainChanged(chainName);
            break;
        }
    }
}

QList<ProxyChain> AdvancedFeatures::getProxyChains() const
{
    return proxyChains;
}

ProxyChain AdvancedFeatures::getProxyChain(const QString &chainName) const
{
    for (const ProxyChain &chain : proxyChains) {
        if (chain.name == chainName) {
            return chain;
        }
    }
    return ProxyChain();
}

void AdvancedFeatures::setActiveChain(const QString &chainName)
{
    if (activeChainName != chainName) {
        activeChainName = chainName;
        emit activeChainChanged(chainName);
    }
}

QString AdvancedFeatures::getActiveChain() const
{
    return activeChainName;
}

void AdvancedFeatures::enableLoadBalancing(bool enabled)
{
    loadBalancingEnabled = enabled;
    if (enabled) {
        loadBalancingTimer->start(loadBalancingInterval * 1000);
    } else {
        loadBalancingTimer->stop();
    }
}

bool AdvancedFeatures::isLoadBalancingEnabled() const
{
    return loadBalancingEnabled;
}

void AdvancedFeatures::setLoadBalancingInterval(int seconds)
{
    loadBalancingInterval = seconds;
    if (loadBalancingEnabled) {
        loadBalancingTimer->start(loadBalancingInterval * 1000);
    }
}

int AdvancedFeatures::getLoadBalancingInterval() const
{
    return loadBalancingInterval;
}

void AdvancedFeatures::enableFailover(bool enabled)
{
    failoverEnabled = enabled;
}

bool AdvancedFeatures::isFailoverEnabled() const
{
    return failoverEnabled;
}

void AdvancedFeatures::setFailoverTimeout(int milliseconds)
{
    failoverTimeout = milliseconds;
}

int AdvancedFeatures::getFailoverTimeout() const
{
    return failoverTimeout;
}

void AdvancedFeatures::startTrafficMonitoring()
{
    trafficMonitoringEnabled = true;
    trafficUpdateTimer->start(1000); // Update every second
    connectionTimer.start();
}

void AdvancedFeatures::stopTrafficMonitoring()
{
    trafficMonitoringEnabled = false;
    trafficUpdateTimer->stop();
}

bool AdvancedFeatures::isTrafficMonitoringEnabled() const
{
    return trafficMonitoringEnabled;
}

QList<TrafficStats> AdvancedFeatures::getTrafficStats() const
{
    return trafficStats;
}

TrafficStats AdvancedFeatures::getTrafficStats(const QString &profileId) const
{
    for (const TrafficStats &stats : trafficStats) {
        if (stats.profileId == profileId) {
            return stats;
        }
    }
    return TrafficStats();
}

void AdvancedFeatures::resetTrafficStats()
{
    trafficStats.clear();
}

void AdvancedFeatures::resetTrafficStats(const QString &profileId)
{
    for (int i = 0; i < trafficStats.size(); ++i) {
        if (trafficStats[i].profileId == profileId) {
            trafficStats.removeAt(i);
            break;
        }
    }
}

void AdvancedFeatures::startQualityMonitoring()
{
    qualityMonitoringEnabled = true;
    qualityCheckTimer->start(30000); // Check every 30 seconds
}

void AdvancedFeatures::stopQualityMonitoring()
{
    qualityMonitoringEnabled = false;
    qualityCheckTimer->stop();
}

bool AdvancedFeatures::isQualityMonitoringEnabled() const
{
    return qualityMonitoringEnabled;
}

double AdvancedFeatures::getConnectionQuality() const
{
    return calculateConnectionQuality();
}

void AdvancedFeatures::enableAutoSwitch(bool enabled)
{
    autoSwitchEnabled = enabled;
}

bool AdvancedFeatures::isAutoSwitchEnabled() const
{
    return autoSwitchEnabled;
}

void AdvancedFeatures::setAutoSwitchThreshold(double qualityThreshold)
{
    autoSwitchThreshold = qualityThreshold;
}

double AdvancedFeatures::getAutoSwitchThreshold() const
{
    return autoSwitchThreshold;
}

void AdvancedFeatures::onLoadBalancingTimer()
{
    if (loadBalancingEnabled) {
        performLoadBalancing();
    }
}

void AdvancedFeatures::onQualityCheckTimer()
{
    if (qualityMonitoringEnabled) {
        checkConnectionQuality();
    }
}

void AdvancedFeatures::onTrafficUpdateTimer()
{
    if (trafficMonitoringEnabled) {
        updateTrafficStats();
    }
}

void AdvancedFeatures::loadChainsFromSettings()
{
    QSettings settings;
    settings.beginGroup("AdvancedFeatures");

    int chainCount = settings.beginReadArray("ProxyChains");
    for (int i = 0; i < chainCount; ++i) {
        settings.setArrayIndex(i);
        ProxyChain chain;
        chain.name = settings.value("name").toString();
        chain.enabled = settings.value("enabled", true).toBool();
        chain.failoverTimeout = settings.value("failoverTimeout", 5000).toInt();
        chain.loadBalancing = settings.value("loadBalancing", false).toBool();

        int profileCount = settings.beginReadArray("profiles");
        for (int j = 0; j < profileCount; ++j) {
            settings.setArrayIndex(j);
            chain.profileIds.append(settings.value("id").toString());
        }
        settings.endArray();

        proxyChains.append(chain);
    }
    settings.endArray();

    settings.endGroup();
}

void AdvancedFeatures::saveChainsToSettings()
{
    QSettings settings;
    settings.beginGroup("AdvancedFeatures");

    settings.beginWriteArray("ProxyChains");
    for (int i = 0; i < proxyChains.size(); ++i) {
        settings.setArrayIndex(i);
        const ProxyChain &chain = proxyChains[i];
        settings.setValue("name", chain.name);
        settings.setValue("enabled", chain.enabled);
        settings.setValue("failoverTimeout", chain.failoverTimeout);
        settings.setValue("loadBalancing", chain.loadBalancing);

        settings.beginWriteArray("profiles");
        for (int j = 0; j < chain.profileIds.size(); ++j) {
            settings.setArrayIndex(j);
            settings.setValue("id", chain.profileIds[j]);
        }
        settings.endArray();
    }
    settings.endArray();

    settings.endGroup();
}

void AdvancedFeatures::performLoadBalancing()
{
    if (proxyChains.isEmpty()) {
        return;
    }

    // Find active chain
    ProxyChain activeChain;
    for (const ProxyChain &chain : proxyChains) {
        if (chain.name == activeChainName && chain.loadBalancing) {
            activeChain = chain;
            break;
        }
    }

    if (activeChain.profileIds.isEmpty()) {
        return;
    }

    // Simple round-robin or random selection based on quality
    QString bestProfile = selectBestProfile();
    if (!bestProfile.isEmpty()) {
        emit loadBalancingTriggered(bestProfile);
    }
}

void AdvancedFeatures::performFailover(const QString &failedProfile)
{
    if (!failoverEnabled) {
        return;
    }

    // Find active chain
    ProxyChain activeChain;
    for (const ProxyChain &chain : proxyChains) {
        if (chain.name == activeChainName) {
            activeChain = chain;
            break;
        }
    }

    if (activeChain.profileIds.isEmpty()) {
        return;
    }

    // Find next available profile
    int currentIndex = activeChain.profileIds.indexOf(failedProfile);
    if (currentIndex == -1) {
        return;
    }

    // Try next profiles in chain
    for (int i = 1; i < activeChain.profileIds.size(); ++i) {
        int nextIndex = (currentIndex + i) % activeChain.profileIds.size();
        QString nextProfile = activeChain.profileIds[nextIndex];

        if (testProfileConnection(nextProfile)) {
            emit failoverTriggered(failedProfile, nextProfile);
            break;
        }
    }
}

void AdvancedFeatures::checkConnectionQuality()
{
    double quality = calculateConnectionQuality();
    emit connectionQualityChanged(quality);

    if (autoSwitchEnabled && quality < autoSwitchThreshold) {
        QString bestProfile = selectBestProfile();
        if (!bestProfile.isEmpty()) {
            emit autoSwitchTriggered(bestProfile);
        }
    }
}

void AdvancedFeatures::updateTrafficStats()
{
    // This would integrate with the actual VPN process to get real traffic stats
    // For now, simulate some traffic data
    for (TrafficStats &stats : trafficStats) {
        // Simulate traffic growth
        stats.bytesSent += QRandomGenerator::global()->bounded(1000, 10000);
        stats.bytesReceived += QRandomGenerator::global()->bounded(1000, 10000);
        stats.packetsSent += QRandomGenerator::global()->bounded(10, 100);
        stats.packetsReceived += QRandomGenerator::global()->bounded(10, 100);
        stats.connectionTime = connectionTimer.elapsed() / 1000.0;

        emit trafficStatsUpdated(stats.profileId, stats);
    }
}

double AdvancedFeatures::calculateConnectionQuality() const
{
    if (trafficStats.isEmpty()) {
        return 1.0; // Assume perfect quality if no data
    }

    // Calculate quality based on latency and packet loss
    double totalQuality = 0.0;
    for (const TrafficStats &stats : trafficStats) {
        // Simple quality calculation: lower latency = higher quality
        double latencyQuality = qMax(0.0, 1.0 - (stats.latency / 1000.0)); // Assume 1000ms max latency
        // Packet loss quality: fewer lost packets = higher quality
        double packetLoss = (stats.packetsSent > 0) ?
                           (double)(stats.packetsSent - stats.packetsReceived) / stats.packetsSent : 0.0;
        double packetQuality = 1.0 - packetLoss;

        totalQuality += (latencyQuality + packetQuality) / 2.0;
    }

    return totalQuality / trafficStats.size();
}

QString AdvancedFeatures::selectBestProfile() const
{
    if (trafficStats.isEmpty()) {
        return QString();
    }

    // Select profile with best quality (lowest latency, least packet loss)
    QString bestProfile;
    double bestScore = -1.0;

    for (const TrafficStats &stats : trafficStats) {
        double latencyScore = 1.0 - qMin(stats.latency / 1000.0, 1.0);
        double packetLoss = (stats.packetsSent > 0) ?
                           (double)(stats.packetsSent - stats.packetsReceived) / stats.packetsSent : 0.0;
        double packetScore = 1.0 - packetLoss;
        double score = (latencyScore + packetScore) / 2.0;

        if (score > bestScore) {
            bestScore = score;
            bestProfile = stats.profileId;
        }
    }

    return bestProfile;
}

bool AdvancedFeatures::testProfileConnection(const QString &profileId)
{
    // Simple connection test - try to connect to a test server
    QTcpSocket socket;
    QEventLoop loop;

    connect(&socket, &QTcpSocket::connected, &loop, &QEventLoop::quit);
    connect(&socket, &QTcpSocket::errorOccurred, &loop, &QEventLoop::quit);

    // Test connection to Google DNS (simple connectivity test)
    socket.connectToHost("8.8.8.8", 53);
    QTimer::singleShot(failoverTimeout, &loop, &QEventLoop::quit);
    loop.exec();

    return socket.state() == QAbstractSocket::ConnectedState;
}

void AdvancedFeatures::switchToProfile(const QString &profileId)
{
    // This would trigger the actual profile switch in the main application
    // For now, just emit the signal
    emit autoSwitchTriggered(profileId);
}