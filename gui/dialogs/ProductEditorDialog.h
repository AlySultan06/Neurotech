#pragma once

#include "models/Product.h"

#include <QDialog>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QSpinBox;
class QTableWidget;

class ProductEditorDialog : public QDialog {
    Q_OBJECT
public:
    ProductEditorDialog(const QString& dataDir, const QStringList& categories, const Product* existing,
                        QWidget* parent = nullptr);

    Product product() const;

protected:
    void accept() override;

private:
    void addSpecRow(const QString& key, const QString& value);
    void addImage();
    void addImageItem(const QString& storedPath);
    void moveImage(int delta);

    QString dataDir;
    QString productId;
    QLineEdit* nameEdit;
    QComboBox* categoryBox;
    QDoubleSpinBox* priceSpin;
    QSpinBox* stockSpin;
    QTableWidget* specsTable;
    QListWidget* imageList;
    QLabel* errorLabel;
};
