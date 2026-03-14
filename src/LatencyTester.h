#ifndef LATENCYTESTER_H
#define LATENCYTESTER_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QElapsedTimer>
#include <QThread>
#include <memory>

class LatencyTester : public QObject
{
    Q_OBJECT

public:
    explicit LatencyTester(QObject *parent = nullptr);
    ~LatencyTester();

    // Test single profile
    void testProfile(const QString &profileId, const QString &host, int port, int timeoutMs = 5000);

    // Test multiple profiles
    void testProfiles(const QList<QPair<QString, QPair<QString, int>>> &profiles, int timeoutMs = 5000);

    // Cancel current test
    void cancel();

    int getLastDelay() const { return lastDelay; }
    bool isTesting() const { return testing; }

signals:
    void testCompleted(const QString &profileId, int delayMs, bool success);
    void testError(const QString &profileId, const QString &error);
    void allTestsCompleted();

private slots:
    void onSocketConnected();
    void onSocketError(QAbstractSocket::SocketError error);
    void onTimeout();

private:
    void startSingleTest(const QString &profileId, const QString &host, int port, int timeoutMs);
    void cleanup();

    std::unique_ptr<QTcpSocket> socket;
    std::unique_ptr<QTimer> timeoutTimer;
    QElapsedTimer elapsedTimer;

    QString currentProfileId;
    int lastDelay;
    bool testing;
    int timeoutMs;
};

#endif // LATENCYTESTER_H