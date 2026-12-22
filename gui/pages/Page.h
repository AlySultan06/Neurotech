#pragma once

#include <QWidget>

class StoreBackend;
class Session;

enum class PageId {
    Login,
    Register,
    Shop,
    ProductDetail,
    Orders,
    Compatibility,
    AdminCatalog,
    AdminReports
};

class Page : public QWidget {
    Q_OBJECT
public:
    Page(StoreBackend& store, Session& session, QWidget* parent = nullptr)
        : QWidget(parent), store(store), session(session) {}

    virtual void refresh() {}

signals:
    void navigateRequested(PageId page);
    void openProductRequested(const QString& productId);
    void compatibilityRequested(const QString& productId);
    void statusMessage(const QString& text, bool isError);

protected:
    bool persist();

    StoreBackend& store;
    Session& session;
};
