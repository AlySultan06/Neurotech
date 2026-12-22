#include "CompatibilityPage.h"

#include "ImageResolver.h"
#include "RetroTheme.h"
#include "Session.h"
#include "StoreBackend.h"

#include <QComboBox>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

#include <algorithm>

namespace {
const QSize PreviewSize(220, 160);
}

CompatibilityPage::CompatibilityPage(StoreBackend& store, Session& session, QWidget* parent)
    : Page(store, session, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 12, 18, 12);
    root->setSpacing(12);
    root->addWidget(RetroTheme::pageTitle(QStringLiteral("Compatibility Checker"), this));
    auto* subtitle = new QLabel(QStringLiteral("Will these two parts work together? Pick them and press CHECK."), this);
    subtitle->setObjectName(QStringLiteral("PageSubtitle"));
    root->addWidget(subtitle);

    auto makeSlot = [this](const QString& title, QComboBox*& box, QLabel*& image) {
        auto* panel = new QFrame(this);
        panel->setObjectName(QStringLiteral("Panel"));
        auto* layout = new QVBoxLayout(panel);
        layout->setContentsMargins(0, 0, 0, 10);
        layout->addWidget(RetroTheme::sectionTitle(title, panel));
        auto* inner = new QVBoxLayout();
        inner->setContentsMargins(10, 4, 10, 0);
        box = new QComboBox(panel);
        box->setIconSize(QSize(32, 24));
        inner->addWidget(box);
        image = new QLabel(panel);
        image->setAlignment(Qt::AlignCenter);
        image->setMinimumSize(PreviewSize);
        inner->addWidget(image);
        layout->addLayout(inner);
        return panel;
    };

    auto* pickers = new QHBoxLayout();
    pickers->addWidget(makeSlot(QStringLiteral("\u25A0 Part A"), firstBox, firstImage), 1);
    auto* plus = new QLabel(QStringLiteral("+"), this);
    plus->setObjectName(QStringLiteral("BigNumber"));
    pickers->addWidget(plus);
    pickers->addWidget(makeSlot(QStringLiteral("\u25A0 Part B"), secondBox, secondImage), 1);
    root->addLayout(pickers);

    auto* checkRow = new QHBoxLayout();
    checkRow->addStretch();
    auto* swap = new QPushButton(QStringLiteral("\u21C4 Swap"), this);
    auto* check = RetroTheme::accentButton(QStringLiteral("CHECK \u25BA"), this);
    check->setMinimumWidth(160);
    checkRow->addWidget(swap);
    checkRow->addWidget(check);
    checkRow->addStretch();
    root->addLayout(checkRow);

    resultPanel = new QFrame(this);
    resultPanel->setObjectName(QStringLiteral("ResultPanel"));
    auto* resultLayout = new QVBoxLayout(resultPanel);
    headline = new QLabel(QStringLiteral("READY"), resultPanel);
    headline->setObjectName(QStringLiteral("ResultHeadline"));
    headline->setAlignment(Qt::AlignCenter);
    detail = new QLabel(QStringLiteral("Choose two products above."), resultPanel);
    detail->setAlignment(Qt::AlignCenter);
    detail->setWordWrap(true);
    resultLayout->addWidget(headline);
    resultLayout->addWidget(detail);
    root->addWidget(resultPanel);

    rulesInfo = new QLabel(this);
    rulesInfo->setObjectName(QStringLiteral("PageSubtitle"));
    root->addWidget(rulesInfo);
    root->addStretch();

    connect(firstBox, &QComboBox::currentIndexChanged, this, [this] { updatePreview(firstBox, firstImage); });
    connect(secondBox, &QComboBox::currentIndexChanged, this, [this] { updatePreview(secondBox, secondImage); });
    connect(check, &QPushButton::clicked, this, &CompatibilityPage::runCheck);
    connect(swap, &QPushButton::clicked, this, [this] {
        const QString a = firstBox->currentData().toString();
        const QString b = secondBox->currentData().toString();
        firstBox->setCurrentIndex(firstBox->findData(b));
        secondBox->setCurrentIndex(secondBox->findData(a));
    });
}

