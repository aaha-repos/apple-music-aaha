#include "MainWindow.h"

#include "ApplePage.h"

#include <QDesktopServices>
#include <QWebEngineView>

MainWindow::MainWindow(QWebEngineProfile *profile, QWidget *parent, InitialPage initialPage)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Apple Music (Qt test build)"));
    resize(1200, 800);

    auto *view = new QWebEngineView(this);
    auto *page = new ApplePage(profile,
                               [](const QUrl &url) { QDesktopServices::openUrl(url); },
                               view);
    view->setPage(page);
    setCentralWidget(view);
    connect(view, &QWebEngineView::loadFinished, this, &MainWindow::pageLoadFinished);

    view->load(initialPage == InitialPage::BlankForSmoke
                   ? QUrl(QStringLiteral("about:blank"))
                   : QUrl(QStringLiteral("https://music.apple.com/")));
}
