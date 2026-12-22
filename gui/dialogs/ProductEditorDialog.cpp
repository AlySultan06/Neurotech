#include "ProductEditorDialog.h"

#include "ImageResolver.h"
#include "RetroTheme.h"

#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
bool hasSeparator(const QString& text, const QString& forbidden) {
    for (const QChar c : forbidden) {
        if (text.contains(c)) {
            return true;
        }
    }
    return text.contains(QLatin1Char('\n'));
}
}

ProductEditorDialog::ProductEditorDialog(const QString& dir, const QStringList& categories, const Product* existing,
                                         QWidget* parent)
    : QDialog(parent), dataDir(dir) {
    setWindowTitle(existing ? QStringLiteral("Edit product") : QStringLiteral("Add product"));
    setMinimumSize(760, 560);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 12);
    root->addWidget(RetroTheme::sectionTitle(
        existing ? QStringLiteral("\u25A0 Edit product #%1").arg(QString::fromStdString(existing->getProductId()))
                 : QStringLiteral("\u25A0 Add a new product"),
        this));

    auto* body = new QHBoxLayout();
    body->setContentsMargins(14, 8, 14, 0);
    body->setSpacing(16);

    auto* left = new QVBoxLayout();
    auto* form = new QFormLayout();
    nameEdit = new QLineEdit(this);
    categoryBox = new QComboBox(this);
    categoryBox->setEditable(true);
    categoryBox->addItems(categories);
    priceSpin = new QDoubleSpinBox(this);
    priceSpin->setRange(0.0, 1000000.0);
    priceSpin->setDecimals(2);
    priceSpin->setPrefix(QStringLiteral("$"));
    stockSpin = new QSpinBox(this);
    stockSpin->setRange(0, 1000000);
    form->addRow(QStringLiteral("&Name:"), nameEdit);
    form->addRow(QStringLiteral("&Category:"), categoryBox);
    form->addRow(QStringLiteral("&Price:"), priceSpin);
    form->addRow(QStringLiteral("&Stock:"), stockSpin);
    left->addLayout(form);

    auto* specsGroup = new QLabel(QStringLiteral("Specifications (used by the compatibility checker):"), this);
    left->addWidget(specsGroup);
    specsTable = new QTableWidget(0, 2, this);
    specsTable->setHorizontalHeaderLabels({QStringLiteral("Property"), QStringLiteral("Value")});
    specsTable->verticalHeader()->hide();
    specsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    left->addWidget(specsTable, 1);
    auto* specButtons = new QHBoxLayout();
    auto* addSpec = new QPushButton(QStringLiteral("+ Add property"), this);
    auto* removeSpec = new QPushButton(QStringLiteral("\u2212 Remove"), this);
    specButtons->addWidget(addSpec);
    specButtons->addWidget(removeSpec);
    specButtons->addStretch();
    left->addLayout(specButtons);
    body->addLayout(left, 3);

    auto* right = new QVBoxLayout();
    right->addWidget(new QLabel(QStringLiteral("Images (first one is the cover):"), this));
    imageList = new QListWidget(this);
    imageList->setIconSize(QSize(96, 72));
    imageList->setMinimumWidth(240);
    right->addWidget(imageList, 1);
    auto* imageButtons = new QHBoxLayout();
    auto* addImg = new QPushButton(QStringLiteral("+ Add\u2026"), this);
    auto* removeImg = new QPushButton(QStringLiteral("\u2212"), this);
    auto* upImg = new QPushButton(QStringLiteral("\u25B2"), this);
    auto* downImg = new QPushButton(QStringLiteral("\u25BC"), this);
    for (QPushButton* b : {addImg, removeImg, upImg, downImg}) {
        imageButtons->addWidget(b);
    }
    right->addLayout(imageButtons);
    body->addLayout(right, 2);
    root->addLayout(body, 1);

    errorLabel = new QLabel(this);
    errorLabel->setStyleSheet(QStringLiteral("color:#C8102E; font-weight:bold; padding: 0 14px;"));
    errorLabel->setWordWrap(true);
    errorLabel->hide();
    root->addWidget(errorLabel);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    QPushButton* save = buttons->button(QDialogButtonBox::Save);
    save->setProperty("accent", true);
    save->style()->unpolish(save);
    save->style()->polish(save);
    buttons->setContentsMargins(14, 0, 14, 0);
    root->addWidget(buttons);

    if (existing != nullptr) {
        productId = QString::fromStdString(existing->getProductId());
        nameEdit->setText(QString::fromStdString(existing->getName()));
        categoryBox->setCurrentText(QString::fromStdString(existing->getCategory()));
        priceSpin->setValue(existing->getUnitPrice());
        stockSpin->setValue(existing->getStockQuantity());
        for (const auto& spec : existing->getSpecifications()) {
            addSpecRow(QString::fromStdString(spec.first), QString::fromStdString(spec.second));
        }
        for (const std::string& path : existing->getImgsPaths()) {
            addImageItem(QString::fromStdString(path));
        }
    } else {
        categoryBox->setCurrentText(QString());
    }

    connect(addSpec, &QPushButton::clicked, this, [this] {
        addSpecRow(QString(), QString());
        specsTable->editItem(specsTable->item(specsTable->rowCount() - 1, 0));
    });
    connect(removeSpec, &QPushButton::clicked, this, [this] {
        if (specsTable->currentRow() >= 0) {
            specsTable->removeRow(specsTable->currentRow());
        }
    });
    connect(addImg, &QPushButton::clicked, this, &ProductEditorDialog::addImage);
    connect(removeImg, &QPushButton::clicked, this, [this] { delete imageList->takeItem(imageList->currentRow()); });
    connect(upImg, &QPushButton::clicked, this, [this] { moveImage(-1); });
    connect(downImg, &QPushButton::clicked, this, [this] { moveImage(1); });
    connect(buttons, &QDialogButtonBox::accepted, this, &ProductEditorDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &ProductEditorDialog::reject);
}