void CompatibilityPage::fillBox(QComboBox* box, const QString& keepId) {
    QSignalBlocker block(box);
    box->clear();
    std::vector<Product> products = store.catalog().getAllProducts();
    std::sort(products.begin(), products.end(), [](const Product& a, const Product& b) {
        return QString::fromStdString(a.getProductId()).toInt() < QString::fromStdString(b.getProductId()).toInt();
    });
    for (const Product& product : products) {
        const QString id = QString::fromStdString(product.getProductId());
        box->addItem(QIcon(ImageResolver::firstImage(product.getImgsPaths(), QSize(32, 24))),
                     QStringLiteral("#%1  %2  (%3)")
                         .arg(id, QString::fromStdString(product.getName()),
                              QString::fromStdString(product.getCategory())),
                     id);
    }
    const int index = box->findData(keepId);
    box->setCurrentIndex(index >= 0 ? index : 0);
}

void CompatibilityPage::refresh() {
    const QString a = firstBox->currentData().toString();
    const QString b = secondBox->currentData().toString();
    fillBox(firstBox, a);
    fillBox(secondBox, b);
    if (b.isEmpty() && secondBox->count() > 1) {
        secondBox->setCurrentIndex(1);
    }
    updatePreview(firstBox, firstImage);
    updatePreview(secondBox, secondImage);
    rulesInfo->setText(store.compatibility().hasLoadedRules()
                           ? QStringLiteral("Rules loaded from compatibility.dat")
                           : QStringLiteral("\u26A0 No compatibility rules are loaded."));
}

void CompatibilityPage::preselect(const QString& productId) {
    refresh();
    const int index = firstBox->findData(productId);
    if (index >= 0) {
        firstBox->setCurrentIndex(index);
    }
    setResult(QString(), QStringLiteral("READY"), QStringLiteral("Now choose Part B and press CHECK."));
}

void CompatibilityPage::updatePreview(QComboBox* box, QLabel* image) {
    const Product* product = store.catalog().findProduct(box->currentData().toString().toStdString());
    image->setPixmap(product ? ImageResolver::firstImage(product->getImgsPaths(), PreviewSize)
                             : ImageResolver::placeholder(PreviewSize));
}

void CompatibilityPage::runCheck() {
    const QString a = firstBox->currentData().toString();
    const QString b = secondBox->currentData().toString();
    if (a.isEmpty() || b.isEmpty()) {
        return;
    }
    if (a == b) {
        setResult(QStringLiteral("fail"), QStringLiteral("SAME PART"), QStringLiteral("Pick two different products."));
        return;
    }
    std::string reason;
    const bool ok = store.compatibility().checkCompatibility(a.toStdString(), b.toStdString(), reason);
    const QString text = QString::fromStdString(reason);
    if (ok) {
        setResult(QStringLiteral("pass"), QStringLiteral("\u2714 COMPATIBLE"), text);
    } else if (text.startsWith(QStringLiteral("Cannot check"))) {
        setResult(QStringLiteral("fail"), QStringLiteral("? CANNOT TELL"), text);
    } else {
        setResult(QStringLiteral("fail"), QStringLiteral("\u2716 INCOMPATIBLE"), text);
    }
    emit statusMessage(ok ? QStringLiteral("COMPATIBLE") : QStringLiteral("NOT COMPATIBLE"), !ok);
}

void CompatibilityPage::setResult(const QString& state, const QString& head, const QString& text) {
    resultPanel->setProperty("state", state);
    resultPanel->style()->unpolish(resultPanel);
    resultPanel->style()->polish(resultPanel);
    headline->setText(head);
    headline->setStyleSheet(state == QStringLiteral("pass")   ? QStringLiteral("color:#007A00;")
                            : state == QStringLiteral("fail") ? QStringLiteral("color:#C8102E;")
                                                              : QString());
    detail->setText(text);

    auto* effect = new QGraphicsOpacityEffect(resultPanel);
    resultPanel->setGraphicsEffect(effect);
    auto* fade = new QPropertyAnimation(effect, "opacity", resultPanel);
    fade->setDuration(260);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    connect(fade, &QPropertyAnimation::finished, resultPanel, [this] { resultPanel->setGraphicsEffect(nullptr); });
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}
