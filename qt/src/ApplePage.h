#pragma once

#include <QWebEnginePage>

#include <functional>

class QWebEngineProfile;

class ApplePage : public QWebEnginePage {
public:
    ApplePage(QWebEngineProfile *profile,
              std::function<void(const QUrl &)> openExternal,
              QObject *parent = nullptr);

protected:
    bool acceptNavigationRequest(const QUrl &url, NavigationType type, bool isMainFrame) override;
    QWebEnginePage *createWindow(WebWindowType type) override;

private:
    void closeOrphanPopup();

    std::function<void(const QUrl &)> m_openExternal;
    bool m_isPopup = false;
    bool m_hasProviderNavigation = false;
};
