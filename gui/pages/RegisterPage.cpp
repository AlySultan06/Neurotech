#include "RegisterPage.h"

#include "RetroTheme.h"
#include "Session.h"
#include "StoreBackend.h"

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QVBoxLayout>

RegisterPage::RegisterPage(StoreBackend& store, Session& session, QWidget* parent) : Page(store, session, parent) {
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
    box->setFixedWidth(460);
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 18);
    layout->addWidget(RetroTheme::sectionTitle(QStringLiteral("\u25A0 New customer registration"), box));

    auto* body = new QVBoxLayout();
    body->setContentsMargins(22, 6, 22, 0);
    body->setSpacing(10);

    auto* form = new QFormLayout();
    nameEdit = new QLineEdit(box);
    usernameEdit = new QLineEdit(box);
    passwordEdit = new QLineEdit(box);
    confirmEdit = new QLineEdit(box);
    passwordEdit->setEchoMode(QLineEdit::Password);
    confirmEdit->setEchoMode(QLineEdit::Password);
    form->addRow(QStringLiteral("Full &name:"), nameEdit);
    form->addRow(QStringLiteral("&User name:"), usernameEdit);
    form->addRow(QStringLiteral("&Password:"), passwordEdit);
    form->addRow(QStringLiteral("&Confirm:"), confirmEdit);
    body->addLayout(form);

    errorLabel = new QLabel(box);
    errorLabel->setWordWrap(true);
    errorLabel->setStyleSheet(QStringLiteral("color:#C8102E; font-weight:bold;"));
    errorLabel->hide();
    body->addWidget(errorLabel);

    auto* buttons = new QHBoxLayout();
    auto* back = new QPushButton(QStringLiteral("\u25C4 Back to sign in"), box);
    auto* create = RetroTheme::accentButton(QStringLiteral("Create account"), box);
    create->setDefault(true);
    buttons->addWidget(back);
    buttons->addStretch();
    buttons->addWidget(create);
    body->addLayout(buttons);
    layout->addLayout(body);

    row->addWidget(box);
    row->addStretch();
    outer->addLayout(row);
    outer->addStretch();

    connect(back, &QPushButton::clicked, this, [this] { emit navigateRequested(PageId::Login); });
    connect(create, &QPushButton::clicked, this, &RegisterPage::submit);
    connect(confirmEdit, &QLineEdit::returnPressed, this, &RegisterPage::submit);
}

void RegisterPage::refresh() {
    for (QLineEdit* edit : {nameEdit, usernameEdit, passwordEdit, confirmEdit}) {
        edit->clear();
    }
    errorLabel->hide();
    nameEdit->setFocus();
}

void RegisterPage::submit() {
    const QString name = nameEdit->text().trimmed();
    const QString username = usernameEdit->text().trimmed();
    const QString password = passwordEdit->text();

    QString problem;
    if (name.isEmpty() || username.isEmpty() || password.isEmpty()) {
        problem = QStringLiteral("All fields are required.");
    } else if (username.contains(QLatin1Char(' ')) || username.contains(QLatin1Char(','))) {
        problem = QStringLiteral("User name cannot contain spaces or commas.");
    } else if (password != confirmEdit->text()) {
        problem = QStringLiteral("The two passwords do not match.");
    }
    if (!problem.isEmpty()) {
        errorLabel->setText(QStringLiteral("\u26A0 ") + problem);
        errorLabel->show();
        return;
    }

    const QString result = QString::fromStdString(
        store.checkout().registerCustomer(name.toStdString(), username.toStdString(), password.toStdString()));
    if (!result.startsWith(QStringLiteral("Registration successful"))) {
        errorLabel->setText(QStringLiteral("\u26A0 ") + result);
        errorLabel->show();
        return;
    }
    if (!persist()) {
        return;
    }
    RetroTheme::info(this, QStringLiteral("Welcome aboard!"), result + QStringLiteral("\n\nYou can now sign in."));
    emit statusMessage(QStringLiteral("ACCOUNT CREATED"), false);
    emit navigateRequested(PageId::Login);
}
