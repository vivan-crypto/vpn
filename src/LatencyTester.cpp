#include "LatencyTester.h"

#include <QHostAddress>
#include <QDebug>
#include <QEventLoop>

LatencyTester::LatencyTester(QObject *parent)
    : QObject(parent), lastDelay(-1), testing(false), timeoutMs(5000)
{
}

LatencyTester::~LatencyTester()
{
    cancel();
}

void LatencyTester::testProfile(const QString &profileId, const QString &host, int port, int timeoutMs)
{
    if (testing) {
        cancel();
    }

    QList<QPair<QString, QPair<QString, int>>> profiles;
    profiles.append(qMakePair(profileId, qMakePair(host, port)));
    testProfiles(profiles, timeoutMs);
}

void LatencyTester::testProfiles(const QList<QPair<QString, QPair<QString, int>>> &profiles, int timeoutMs)
{
    if (testing) {
        cancel();
    }

    this->timeoutMs = timeoutMs;
    testing = true;

    // Test profiles sequentially
    for (const auto &profile : profiles) {
        const QString &profileId = profile.first;
        const QString &host = profile.second.first;
        int port = profile.second.second;

        startSingleTest(profileId, host, port, timeoutMs);

        // Wait for completion (blocking for simplicity)
        // In production, this should be async
        QEventLoop loop;
        connect(this, &LatencyTester::testCompleted, &loop, &QEventLoop::quit);
        connect(this, &LatencyTester::testError, &loop, &QEventLoop::quit);
        loop.exec();
    }

    testing = false;
    emit allTestsCompleted();
}

void LatencyTester::startSingleTest(const QString &profileId, const QString &host, int port, int timeoutMs)
{
    currentProfileId = profileId;
    lastDelay = -1;

    socket = std::make_unique<QTcpSocket>();
    timeoutTimer = std::make_unique<QTimer>();

    connect(socket.get(), &QTcpSocket::connected, this, &LatencyTester::onSocketConnected);
    connect(socket.get(), QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::errorOccurred),
            this, &LatencyTester::onSocketError);
    connect(timeoutTimer.get(), &QTimer::timeout, this, &LatencyTester::onTimeout);

    elapsedTimer.start();
    timeoutTimer->setSingleShot(true);
    timeoutTimer->start(timeoutMs);

    socket->connectToHost(host, port);
}

void LatencyTester::cancel()
{
    if (socket) {
        socket->abort();
    }
    if (timeoutTimer) {
        timeoutTimer->stop();
    }
    testing = false;
    cleanup();
}

void LatencyTester::onSocketConnected()
{
    lastDelay = elapsedTimer.elapsed();
    emit testCompleted(currentProfileId, lastDelay, true);
    cleanup();
}

void LatencyTester::onSocketError(QAbstractSocket::SocketError error)
{
    QString errorMsg;
    switch (error) {
    case QAbstractSocket::ConnectionRefusedError:
        errorMsg = "Connection refused";
        break;
    case QAbstractSocket::RemoteHostClosedError:
        errorMsg = "Remote host closed connection";
        break;
    case QAbstractSocket::HostNotFoundError:
        errorMsg = "Host not found";
        break;
    case QAbstractSocket::SocketTimeoutError:
        errorMsg = "Connection timeout";
        break;
    case QAbstractSocket::NetworkError:
        errorMsg = "Network error";
        break;
    default:
        errorMsg = "Unknown error: " + QString::number(error);
        break;
    }

    emit testError(currentProfileId, errorMsg);
    cleanup();
}

void LatencyTester::onTimeout()
{
    if (socket) {
        socket->abort();
    }
    emit testError(currentProfileId, "Timeout");
    cleanup();
}

void LatencyTester::cleanup()
{
    if (socket) {
        socket->disconnect();
        socket.reset();
    }
    if (timeoutTimer) {
        timeoutTimer->stop();
        timeoutTimer.reset();
    }
}