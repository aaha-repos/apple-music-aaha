#pragma once

#include <QMainWindow>

class QWebEngineProfile;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    enum class InitialPage {
        AppleMusic,
        BlankForSmoke,
    };

    explicit MainWindow(QWebEngineProfile *profile,
                        QWidget *parent = nullptr,
                        InitialPage initialPage = InitialPage::AppleMusic);

signals:
    void pageLoadFinished(bool success);
};
