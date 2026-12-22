#pragma once

#include "Page.h"

class QLineEdit;
class QLabel;

class RegisterPage : public Page {
    Q_OBJECT
public:
    RegisterPage(StoreBackend& store, Session& session, QWidget* parent = nullptr);
    void refresh() override;

private:
    void submit();

    QLineEdit* nameEdit;
    QLineEdit* usernameEdit;
    QLineEdit* passwordEdit;
    QLineEdit* confirmEdit;
    QLabel* errorLabel;
};
