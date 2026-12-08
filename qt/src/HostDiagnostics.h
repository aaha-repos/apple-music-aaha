#pragma once

#include <QMutex>
#include <QSet>
#include <QWebEngineUrlRequestInterceptor>

class QUrl;
class QWebEngineUrlRequestInfo;

class HostDiagnostics final : public QWebEngineUrlRequestInterceptor {
public:
    explicit HostDiagnostics(QObject *parent = nullptr);

    static bool enabledFromEnvironment();
    void recordHost(const QUrl &url);
    void interceptRequest(QWebEngineUrlRequestInfo &info) override;

private:
    QMutex m_seenHostsMutex;
    QSet<QString> m_seenHosts;
};
