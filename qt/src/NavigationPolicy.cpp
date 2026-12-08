#include "NavigationPolicy.h"

#include <QString>

namespace {

bool isHostOrSubdomain(const QString &host, const QString &domain)
{
    return host == domain || host.endsWith(QLatin1Char('.') + domain);
}

} // namespace

NavigationDisposition classifyTopLevelNavigation(const QUrl &url)
{
    if (!url.isValid() || url.isRelative()) {
        return NavigationDisposition::Block;
    }

    if (url.toString(QUrl::FullyEncoded) == QStringLiteral("about:blank")) {
        return NavigationDisposition::InApp;
    }

    const QString scheme = url.scheme().toLower();
    if (scheme == QStringLiteral("http") || scheme == QStringLiteral("https")) {
        const QString host = url.host().toLower();
        if (host.isEmpty()) {
            return NavigationDisposition::Block;
        }

        if (scheme == QStringLiteral("https")
            && (isHostOrSubdomain(host, QStringLiteral("apple.com"))
                || isHostOrSubdomain(host, QStringLiteral("icloud.com")))) {
            return NavigationDisposition::InApp;
        }

        return NavigationDisposition::External;
    }

    if (scheme == QStringLiteral("mailto")) {
        return NavigationDisposition::External;
    }

    return NavigationDisposition::Block;
}
