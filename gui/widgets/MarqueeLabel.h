#pragma once

#include <QTimer>
#include <QWidget>

class MarqueeLabel : public QWidget {
    Q_OBJECT
public:
    explicit MarqueeLabel(const QString& text, QWidget* parent = nullptr);
    void setText(const QString& text);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    QString message;
    int offset = 0;
    QTimer timer;
};
