#include "WebEngineGuard.h"

#include <QByteArray>

bool enforceWebEngineBoundary()
{
    // Qt 6.11.2 skips automatic CDM discovery when --widevine-path is nonempty.
    // /dev/null is not a directory, so this child path cannot contain a CDM.
    return qputenv("QTWEBENGINE_CHROMIUM_FLAGS",
                   QByteArrayLiteral("--widevine-path=/dev/null/aaha-widevine-disabled"))
        && qunsetenv("QTWEBENGINE_DISABLE_SANDBOX")
        && qunsetenv("QTWEBENGINE_REMOTE_DEBUGGING");
}
