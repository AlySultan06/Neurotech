#pragma once

#include "Page.h"

class QLineEdit;
class QRadioButton;
class QLabel;

class LoginPage : public Page {
    Q_OBJECT
public:
    LoginPage(StoreBackend& store, Session& session, QWidget* parent = nullptr);
    void refresh() override;

private:
    void attemptLogin();

    QLineEdit* usernameEdit;
    QLineEdit* passwordEdit;
    QRadioButton* customerRadio;
    QRadioButton* adminRadio;
    QLabel* errorLabel;
};
