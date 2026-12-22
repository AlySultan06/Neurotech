#pragma once

#include "Page.h"

class QComboBox;
class QFrame;
class QLabel;

class CompatibilityPage : public Page {
    Q_OBJECT
public:
    CompatibilityPage(StoreBackend& store, Session& session, QWidget* parent = nullptr);
    void refresh() override;
    void preselect(const QString& productId);

private:
    void fillBox(QComboBox* box, const QString& keepId);
    void updatePreview(QComboBox* box, QLabel* image);
    void runCheck();
    void setResult(const QString& state, const QString& headline, const QString& detail);

    QComboBox* firstBox;
    QComboBox* secondBox;
    QLabel* firstImage;
    QLabel* secondImage;
    QFrame* resultPanel;
    QLabel* headline;
    QLabel* detail;
    QLabel* rulesInfo;
};
