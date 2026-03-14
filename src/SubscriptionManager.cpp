#include "SubscriptionManager.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonObject>
#include <QJsonArray>
#include <QUuid>
#include <QDebug>

SubscriptionManager::SubscriptionManager(QObject *parent)
    : QObject(parent), updating(false)
{
    configPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/subscriptions.json";

    networkManager = new QNetworkAccessManager(this);
    updateTimer = new QTimer(this);

    connect(networkManager, &QNetworkAccessManager::finished, this, &SubscriptionManager::onNetworkReply);
    connect(updateTimer, &QTimer::timeout, this, &SubscriptionManager::onUpdateTimer);

    loadSubscriptions();

    // Start periodic updates (check every 5 minutes)
    updateTimer->start(5 * 60 * 1000);
}

SubscriptionManager::~SubscriptionManager()
{
    saveSubscriptions();
}

QString SubscriptionManager::addSubscription(const QString &name, const QString &url, const QString &group, int updateInterval)
{
    Subscription sub;
    sub.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    sub.name = name;
    sub.url = url;
    sub.group = group;
    sub.updateInterval = updateInterval;
    sub.lastUpdate = QDateTime();
    sub.enabled = true;
    sub.lastError = "";

    subscriptions.append(sub);
    saveSubscriptions();

    emit subscriptionAdded(sub.id);
    return sub.id;
}

void SubscriptionManager::removeSubscription(const QString &id)
{
    for (int i = 0; i < subscriptions.size(); ++i) {
        if (subscriptions[i].id == id) {
            subscriptions.removeAt(i);
            saveSubscriptions();
            emit subscriptionRemoved(id);
            break;
        }
    }
}

void SubscriptionManager::updateSubscription(const QString &id, const Subscription &updatedSub)
{
    for (int i = 0; i < subscriptions.size(); ++i) {
        if (subscriptions[i].id == id) {
            subscriptions[i] = updatedSub;
            saveSubscriptions();
            emit subscriptionUpdated(id);
            break;
        }
    }
}

QList<SubscriptionManager::Subscription> SubscriptionManager::getSubscriptions() const
{
    return subscriptions;
}

SubscriptionManager::Subscription SubscriptionManager::getSubscription(const QString &id) const
{
    for (const auto &sub : subscriptions) {
        if (sub.id == id) {
            return sub;
        }
    }
    return Subscription(); // Return empty subscription
}

void SubscriptionManager::updateAllSubscriptions()
{
    for (const auto &sub : subscriptions) {
        if (sub.enabled) {
            updateSubscription(sub.id);
        }
    }
}

void SubscriptionManager::updateSubscription(const QString &id)
{
    if (updating) {
        return; // Already updating
    }

    Subscription sub = getSubscription(id);
    if (sub.id.isEmpty() || !sub.enabled) {
        return;
    }

    // Check if update is needed
    if (sub.lastUpdate.isValid()) {
        int minutesSinceUpdate = sub.lastUpdate.secsTo(QDateTime::currentDateTime()) / 60;
        if (minutesSinceUpdate < sub.updateInterval) {
            return; // Too soon
        }
    }

    startUpdate(id);
}

void SubscriptionManager::cancelUpdate()
{
    if (updating && !currentUpdatingId.isEmpty()) {
        emit updateError(currentUpdatingId, "Cancelled");
        updating = false;
        currentUpdatingId = "";
    }
}

void SubscriptionManager::startUpdate(const QString &id)
{
    Subscription sub = getSubscription(id);
    if (sub.id.isEmpty()) {
        return;
    }

    updating = true;
    currentUpdatingId = id;

    emit updateStarted(id);

    QNetworkRequest request(sub.url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "VPNBypass/1.0");
    networkManager->get(request);
}

