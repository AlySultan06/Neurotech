#include "LoginPage.h"

#include "RetroTheme.h"
#include "Session.h"
#include "StoreBackend.h"
#include "models/Admin.h"
#include "models/Customer.h"

#include <QButtonGroup>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

LoginPage::LoginPage(StoreBackend& store, Session& session, QWidget* parent) : Page(store, session, parent) {
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setBrush(QPalette::Window, QBrush(RetroTheme::checkerboard(16)));
    setPalette(pal);

    auto* outer = new QVBoxLayout(this);
    outer->addStretch();
    auto* row = new QHBoxLayout();
    row->addStretch();

    auto* box = new QFrame(this);
    box->setObjectName(QStringLiteral("Panel"));
    box->setFixedWidth(440);
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 18);
    layout->setSpacing(10);

    layout->addWidget(RetroTheme::sectionTitle(QStringLiteral("\u25A0 Welcome to NEUROTECH 98"), box));

    auto* body = new QVBoxLayout();
    body->setContentsMargins(22, 6, 22, 0);
    body->setSpacing(10);

    auto* intro = new QLabel(QStringLiteral("Please sign in to continue shopping for the hottest PC parts on the net!"), box);
    intro->setWordWrap(true);
    body->addWidget(intro);

    auto* form = new QFormLayout();
    usernameEdit = new QLineEdit(box);
    usernameEdit->setPlaceholderText(QStringLiteral("username"));
    passwordEdit = new QLineEdit(box);
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setPlaceholderText(QStringLiteral("password"));
    form->addRow(QStringLiteral("&User name:"), usernameEdit);
    form->addRow(QStringLiteral("&Password:"), passwordEdit);
    body->addLayout(form);

    auto* roleRow = new QHBoxLayout();
    customerRadio = new QRadioButton(QStringLiteral("Customer"), box);
    adminRadio = new QRadioButton(QStringLiteral("Store admin"), box);
    customerRadio->setChecked(true);
    auto* group = new QButtonGroup(box);
    group->addButton(customerRadio);
    group->addButton(adminRadio);
    roleRow->addWidget(new QLabel(QStringLiteral("Sign in as:"), box));
    roleRow->addWidget(customerRadio);
    roleRow->addWidget(adminRadio);
    roleRow->addStretch();
    body->addLayout(roleRow);

    errorLabel = new QLabel(box);
    errorLabel->setStyleSheet(QStringLiteral("color:#C8102E; font-weight:bold;"));
    errorLabel->hide();
    body->addWidget(errorLabel);

    auto* buttons = new QHBoxLayout();
    auto* registerLink = RetroTheme::linkButton(QStringLiteral("New here? Register an account"), box);
    auto* loginButton = RetroTheme::accentButton(QStringLiteral("Sign in \u25BA"), box);
    loginButton->setDefault(true);
    buttons->addWidget(registerLink);
    buttons->addStretch();
    buttons->addWidget(loginButton);
    body->addLayout(buttons);

    auto* hint = new QLabel(QStringLiteral("Demo: mohamed / 1234  \u00B7  admin / admin123"), box);
    hint->setObjectName(QStringLiteral("PageSubtitle"));
    body->addWidget(hint);

    layout->addLayout(body);
    row->addWidget(box);
    row->addStretch();
    outer->addLayout(row);
    outer->addStretch();

    connect(loginButton, &QPushButton::clicked, this, &LoginPage::attemptLogin);
    connect(passwordEdit, &QLineEdit::returnPressed, this, &LoginPage::attemptLogin);
    connect(usernameEdit, &QLineEdit::returnPressed, passwordEdit, qOverload<>(&QWidget::setFocus));
    connect(registerLink, &QPushButton::clicked, this, [this] { emit navigateRequested(PageId::Register); });
}

void LoginPage::refresh() {
    passwordEdit->clear();
    errorLabel->hide();
    usernameEdit->setFocus();
}

void LoginPage::attemptLogin() {
    const std::string username = usernameEdit->text().trimmed().toStdString();
    const std::string password = passwordEdit->text().toStdString();
    if (username.empty() || password.empty()) {
        errorLabel->setText(QStringLiteral("\u26A0 Enter both a user name and a password."));
        errorLabel->show();
        return;
    }

    if (adminRadio->isChecked()) {
        const Admin* admin = store.checkout().authenticateAdmin(username, password);
        if (admin != nullptr) {
            session.logIn(Session::Role::Admin, QString::fromStdString(admin->getUserId()),
                          QString::fromStdString(admin->getName()));
            return;
        }
    } else {
        const Customer* customer = store.checkout().authenticateCustomer(username, password);
        if (customer != nullptr) {
            session.logIn(Session::Role::Customer, QString::fromStdString(customer->getUserId()),
                          QString::fromStdString(customer->getName()));
            return;
        }
    }
    errorLabel->setText(QStringLiteral("\u26A0 Wrong user name or password."));
    errorLabel->show();
    passwordEdit->selectAll();
    passwordEdit->setFocus();
    emit statusMessage(QStringLiteral("ACCESS DENIED"), true);
}
