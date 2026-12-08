#include "HostDiagnostics.h"

#include <QDebug>
#include <QMutex>
#include <QMutexLocker>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>
#include <QUrl>
#include <QWebEnginePage>
#include <QWebEngineProfile>

#include <thread>
#include <vector>

namespace {

QMutex capturedMessagesMutex;
QStringList capturedMessages;

void captureInfo(QtMsgType type, const QMessageLogContext &, const QString &message)
{
    if (type != QtInfoMsg || !message.startsWith(QStringLiteral("Qt request host: ")))
        return;
    QMutexLocker lock(&capturedMessagesMutex);
    capturedMessages.append(message);
}

class InfoCapture {
public:
    InfoCapture() : previous(qInstallMessageHandler(captureInfo))
    {
        QMutexLocker lock(&capturedMessagesMutex);
        capturedMessages.clear();
    }

    ~InfoCapture() { qInstallMessageHandler(previous); }

    QStringList messages() const
    {
        QMutexLocker lock(&capturedMessagesMutex);
        return capturedMessages;
    }

private:
    QtMessageHandler previous;
};

class AuditEnvironment {
public:
    AuditEnvironment()
        : wasSet(qEnvironmentVariableIsSet("AAHA_QT_NETWORK_AUDIT")),
          previous(qgetenv("AAHA_QT_NETWORK_AUDIT"))
    {
    }

    ~AuditEnvironment()
    {
        if (wasSet)
            qputenv("AAHA_QT_NETWORK_AUDIT", previous);
        else
            qunsetenv("AAHA_QT_NETWORK_AUDIT");
    }

private:
    bool wasSet;
    QByteArray previous;
};

} // namespace

class HostDiagnosticsTest : public QObject {
    Q_OBJECT

private slots:
    void requiresExplicitOptIn();
    void recordsOnlyNormalizedHostname();
    void ignoresUnrelatedQtInfoMessages();
    void recordsEachHostOnlyOnce();
    void ignoresInvalidAndNonNetworkHosts();
    void deduplicatesConcurrentRequests();
    void interceptsRequestsFromTheProfile();
};

void HostDiagnosticsTest::requiresExplicitOptIn()
{
    AuditEnvironment restore;
    qunsetenv("AAHA_QT_NETWORK_AUDIT");
    QVERIFY(!HostDiagnostics::enabledFromEnvironment());
    qputenv("AAHA_QT_NETWORK_AUDIT", "true");
    QVERIFY(!HostDiagnostics::enabledFromEnvironment());
    qputenv("AAHA_QT_NETWORK_AUDIT", "1");
    QVERIFY(HostDiagnostics::enabledFromEnvironment());
}

void HostDiagnosticsTest::recordsOnlyNormalizedHostname()
{
    HostDiagnostics diagnostics;
    InfoCapture capture;

    diagnostics.recordHost(QUrl(QStringLiteral(
        "https://user:password@MUSIC.Apple.COM.:443/album/secret-path?token=secret-token#secret")));

    QCOMPARE(capture.messages(), QStringList {QStringLiteral("Qt request host: music.apple.com")});
    QVERIFY(!capture.messages().join(QLatin1Char(' ')).contains(QStringLiteral("secret")));
}

void HostDiagnosticsTest::ignoresUnrelatedQtInfoMessages()
{
    HostDiagnostics diagnostics;
    InfoCapture capture;

    qInfo().noquote() << "Qt WebEngine initialized";
    diagnostics.recordHost(QUrl(QStringLiteral("https://music.apple.com/")));

    QCOMPARE(capture.messages(), QStringList {QStringLiteral("Qt request host: music.apple.com")});
}

void HostDiagnosticsTest::recordsEachHostOnlyOnce()
{
    HostDiagnostics diagnostics;
    InfoCapture capture;

    diagnostics.recordHost(QUrl(QStringLiteral("https://music.apple.com/first?token=a")));
    diagnostics.recordHost(QUrl(QStringLiteral("https://MUSIC.APPLE.COM:8443/second?token=b")));
    diagnostics.recordHost(QUrl(QStringLiteral("https://idmsa.apple.com/sign-in")));

    QCOMPARE(capture.messages(),
             (QStringList {QStringLiteral("Qt request host: music.apple.com"),
                           QStringLiteral("Qt request host: idmsa.apple.com")}));
}

void HostDiagnosticsTest::ignoresInvalidAndNonNetworkHosts()
{
    HostDiagnostics diagnostics;
    InfoCapture capture;

    diagnostics.recordHost(QUrl(QStringLiteral("https://")));
    diagnostics.recordHost(QUrl(QStringLiteral("https://bad host/private?token=secret"), QUrl::StrictMode));
    diagnostics.recordHost(QUrl(QStringLiteral("file:///tmp/private?token=secret")));
    diagnostics.recordHost(QUrl(QStringLiteral("data:text/plain,secret")));

    QVERIFY(capture.messages().isEmpty());
}

void HostDiagnosticsTest::deduplicatesConcurrentRequests()
{
    HostDiagnostics diagnostics;
    InfoCapture capture;
    std::vector<std::thread> requests;

    for (int worker = 0; worker < 16; ++worker) {
        requests.emplace_back([&diagnostics] {
            for (int i = 0; i < 100; ++i)
                diagnostics.recordHost(QUrl(QStringLiteral("https://MUSIC.APPLE.COM/?token=secret")));
        });
    }
    for (auto &request : requests)
        request.join();

    QCOMPARE(capture.messages(), QStringList {QStringLiteral("Qt request host: music.apple.com")});
}

void HostDiagnosticsTest::interceptsRequestsFromTheProfile()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    connect(&server, &QTcpServer::newConnection, &server, [&server] {
        while (server.hasPendingConnections()) {
            QTcpSocket *socket = server.nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [socket] {
                socket->readAll();
                socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n"
                              "Content-Length: 2\r\nConnection: close\r\n\r\nok");
                socket->disconnectFromHost();
            });
        }
    });

    HostDiagnostics diagnostics;
    QWebEngineProfile profile;
    profile.setUrlRequestInterceptor(&diagnostics);
    QWebEnginePage page(&profile);
    InfoCapture capture;
    QSignalSpy finished(&page, &QWebEnginePage::loadFinished);

    page.load(QUrl(QStringLiteral("http://127.0.0.1:%1/secret-path?token=secret-token")
                       .arg(server.serverPort())));
    QTRY_VERIFY_WITH_TIMEOUT(!finished.isEmpty(), 5000);
    QVERIFY(finished.takeFirst().first().toBool());
    QCOMPARE(capture.messages(), QStringList {QStringLiteral("Qt request host: 127.0.0.1")});
}

QTEST_MAIN(HostDiagnosticsTest)

#include "HostDiagnosticsTest.moc"
