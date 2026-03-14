#ifndef SUBSCRIPTIONMANAGER_H
#define SUBSCRIPTIONMANAGER_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonArray>
#include <memory>

class SubscriptionManager : public QObject
{
    Q_OBJECT

public:
    struct Subscription {
        QString id;
        QString name;
        QString url;
        QString group;
        int updateInterval; // minutes
        QDateTime lastUpdate;
        bool enabled;
        QString lastError;

        QJsonObject toJson() const;
        static Subscription fromJson(const QJsonObject &obj);
    };

    explicit SubscriptionManager(QObject *parent = nullptr);
    ~SubscriptionManager();

    // Subscription management
    QString addSubscription(const QString &name, const QString &url, const QString &group, int updateInterval = 60);
    void removeSubscription(const QString &id);
    void updateSubscription(const QString &id, const Subscription &sub);
    QList<Subscription> getSubscriptions() const;
    Subscription getSubscription(const QString &id) const;

    // Update operations
    void updateAllSubscriptions();
    void updateSubscription(const QString &id);
    void cancelUpdate();

    bool isUpdating() const { return updating; }

signals:
    void subscriptionAdded(const QString &id);
    void subscriptionRemoved(const QString &id);
    void subscriptionUpdated(const QString &id);
    void updateStarted(const QString &id);
    void updateCompleted(const QString &id, int newProfiles, int updatedProfiles, int failedProfiles);
    void updateError(const QString &id, const QString &error);
    void allUpdatesCompleted();

private slots:
    void onNetworkReply(QNetworkReply *reply);
    void onUpdateTimer();

private:
    void startUpdate(const QString &id);
    void processSubscriptionData(const QString &id, const QByteArray &data);
    QList<QString> parseSubscriptionUrls(const QByteArray &data);
    void saveSubscriptions();
    void loadSubscriptions();

    QNetworkAccessManager *networkManager;
    QTimer *updateTimer;
    QString currentUpdatingId;
    bool updating;

    QList<Subscription> subscriptions;
    QString configPath;
};

#endif // SUBSCRIPTIONMANAGER_H