void SubscriptionManager::onNetworkReply(QNetworkReply *reply)
{
    if (!updating || currentUpdatingId.isEmpty()) {
        reply->deleteLater();
        return;
    }

    QString id = currentUpdatingId;
    updating = false;
    currentUpdatingId = "";

    if (reply->error() != QNetworkReply::NoError) {
        QString error = reply->errorString();
        // Update subscription error
        for (int i = 0; i < subscriptions.size(); ++i) {
            if (subscriptions[i].id == id) {
                subscriptions[i].lastError = error;
                saveSubscriptions();
                break;
            }
        }
        emit updateError(id, error);
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();

    processSubscriptionData(id, data);
}

void SubscriptionManager::processSubscriptionData(const QString &id, const QByteArray &data)
{
    QList<QString> urls = parseSubscriptionUrls(data);

    if (urls.isEmpty()) {
        emit updateError(id, "No valid URLs found in subscription");
        return;
    }

    // Here we would integrate with ProfileManager to add/update profiles
    // For now, just emit completion signal
    emit updateCompleted(id, urls.size(), 0, 0);

    // Update last update time
    for (int i = 0; i < subscriptions.size(); ++i) {
        if (subscriptions[i].id == id) {
            subscriptions[i].lastUpdate = QDateTime::currentDateTime();
            subscriptions[i].lastError = "";
            saveSubscriptions();
            break;
        }
    }
}

QList<QString> SubscriptionManager::parseSubscriptionUrls(const QByteArray &data)
{
    QList<QString> urls;

    // Try to parse as JSON array first
    QJsonDocument jsonDoc = QJsonDocument::fromJson(data);
    if (!jsonDoc.isNull() && jsonDoc.isArray()) {
        QJsonArray array = jsonDoc.array();
        for (const QJsonValue &value : array) {
            if (value.isString()) {
                QString url = value.toString().trimmed();
                if (!url.isEmpty()) {
                    urls.append(url);
                }
            }
        }
    } else {
        // Parse as plain text (one URL per line)
        QString text = QString::fromUtf8(data);
        QStringList lines = text.split('\n', Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            QString url = line.trimmed();
            if (!url.isEmpty() && !url.startsWith('#')) {
                urls.append(url);
            }
        }
    }

    return urls;
}

void SubscriptionManager::onUpdateTimer()
{
    updateAllSubscriptions();
}

void SubscriptionManager::saveSubscriptions()
{
    QJsonArray array;
    for (const auto &sub : subscriptions) {
        array.append(sub.toJson());
    }

    QJsonDocument doc(array);
    QFile file(configPath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson());
        file.close();
    }
}

void SubscriptionManager::loadSubscriptions()
{
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isNull() && doc.isArray()) {
        QJsonArray array = doc.array();
        for (const QJsonValue &value : array) {
            if (value.isObject()) {
                Subscription sub = Subscription::fromJson(value.toObject());
                if (!sub.id.isEmpty()) {
                    subscriptions.append(sub);
                }
            }
        }
    }
}

QJsonObject SubscriptionManager::Subscription::toJson() const
{
    QJsonObject obj;
    obj["id"] = id;
    obj["name"] = name;
    obj["url"] = url;
    obj["group"] = group;
    obj["updateInterval"] = updateInterval;
    obj["lastUpdate"] = lastUpdate.toString(Qt::ISODate);
    obj["enabled"] = enabled;
    obj["lastError"] = lastError;
    return obj;
}

SubscriptionManager::Subscription SubscriptionManager::Subscription::fromJson(const QJsonObject &obj)
{
    Subscription sub;
    sub.id = obj["id"].toString();
    sub.name = obj["name"].toString();
    sub.url = obj["url"].toString();
    sub.group = obj["group"].toString();
    sub.updateInterval = obj["updateInterval"].toInt(60);
    sub.lastUpdate = QDateTime::fromString(obj["lastUpdate"].toString(), Qt::ISODate);
    sub.enabled = obj["enabled"].toBool(true);
    sub.lastError = obj["lastError"].toString();
    return sub;
}