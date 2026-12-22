#include "MainWindow.h"

#include "RetroTheme.h"
#include "Session.h"
#include "StoreBackend.h"
#include "pages/AdminCatalogPage.h"
#include "pages/AdminReportsPage.h"
#include "pages/CompatibilityPage.h"
#include "pages/LoginPage.h"
#include "pages/OrdersPage.h"
#include "pages/ProductDetailPage.h"
#include "pages/RegisterPage.h"
#include "pages/ShopPage.h"

#include <QButtonGroup>
#include <QCloseEvent>
#include <QDateTime>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMessageBox>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QStackedWidget>
#include <QStyle>
#include <QVBoxLayout>

MainWindow::MainWindow(StoreBackend& store, Session& session, QWidget* parent)
    : QMainWindow(parent), store(store), session(session) {
    setWindowTitle(QStringLiteral("NEUROTECH 98 \u2014 Computer Components Store"));
    resize(1200, 780);
    setMinimumSize(980, 640);

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* titleBar = new QWidget(central);
    titleBar->setObjectName(QStringLiteral("TitleBar"));
    titleBar->setAttribute(Qt::WA_StyledBackground, true);
    auto* titleLayout = new QHBoxLayout(titleBar);
    titleLayout->setContentsMargins(16, 6, 16, 6);
    auto* icon = new QLabel(titleBar);
    icon->setPixmap(RetroTheme::appIcon().scaled(40, 40, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    auto* logo = new QLabel(QStringLiteral("NEUROTECH 98"), titleBar);
    logo->setObjectName(QStringLiteral("TitleLogo"));
    auto* slogan = new QLabel(QStringLiteral("-= computer components superstore =-"), titleBar);
    slogan->setObjectName(QStringLiteral("TitleSlogan"));
    userLabel = new QLabel(titleBar);
    userLabel->setObjectName(QStringLiteral("TitleSlogan"));
    logoutButton = new QPushButton(QStringLiteral("Log out"), titleBar);
    titleLayout->addWidget(icon);
    titleLayout->addWidget(logo);
    titleLayout->addSpacing(10);
    titleLayout->addWidget(slogan, 0, Qt::AlignBottom);
    titleLayout->addStretch();
    titleLayout->addWidget(userLabel);
    titleLayout->addSpacing(10);
    titleLayout->addWidget(logoutButton);
    root->addWidget(titleBar);

    navBar = new QWidget(central);
    navBar->setObjectName(QStringLiteral("NavBar"));
    navBar->setAttribute(Qt::WA_StyledBackground, true);
    navLayout = new QHBoxLayout(navBar);
    navLayout->setContentsMargins(12, 5, 12, 5);
    navLayout->setSpacing(6);
    navGroup = new QButtonGroup(this);
    navGroup->setExclusive(true);
    backButton = new QPushButton(QStringLiteral("\u25C4 Back"), navBar);
    backButton->setObjectName(QStringLiteral("NavButton"));
    backButton->setToolTip(QStringLiteral("Go back (Esc)"));
    root->addWidget(navBar);

    stack = new QStackedWidget(central);
    root->addWidget(stack, 1);

    registerPage(PageId::Login, new LoginPage(store, session, stack));
    registerPage(PageId::Register, new RegisterPage(store, session, stack));
    registerPage(PageId::Shop, new ShopPage(store, session, stack));
    detailPage = new ProductDetailPage(store, session, stack);
    registerPage(PageId::ProductDetail, detailPage);
    registerPage(PageId::Orders, new OrdersPage(store, session, stack));
    compatPage = new CompatibilityPage(store, session, stack);
    registerPage(PageId::Compatibility, compatPage);
    registerPage(PageId::AdminCatalog, new AdminCatalogPage(store, session, stack));
    registerPage(PageId::AdminReports, new AdminReportsPage(store, session, stack));

    statusBarWidget = new QWidget(central);
    statusBarWidget->setObjectName(QStringLiteral("StatusBar"));
    statusBarWidget->setAttribute(Qt::WA_StyledBackground, true);
    auto* statusLayout = new QHBoxLayout(statusBarWidget);
    statusLayout->setContentsMargins(6, 3, 6, 3);
    statusUser = new QLabel(statusBarWidget);
    statusMessageLabel = new QLabel(statusBarWidget);
    statusClock = new QLabel(statusBarWidget);
    for (QLabel* cell : {statusUser, statusMessageLabel, statusClock}) {
        cell->setObjectName(QStringLiteral("StatusCell"));
    }
    statusLayout->addWidget(statusUser);
    statusLayout->addWidget(statusMessageLabel, 1);
    statusLayout->addWidget(statusClock);
    root->addWidget(statusBarWidget);

    setCentralWidget(central);

    connect(backButton, &QPushButton::clicked, this, &MainWindow::goBack);
    connect(logoutButton, &QPushButton::clicked, this, [this] {
        if (!this->session.cart().empty() &&
            !RetroTheme::confirm(this, QStringLiteral("Log out"),
                                 QStringLiteral("Your cart is not empty. Log out anyway?"))) {
            return;
        }
        this->session.logOut();
    });
    connect(&session, &Session::loggedIn, this, &MainWindow::onLoggedIn);
    connect(&session, &Session::loggedOut, this, &MainWindow::onLoggedOut);
    connect(&session, &Session::dataChanged, this, [this] { pages[current]->refresh(); });
    connect(&session, &Session::cartChanged, this, &MainWindow::rebuildNav);

    clockTimer.setInterval(500);
    connect(&clockTimer, &QTimer::timeout, this, &MainWindow::tickClock);
    clockTimer.start();
    flashTimer.setSingleShot(true);
    connect(&flashTimer, &QTimer::timeout, this, [this] {
        statusBarWidget->setProperty("flash", QVariant());
        statusBarWidget->style()->unpolish(statusBarWidget);
        statusBarWidget->style()->polish(statusBarWidget);
        for (QLabel* cell : statusBarWidget->findChildren<QLabel*>()) {
            cell->style()->unpolish(cell);
            cell->style()->polish(cell);
        }
    });

    onLoggedOut();
    tickClock();
}

void MainWindow::registerPage(PageId id, Page* page) {
    pages.insert(id, page);
    stack->addWidget(page);
    connect(page, &Page::navigateRequested, this, [this](PageId target) { navigate(target); });
    connect(page, &Page::statusMessage, this, &MainWindow::showStatus);
    connect(page, &Page::openProductRequested, this, [this](const QString& productId) {
        detailPage->setProduct(productId);
        navigate(PageId::ProductDetail);
    });
    connect(page, &Page::compatibilityRequested, this, [this](const QString& productId) {
        navigate(PageId::Compatibility);
        compatPage->preselect(productId);
    });
}

void MainWindow::navigate(PageId id, bool remember) {
    if (remember && id != current) {
        history.append(current);
        if (history.size() > 30) {
            history.removeFirst();
        }
    }
    current = id;
    Page* page = pages[id];
    page->refresh();
    const bool changed = stack->currentWidget() != page;
    stack->setCurrentWidget(page);
    if (changed) {
        animateIn(page);
    }
    if (navButtons.contains(id)) {
        navButtons[id]->setChecked(true);
    } else if (QAbstractButton* checked = navGroup->checkedButton()) {
        navGroup->setExclusive(false);
        checked->setChecked(id == PageId::ProductDetail && checked == navButtons.value(PageId::Shop));
        navGroup->setExclusive(true);
    }
    const bool loggedIn = session.role() != Session::Role::None;
    backButton->setEnabled(loggedIn && !history.isEmpty() && history.last() != PageId::Login);
}

void MainWindow::goBack() {
    while (!history.isEmpty()) {
        const PageId previous = history.takeLast();
        if (previous == current) {
            continue;
        }
        if (session.role() != Session::Role::None &&
            (previous == PageId::Login || previous == PageId::Register)) {
            continue;
        }
        navigate(previous, false);
        return;
    }
}

void MainWindow::animateIn(QWidget* page) {
    auto* effect = new QGraphicsOpacityEffect(page);
    page->setGraphicsEffect(effect);
    auto* group = new QParallelAnimationGroup(page);

    auto* fade = new QPropertyAnimation(effect, "opacity", group);
    fade->setDuration(240);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    group->addAnimation(fade);

    const QPoint end = page->pos();
    auto* slide = new QPropertyAnimation(page, "pos", group);
    slide->setDuration(240);
    slide->setStartValue(end + QPoint(36, 0));
    slide->setEndValue(end);
    slide->setEasingCurve(QEasingCurve::OutCubic);
    group->addAnimation(slide);

    connect(group, &QParallelAnimationGroup::finished, page, [page] { page->setGraphicsEffect(nullptr); });
    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::rebuildNav() {
    for (QPushButton* button : navButtons) {
        navGroup->removeButton(button);
        button->deleteLater();
    }
    navButtons.clear();
    while (QLayoutItem* item = navLayout->takeAt(0)) {
        delete item;
    }

    const bool loggedIn = session.role() != Session::Role::None;
    navBar->setVisible(loggedIn);
    logoutButton->setVisible(loggedIn);
    if (!loggedIn) {
        return;
    }

    auto add = [this](PageId id, const QString& text) {
        auto* button = new QPushButton(text, navBar);
        button->setObjectName(QStringLiteral("NavButton"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        navGroup->addButton(button);
        navLayout->addWidget(button);
        navButtons.insert(id, button);
        connect(button, &QPushButton::clicked, this, [this, id] { navigate(id); });
    };

    navLayout->addWidget(backButton);
    navLayout->addSpacing(14);
    if (session.isCustomer()) {
        int items = 0;
        for (const auto& line : session.cart()) {
            items += line.quantity;
        }
        add(PageId::Shop, items > 0 ? QStringLiteral("\u2302 Shop  [cart: %1]").arg(items) : QStringLiteral("\u2302 Shop"));
        add(PageId::Orders, QStringLiteral("\u2263 My Orders"));
        add(PageId::Compatibility, QStringLiteral("\u2699 Compatibility"));
    } else {
        add(PageId::AdminCatalog, QStringLiteral("\u2263 Catalog"));
        add(PageId::AdminReports, QStringLiteral("\u2261 Reports"));
        add(PageId::Compatibility, QStringLiteral("\u2699 Compatibility"));
    }
    navLayout->addStretch();
    if (navButtons.contains(current)) {
        navButtons[current]->setChecked(true);
    } else if (current == PageId::ProductDetail && navButtons.contains(PageId::Shop)) {
        navButtons[PageId::Shop]->setChecked(true);
    }
}

void MainWindow::onLoggedIn() {
    history.clear();
    const QString role = session.isAdmin() ? QStringLiteral("ADMIN") : QStringLiteral("CUSTOMER");
    userLabel->setText(QStringLiteral("%1 \u00B7 %2").arg(session.displayName(), role));
    statusUser->setText(QStringLiteral("\u263A %1 (%2)").arg(session.displayName(), session.userId()));
    rebuildNav();
    navigate(session.isAdmin() ? PageId::AdminCatalog : PageId::Shop, false);
    showStatus(QStringLiteral("WELCOME, %1!").arg(session.displayName().toUpper()), false);
}

void MainWindow::onLoggedOut() {
    history.clear();
    userLabel->clear();
    statusUser->setText(QStringLiteral("\u263A Guest"));
    rebuildNav();
    navigate(PageId::Login, false);
    showStatus(QStringLiteral("READY"), false);
}

void MainWindow::showStatus(const QString& text, bool isError) {
    statusMessageLabel->setText(QStringLiteral("> ") + text);
    if (isError) {
        statusBarWidget->setProperty("flash", "error");
        statusBarWidget->style()->unpolish(statusBarWidget);
        statusBarWidget->style()->polish(statusBarWidget);
        for (QLabel* cell : statusBarWidget->findChildren<QLabel*>()) {
            cell->style()->unpolish(cell);
            cell->style()->polish(cell);
        }
        flashTimer.start(1200);
    }
}

void MainWindow::tickClock() {
    cursorOn = !cursorOn;
    statusClock->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd dd MMM  hh:mm")) +
                         (cursorOn ? QStringLiteral(" \u2588") : QStringLiteral("  ")));
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape && session.role() != Session::Role::None) {
        goBack();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (!store.saveAll()) {
        QMessageBox box(QMessageBox::Warning, QStringLiteral("Save failed"),
                        QStringLiteral("Some data could not be saved. Quit anyway?"),
                        QMessageBox::Yes | QMessageBox::No, this);
        if (box.exec() != QMessageBox::Yes) {
            event->ignore();
            return;
        }
    }
    event->accept();
}
