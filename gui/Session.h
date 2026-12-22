#pragma once

#include "CustomerCheckout.h"

#include <QObject>
#include <QString>
#include <vector>

class Session : public QObject {
    Q_OBJECT
public:
    enum class Role { None, Customer, Admin };

    explicit Session(QObject* parent = nullptr);

    Role role() const { return currentRole; }
    QString userId() const { return currentUserId; }
    QString displayName() const { return currentName; }
    bool isCustomer() const { return currentRole == Role::Customer; }
    bool isAdmin() const { return currentRole == Role::Admin; }

    void logIn(Role role, const QString& userId, const QString& name);
    void logOut();

    const std::vector<CustomerCheckout::CartItem>& cart() const { return cartItems; }
    int quantityInCart(const QString& productId) const;
    void addToCart(const QString& productId, int quantity);
    void setCartQuantity(const QString& productId, int quantity);
    void clearCart();

    void notifyDataChanged();

signals:
    void loggedIn();
    void loggedOut();
    void cartChanged();
    void dataChanged();

private:
    Role currentRole = Role::None;
    QString currentUserId;
    QString currentName;
    std::vector<CustomerCheckout::CartItem> cartItems;
};
