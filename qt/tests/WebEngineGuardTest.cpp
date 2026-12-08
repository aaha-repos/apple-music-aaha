#include "WebEngineGuard.h"

#include <QFileInfo>
#include <QTest>

namespace {

class RestoreEnvironment {
public:
    explicit RestoreEnvironment(const char *name)
        : name(name), wasSet(qEnvironmentVariableIsSet(name)), previous(qgetenv(name))
    {
    }

    ~RestoreEnvironment()
    {
        if (wasSet)
            qputenv(name, previous);
        else
            qunsetenv(name);
    }

private:
    const char *name;
    bool wasSet;
    QByteArray previous;
};

} // namespace

class WebEngineGuardTest : public QObject {
    Q_OBJECT

private slots:
    void overridesInheritedWidevineAndChromiumFlags();
    void clearsSandboxAndRemoteDebuggingOverrides();
};

void WebEngineGuardTest::overridesInheritedWidevineAndChromiumFlags()
{
    RestoreEnvironment restoreFlags("QTWEBENGINE_CHROMIUM_FLAGS");
    qputenv("QTWEBENGINE_CHROMIUM_FLAGS",
            "--widevine-path=/dev/null/aaha-inherited-unapproved-cdm --no-sandbox");

    QVERIFY(enforceWebEngineBoundary());
    QCOMPARE(qgetenv("QTWEBENGINE_CHROMIUM_FLAGS"),
             QByteArray("--widevine-path=/dev/null/aaha-widevine-disabled"));
    QVERIFY(!QFileInfo::exists(QStringLiteral("/dev/null/aaha-widevine-disabled")));
}

void WebEngineGuardTest::clearsSandboxAndRemoteDebuggingOverrides()
{
    RestoreEnvironment restoreFlags("QTWEBENGINE_CHROMIUM_FLAGS");
    RestoreEnvironment restoreSandbox("QTWEBENGINE_DISABLE_SANDBOX");
    RestoreEnvironment restoreDebugging("QTWEBENGINE_REMOTE_DEBUGGING");
    qputenv("QTWEBENGINE_DISABLE_SANDBOX", "1");
    qputenv("QTWEBENGINE_REMOTE_DEBUGGING", "9222");

    QVERIFY(enforceWebEngineBoundary());
    QVERIFY(!qEnvironmentVariableIsSet("QTWEBENGINE_DISABLE_SANDBOX"));
    QVERIFY(!qEnvironmentVariableIsSet("QTWEBENGINE_REMOTE_DEBUGGING"));
}

QTEST_GUILESS_MAIN(WebEngineGuardTest)

#include "WebEngineGuardTest.moc"
