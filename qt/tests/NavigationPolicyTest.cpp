#include "NavigationPolicy.h"

#include <QTest>
#include <QUrl>

class NavigationPolicyTest : public QObject {
    Q_OBJECT

private slots:
    void trustedAppleHostsStayInApp_data();
    void trustedAppleHostsStayInApp();
    void safeExternalUrlsOpenExternally_data();
    void safeExternalUrlsOpenExternally();
    void lookalikesAndHttpAppleHostsOpenExternally_data();
    void lookalikesAndHttpAppleHostsOpenExternally();
    void unsafeSchemesAreBlocked_data();
    void unsafeSchemesAreBlocked();
    void invalidAndRelativeUrlsAreBlocked();
    void onlyAboutBlankStaysInternal();
};

void NavigationPolicyTest::trustedAppleHostsStayInApp_data()
{
    QTest::addColumn<QString>("url");
    QTest::newRow("apple apex") << QStringLiteral("https://apple.com/");
    QTest::newRow("music") << QStringLiteral("https://music.apple.com/");
    QTest::newRow("apple id") << QStringLiteral("https://appleid.apple.com/");
    QTest::newRow("nested apple") << QStringLiteral("https://nested.music.apple.com/");
    QTest::newRow("icloud apex") << QStringLiteral("https://icloud.com/");
    QTest::newRow("icloud subdomain") << QStringLiteral("https://www.icloud.com/");
    QTest::newRow("mixed case") << QStringLiteral("https://MUSIC.APPLE.COM/");
}

void NavigationPolicyTest::trustedAppleHostsStayInApp()
{
    QFETCH(QString, url);
    QCOMPARE(classifyTopLevelNavigation(QUrl(url)), NavigationDisposition::InApp);
}

void NavigationPolicyTest::safeExternalUrlsOpenExternally_data()
{
    QTest::addColumn<QString>("url");
    QTest::newRow("https") << QStringLiteral("https://example.org/");
    QTest::newRow("http") << QStringLiteral("http://example.org/");
    QTest::newRow("mailto") << QStringLiteral("mailto:help@example.org");
}

void NavigationPolicyTest::safeExternalUrlsOpenExternally()
{
    QFETCH(QString, url);
    QCOMPARE(classifyTopLevelNavigation(QUrl(url)), NavigationDisposition::External);
}

void NavigationPolicyTest::lookalikesAndHttpAppleHostsOpenExternally_data()
{
    QTest::addColumn<QString>("url");
    QTest::newRow("apple prefix") << QStringLiteral("https://notapple.com/");
    QTest::newRow("apple suffix lookalike") << QStringLiteral("https://music.apple.com.evil.test/");
    QTest::newRow("icloud suffix lookalike") << QStringLiteral("https://icloud.com.evil.test/");
    QTest::newRow("userinfo trick") << QStringLiteral("https://music.apple.com@evil.test/");
    QTest::newRow("http music") << QStringLiteral("http://music.apple.com/");
    QTest::newRow("http icloud") << QStringLiteral("http://icloud.com/");
}

void NavigationPolicyTest::lookalikesAndHttpAppleHostsOpenExternally()
{
    QFETCH(QString, url);
    QCOMPARE(classifyTopLevelNavigation(QUrl(url)), NavigationDisposition::External);
}

void NavigationPolicyTest::unsafeSchemesAreBlocked_data()
{
    QTest::addColumn<QString>("url");
    QTest::newRow("javascript") << QStringLiteral("javascript:alert(1)");
    QTest::newRow("data") << QStringLiteral("data:text/html,hello");
    QTest::newRow("file") << QStringLiteral("file:///etc/passwd");
    QTest::newRow("blob") << QStringLiteral("blob:https://music.apple.com/id");
    QTest::newRow("ftp") << QStringLiteral("ftp://example.org/");
    QTest::newRow("custom") << QStringLiteral("custom:open");
    QTest::newRow("other about") << QStringLiteral("about:config");
    QTest::newRow("about fragment") << QStringLiteral("about:blank#part");
}

void NavigationPolicyTest::unsafeSchemesAreBlocked()
{
    QFETCH(QString, url);
    QCOMPARE(classifyTopLevelNavigation(QUrl(url)), NavigationDisposition::Block);
}

void NavigationPolicyTest::invalidAndRelativeUrlsAreBlocked()
{
    QCOMPARE(classifyTopLevelNavigation(QUrl()), NavigationDisposition::Block);
    QCOMPARE(classifyTopLevelNavigation(QUrl(QStringLiteral("https://"))), NavigationDisposition::Block);
    QCOMPARE(classifyTopLevelNavigation(QUrl(QStringLiteral("music.apple.com/"))), NavigationDisposition::Block);
}

void NavigationPolicyTest::onlyAboutBlankStaysInternal()
{
    QCOMPARE(classifyTopLevelNavigation(QUrl(QStringLiteral("about:blank"))),
             NavigationDisposition::InApp);
}

QTEST_GUILESS_MAIN(NavigationPolicyTest)

#include "NavigationPolicyTest.moc"
