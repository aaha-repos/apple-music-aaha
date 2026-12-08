#include "ApplePage.h"
#include "MainWindow.h"

#include <QPointer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QWebEnginePermission>
#include <QWebEngineProfile>
#include <QWebEngineView>

#include <vector>

namespace {

class TestApplePage : public ApplePage {
public:
    using ApplePage::ApplePage;
    using ApplePage::acceptNavigationRequest;
    using ApplePage::createWindow;
};

} // namespace

class ApplePageTest : public QObject {
    Q_OBJECT

private slots:
    void usesSuppliedProfile();
    void untrustedTopLevelNavigationLeavesThePage();
    void safeExternalNavigationCallsInjectedOpener();
    void unsafeSchemeIsDeniedWithoutOpening();
    void popupUsesSameProfileAndNavigationPolicy();
    void permissionsAreDeniedByDefault();
    void blankWindowLoadsWithSuppliedProfile();
};

void ApplePageTest::usesSuppliedProfile()
{
    QTemporaryDir root;
    QVERIFY(root.isValid());
    QWebEngineProfile profile(QStringLiteral("page-test"));
    profile.setPersistentStoragePath(root.filePath(QStringLiteral("storage")));
    profile.setCachePath(root.filePath(QStringLiteral("cache")));

    TestApplePage page(&profile, [](const QUrl &) {});
    QCOMPARE(page.profile(), &profile);
}

void ApplePageTest::untrustedTopLevelNavigationLeavesThePage()
{
    QWebEngineProfile profile;
    TestApplePage page(&profile, [](const QUrl &) {});

    QVERIFY(!page.acceptNavigationRequest(QUrl(QStringLiteral("https://example.org/")),
                                          QWebEnginePage::NavigationTypeLinkClicked, true));
    QVERIFY(page.acceptNavigationRequest(QUrl(QStringLiteral("https://music.apple.com/")),
                                         QWebEnginePage::NavigationTypeLinkClicked, true));
    QVERIFY(page.acceptNavigationRequest(QUrl(QStringLiteral("https://appleid.apple.com/")),
                                         QWebEnginePage::NavigationTypeLinkClicked, true));
    QVERIFY(page.acceptNavigationRequest(QUrl(QStringLiteral("https://www.icloud.com/")),
                                         QWebEnginePage::NavigationTypeLinkClicked, true));
    QVERIFY(page.acceptNavigationRequest(QUrl(QStringLiteral("https://example.org/")),
                                         QWebEnginePage::NavigationTypeOther, false));
}

void ApplePageTest::safeExternalNavigationCallsInjectedOpener()
{
    QWebEngineProfile profile;
    std::vector<QUrl> opened;
    TestApplePage page(&profile, [&opened](const QUrl &url) { opened.push_back(url); });
    const QUrl link(QStringLiteral("https://example.org/help?source=music"));

    QVERIFY(!page.acceptNavigationRequest(link, QWebEnginePage::NavigationTypeLinkClicked, true));
    QCOMPARE(opened.size(), size_t(1));
    QCOMPARE(opened.front(), link);
}

void ApplePageTest::unsafeSchemeIsDeniedWithoutOpening()
{
    QWebEngineProfile profile;
    std::vector<QUrl> opened;
    TestApplePage page(&profile, [&opened](const QUrl &url) { opened.push_back(url); });

    QVERIFY(!page.acceptNavigationRequest(QUrl(QStringLiteral("javascript:alert(1)")),
                                          QWebEnginePage::NavigationTypeLinkClicked, true));
    QVERIFY(!page.acceptNavigationRequest(QUrl(QStringLiteral("file:///etc/passwd")),
                                          QWebEnginePage::NavigationTypeLinkClicked, true));
    QVERIFY(!page.acceptNavigationRequest(QUrl(QStringLiteral("https://")),
                                          QWebEnginePage::NavigationTypeLinkClicked, true));
    QVERIFY(opened.empty());
}

void ApplePageTest::popupUsesSameProfileAndNavigationPolicy()
{
    QWebEngineProfile profile;
    std::vector<QUrl> opened;
    QWebEngineView hostView;
    auto *page = new TestApplePage(&profile,
                                   [&opened](const QUrl &url) { opened.push_back(url); },
                                   &hostView);
    hostView.setPage(page);
    hostView.show();

    QWebEnginePage *popup = page->createWindow(QWebEnginePage::WebBrowserWindow);
    QVERIFY(popup != nullptr);
    QCOMPARE(popup->profile(), &profile);
    QPointer<QWebEngineView> popupView = QWebEngineView::forPage(popup);
    QVERIFY(popupView);
    QVERIFY(popupView->isWindow());
    QCOMPARE(popupView->parentWidget(), &hostView);

    const QUrl external(QStringLiteral("https://example.org/from-popup"));
    popup->load(external);
    QTRY_COMPARE(opened.size(), size_t(1));
    QCOMPARE(opened.front(), external);
    popupView->close();
    QTRY_VERIFY(popupView.isNull());
}

void ApplePageTest::permissionsAreDeniedByDefault()
{
    QWebEngineProfile profile;
    TestApplePage page(&profile, [](const QUrl &) {});
    const QUrl origin(QStringLiteral("https://music.apple.com"));
    const auto permission = profile.queryPermission(
        origin, QWebEnginePermission::PermissionType::Notifications);
    QCOMPARE(permission.state(), QWebEnginePermission::State::Ask);

    page.permissionRequested(permission);
    QCOMPARE(permission.state(), QWebEnginePermission::State::Denied);
}

void ApplePageTest::blankWindowLoadsWithSuppliedProfile()
{
    QWebEngineProfile profile;
    MainWindow window(&profile, nullptr, MainWindow::InitialPage::BlankForSmoke);
    auto *view = window.findChild<QWebEngineView *>();
    QVERIFY(view != nullptr);
    QCOMPARE(view->page()->profile(), &profile);
    QSignalSpy finished(view, &QWebEngineView::loadFinished);
    window.show();
    QTRY_VERIFY(!finished.isEmpty());
    QVERIFY(finished.takeFirst().first().toBool());
    QCOMPARE(view->url(), QUrl(QStringLiteral("about:blank")));
}

QTEST_MAIN(ApplePageTest)

#include "ApplePageTest.moc"
