#pragma once

#include "pages/Page.h"

#include <QMainWindow>
#include <QMap>
#include <QTimer>
#include <QVector>

class QButtonGroup;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QStackedWidget;
class Session;
class StoreBackend;
class CompatibilityPage;
class ProductDetailPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(StoreBackend& store, Session& session, QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void registerPage(PageId id, Page* page);
    void navigate(PageId id, bool remember = true);
    void goBack();
    void animateIn(QWidget* page);
    void rebuildNav();
    void onLoggedIn();
    void onLoggedOut();
    void showStatus(const QString& text, bool isError);
    void tickClock();

    StoreBackend& store;
    Session& session;

    QStackedWidget* stack;
    QMap<PageId, Page*> pages;
    QVector<PageId> history;
    PageId current = PageId::Login;
    ProductDetailPage* detailPage;
    CompatibilityPage* compatPage;

    QWidget* navBar;
    QHBoxLayout* navLayout;
    QButtonGroup* navGroup;
    QMap<PageId, QPushButton*> navButtons;
    QPushButton* backButton;
    QLabel* userLabel;
    QPushButton* logoutButton;

    QWidget* statusBarWidget;
    QLabel* statusUser;
    QLabel* statusMessageLabel;
    QLabel* statusClock;
    QTimer clockTimer;
    QTimer flashTimer;
    bool cursorOn = true;
};
