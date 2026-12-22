#include "ProductCard.h"

#include "ImageResolver.h"
#include "RetroTheme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

ProductCard::ProductCard(const Product& product, int quantityInCart, QWidget* parent)
    : QFrame(parent), id(QString::fromStdString(product.getProductId())) {
    setObjectName(QStringLiteral("ProductCard"));
    setAttribute(Qt::WA_Hover, true);
    setCursor(Qt::PointingHandCursor);
    setFixedWidth(210);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(4);

    auto* image = new QLabel(this);
    image->setPixmap(ImageResolver::firstImage(product.getImgsPaths(), QSize(190, 140)));
    image->setAlignment(Qt::AlignCenter);
    layout->addWidget(image);

    auto* name = new QLabel(QString::fromStdString(product.getName()), this);
    name->setObjectName(QStringLiteral("CardName"));
    name->setWordWrap(true);
    layout->addWidget(name);

    auto* category = new QLabel(QString::fromStdString(product.getCategory()) + QStringLiteral("  \u00B7  #") + id, this);
    category->setObjectName(QStringLiteral("PageSubtitle"));
    layout->addWidget(category);

    auto* row = new QHBoxLayout();
    auto* price = new QLabel(RetroTheme::money(product.getUnitPrice()), this);
    price->setObjectName(QStringLiteral("Price"));
    row->addWidget(price);
    row->addStretch();

    const int available = product.getStockQuantity() - quantityInCart;
    auto* badge = new QLabel(this);
    badge->setObjectName(QStringLiteral("Badge"));
    if (product.getStockQuantity() <= 0) {
        badge->setText(QStringLiteral("SOLD OUT"));
        badge->setProperty("kind", "out");
    } else if (product.getStockQuantity() <= 5) {
        badge->setText(QStringLiteral("ONLY %1 LEFT!").arg(product.getStockQuantity()));
        badge->setProperty("kind", "low");
    } else {
        badge->setText(QStringLiteral("IN STOCK"));
    }
    row->addWidget(badge);
    layout->addLayout(row);

    auto* buttons = new QHBoxLayout();
    auto* view = new QPushButton(QStringLiteral("Details"), this);
    auto* add = RetroTheme::accentButton(quantityInCart > 0 ? QStringLiteral("+1 (%1 in cart)").arg(quantityInCart)
                                                            : QStringLiteral("Add to cart"),
                                         this);
    add->setEnabled(available > 0);
    add->setToolTip(available > 0 ? QStringLiteral("Add one to your cart") : QStringLiteral("No more stock available"));
    buttons->addWidget(view);
    buttons->addWidget(add, 1);
    layout->addLayout(buttons);

    connect(view, &QPushButton::clicked, this, [this] { emit openRequested(id); });
    connect(add, &QPushButton::clicked, this, [this] { emit addToCartRequested(id); });
}

void ProductCard::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && rect().contains(event->position().toPoint())) {
        emit openRequested(id);
    }
    QFrame::mouseReleaseEvent(event);
}
