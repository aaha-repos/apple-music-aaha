#include "ApplePage.h"

#include "NavigationPolicy.h"

#include <QWebEnginePermission>
#include <QWebEngineProfile>
#include <QWebEngineView>
#include <QTimer>

#include <utility>

ApplePage::ApplePage(QWebEngineProfile *profile,
                     std::function<void(const QUrl &)> openExternal,
                     QObject *parent)
    : QWebEnginePage(profile, parent), m_openExternal(std::move(openExternal))
{
    connect(this, &QWebEnginePage::permissionRequested, this,
            [](QWebEnginePermission permission) { permission.deny(); });
}

bool ApplePage::acceptNavigationRequest(const QUrl &url, NavigationType, bool isMainFrame)
{
    if (!isMainFrame)
        return true;

    switch (classifyTopLevelNavigation(url)) {
    case NavigationDisposition::InApp:
        if (m_isPopup && url.scheme() == QStringLiteral("https"))
            m_hasProviderNavigation = true;
        return true;
    case NavigationDisposition::External:
        if (m_openExternal)
            m_openExternal(url);
        closeOrphanPopup();
        return false;
    case NavigationDisposition::Block:
        closeOrphanPopup();
        return false;
    }
    return false;
}

QWebEnginePage *ApplePage::createWindow(WebWindowType)
{
    QWebEngineView *parentView = QWebEngineView::forPage(this);
    QWidget *owner = parentView ? parentView->window() : nullptr;
    auto *popupView = new QWebEngineView(owner);
    if (owner)
        popupView->setWindowFlag(Qt::Window);
    popupView->setAttribute(Qt::WA_DeleteOnClose);
    popupView->setWindowTitle(QStringLiteral("Apple Music"));
    popupView->resize(960, 720);

    auto *popupPage = new ApplePage(profile(), m_openExternal, popupView);
    popupPage->m_isPopup = true;
    popupView->setPage(popupPage);
    connect(popupPage, &QWebEnginePage::windowCloseRequested,
            popupView, &QWebEngineView::close);
    popupView->show();
    return popupPage;
}

void ApplePage::closeOrphanPopup()
{
    if (!m_isPopup || m_hasProviderNavigation)
        return;
    if (auto *popupView = QWebEngineView::forPage(this)) {
        // Defer destruction until Qt WebEngine finishes the navigation callback.
        QTimer::singleShot(0, popupView, [popupView] { popupView->close(); });
    }
}