void ProductEditorDialog::addSpecRow(const QString& key, const QString& value) {
    const int row = specsTable->rowCount();
    specsTable->insertRow(row);
    specsTable->setItem(row, 0, new QTableWidgetItem(key));
    specsTable->setItem(row, 1, new QTableWidgetItem(value));
}

void ProductEditorDialog::addImageItem(const QString& storedPath) {
    auto* item = new QListWidgetItem(QIcon(ImageResolver::load(storedPath, QSize(96, 72))),
                                     QFileInfo(storedPath).fileName(), imageList);
    item->setData(Qt::UserRole, storedPath);
    item->setToolTip(storedPath);
}

void ProductEditorDialog::addImage() {
    const QStringList files = QFileDialog::getOpenFileNames(
        this, QStringLiteral("Choose product images"), QString(),
        QStringLiteral("Images (*.png *.jpg *.jpeg *.bmp *.gif *.webp)"));
    if (files.isEmpty()) {
        return;
    }
    QDir dir(dataDir);
    if (!dir.mkpath(QStringLiteral("images"))) {
        RetroTheme::error(this, QStringLiteral("Image error"), QStringLiteral("Could not create the images folder."));
        return;
    }
    for (const QString& file : files) {
        QFileInfo info(file);
        QString base = info.completeBaseName();
        base.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]")), QStringLiteral("_"));
        const QString name = QStringLiteral("%1-%2.%3")
                                 .arg(QDateTime::currentMSecsSinceEpoch())
                                 .arg(base.left(40))
                                 .arg(info.suffix().toLower());
        const QString target = dir.filePath(QStringLiteral("images/") + name);
        if (!QFile::copy(file, target)) {
            RetroTheme::error(this, QStringLiteral("Image error"), QStringLiteral("Could not copy %1").arg(file));
            continue;
        }
        addImageItem(QStringLiteral("images/") + name);
    }
}

void ProductEditorDialog::moveImage(int delta) {
    const int row = imageList->currentRow();
    const int target = row + delta;
    if (row < 0 || target < 0 || target >= imageList->count()) {
        return;
    }
    QListWidgetItem* item = imageList->takeItem(row);
    imageList->insertItem(target, item);
    imageList->setCurrentRow(target);
}

void ProductEditorDialog::accept() {
    QString problem;
    const QString name = nameEdit->text().trimmed();
    const QString category = categoryBox->currentText().trimmed();
    if (name.isEmpty() || category.isEmpty()) {
        problem = QStringLiteral("Name and category are required.");
    } else if (hasSeparator(name, QStringLiteral("|")) || hasSeparator(category, QStringLiteral("|"))) {
        problem = QStringLiteral("Name and category cannot contain the | character.");
    }
    for (int row = 0; problem.isEmpty() && row < specsTable->rowCount(); ++row) {
        const QString key = specsTable->item(row, 0) ? specsTable->item(row, 0)->text().trimmed() : QString();
        const QString value = specsTable->item(row, 1) ? specsTable->item(row, 1)->text().trimmed() : QString();
        if (key.isEmpty() && value.isEmpty()) {
            continue;
        }
        if (key.isEmpty()) {
            problem = QStringLiteral("Every specification needs a property name (row %1).").arg(row + 1);
        } else if (hasSeparator(key, QStringLiteral("|;=")) || hasSeparator(value, QStringLiteral("|;"))) {
            problem = QStringLiteral("Specifications cannot contain | ; or = characters (row %1).").arg(row + 1);
        }
    }
    if (!problem.isEmpty()) {
        errorLabel->setText(QStringLiteral("\u26A0 ") + problem);
        errorLabel->show();
        return;
    }
    QDialog::accept();
}

Product ProductEditorDialog::product() const {
    std::map<std::string, std::string> specs;
    for (int row = 0; row < specsTable->rowCount(); ++row) {
        const QString key = specsTable->item(row, 0) ? specsTable->item(row, 0)->text().trimmed() : QString();
        const QString value = specsTable->item(row, 1) ? specsTable->item(row, 1)->text().trimmed() : QString();
        if (!key.isEmpty()) {
            specs[key.toStdString()] = value.toStdString();
        }
    }
    std::vector<std::string> images;
    for (int i = 0; i < imageList->count(); ++i) {
        images.push_back(imageList->item(i)->data(Qt::UserRole).toString().toStdString());
    }
    return Product(productId.toStdString(), nameEdit->text().trimmed().toStdString(),
                   categoryBox->currentText().trimmed().toStdString(), priceSpin->value(), stockSpin->value(), specs,
                   images);
}
