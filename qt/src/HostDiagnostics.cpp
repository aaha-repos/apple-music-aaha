#include "HostDiagnostics.h"

#include <QDebug>
#include <QMutexLocker>
#include <QUrl>
#include <QWebEngineUrlRequestInfo>

HostDiagnostics::HostDiagnostics(QObject *parent) : QWebEngineUrlRequestInterceptor(parent) {}

bool HostDiagnostics::enabledFromEnvironment()
{
    return qEnvironmentVariable("AAHA_QT_NETWORK_AUDIT") == QLatin1String("1");
}

void HostDiagnostics::recordHost(const QUrl &url)
{
    if (!url.isValid())
        return;

    const QString scheme = url.scheme().toLower();
    if (scheme != QLatin1String("http") && scheme != QLatin1String("https"))
        return;

    QString host = url.host(QUrl::FullyEncoded).toLower();
    while (host.endsWith(QLatin1Char('.')))
        host.chop(1);
    if (host.isEmpty())
        return;

    {
        QMutexLocker lock(&m_seenHostsMutex);
        if (m_seenHosts.contains(host))
            return;
        m_seenHosts.insert(host);
    }

    qInfo().noquote() << "Qt request host:" << host;
}

void HostDiagnostics::interceptRequest(QWebEngineUrlRequestInfo &info)
{
    recordHost(info.requestUrl());
}
