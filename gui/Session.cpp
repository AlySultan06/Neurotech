#include "Session.h"

Session::Session(QObject* parent) : QObject(parent) {}

void Session::logIn(Role role, const QString& userId, const QString& name) {
    currentRole = role;
    currentUserId = userId;
    currentName = name;
    cartItems.clear();
    emit loggedIn();
    emit cartChanged();
}

void Session::logOut() {
    currentRole = Role::None;
    currentUserId.clear();
    currentName.clear();
    cartItems.clear();
    emit cartChanged();
    emit loggedOut();
}

int Session::quantityInCart(const QString& productId) const {
    for (const auto& item : cartItems) {
        if (item.productId == productId.toStdString()) {
            return item.quantity;
        }
    }
    return 0;
}

void Session::addToCart(const QString& productId, int quantity) {
    if (quantity <= 0) {
        return;
    }
    for (auto& item : cartItems) {
        if (item.productId == productId.toStdString()) {
            item.quantity += quantity;
            emit cartChanged();
            return;
        }
    }
    cartItems.push_back({productId.toStdString(), quantity});
    emit cartChanged();
}

void Session::setCartQuantity(const QString& productId, int quantity) {
    for (size_t i = 0; i < cartItems.size(); ++i) {
        if (cartItems[i].productId == productId.toStdString()) {
            if (quantity <= 0) {
                cartItems.erase(cartItems.begin() + static_cast<long>(i));
            } else {
                cartItems[i].quantity = quantity;
            }
            emit cartChanged();
            return;
        }
    }
}

void Session::clearCart() {
    cartItems.clear();
    emit cartChanged();
}

void Session::notifyDataChanged() {
    emit dataChanged();
}
