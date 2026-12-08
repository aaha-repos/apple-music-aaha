#include "HostDiagnostics.h"
#include "MainWindow.h"
#include "ProfileFactory.h"
#include "WebEngineGuard.h"

#include <QApplication>
#include <QDebug>
#include <QWebEngineProfile>

#include <memory>

int main(int argc, char *argv[])
{
    if (!enforceWebEngineBoundary()) {
        qCritical() << "Cannot enforce Qt WebEngine startup boundary";
        return 1;
    }

    QApplication app(argc, argv);
    const bool smokeAboutBlank = app.arguments().contains(QStringLiteral("--smoke-about-blank"));

    QString error;
    const auto paths = resolveProfilePaths(&error);
    if (!paths) {
        qCritical().noquote() << error;
        return 1;
    }

    // The profile does not own the interceptor; keep it alive until after the profile.
    std::unique_ptr<HostDiagnostics> hostDiagnostics;
    std::unique_ptr<QWebEngineProfile> profile(createPersistentProfile(*paths, nullptr));
    if (!profile) {
        qCritical() << "Cannot initialize Qt profile";
        return 1;
    }

    if (HostDiagnostics::enabledFromEnvironment()) {
        hostDiagnostics = std::make_unique<HostDiagnostics>();
        profile->setUrlRequestInterceptor(hostDiagnostics.get());
    }

    MainWindow window(profile.get(), nullptr,
                      smokeAboutBlank ? MainWindow::InitialPage::BlankForSmoke
                                      : MainWindow::InitialPage::AppleMusic);
    if (smokeAboutBlank) {
        QObject::connect(&window, &MainWindow::pageLoadFinished, &app,
                         [&app](bool success) { app.exit(success ? 0 : 1); });
    }
    window.show();
    return app.exec();
}
