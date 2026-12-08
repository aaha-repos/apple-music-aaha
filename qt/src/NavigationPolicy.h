#pragma once

#include <QUrl>

enum class NavigationDisposition {
    InApp,
    External,
    Block,
};

NavigationDisposition classifyTopLevelNavigation(const QUrl &url);
