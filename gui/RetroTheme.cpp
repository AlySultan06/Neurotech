#include "RetroTheme.h"

#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>

void RetroTheme::apply(QApplication& app) {
    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/VT323-Regular.ttf"));

    QFile qss(QStringLiteral(":/theme/retro.qss"));
    if (qss.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));
    }
    app.setWindowIcon(QIcon(appIcon()));
}

QPixmap RetroTheme::checkerboard(int cell) {
    QPixmap pix(cell * 2, cell * 2);
    pix.fill(Qt::white);
    QPainter p(&pix);
    p.fillRect(0, 0, cell, cell, QColor(255, 236, 239));
    p.fillRect(cell, cell, cell, cell, QColor(255, 236, 239));
    return pix;
}

QPixmap RetroTheme::appIcon() {
    QPixmap pix(64, 64);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.fillRect(4, 4, 58, 58, DarkRed);
    p.fillRect(2, 2, 56, 56, Red);
    p.setPen(QPen(Qt::white, 3));
    p.drawRect(6, 6, 48, 48);
    QFont f(QStringLiteral("VT323"));
    f.setPixelSize(52);
    p.setFont(f);
    p.drawText(QRect(2, 0, 56, 58), Qt::AlignCenter, QStringLiteral("N"));
    return pix;
}

QLabel* RetroTheme::pageTitle(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("PageTitle"));
    return label;
}

QLabel* RetroTheme::sectionTitle(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("SectionTitle"));
    return label;
}

QPushButton* RetroTheme::accentButton(const QString& text, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setProperty("accent", true);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QPushButton* RetroTheme::linkButton(const QString& text, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setProperty("link", true);
    button->setCursor(Qt::PointingHandCursor);
    button->setFlat(true);
    return button;
}

void RetroTheme::info(QWidget* parent, const QString& title, const QString& text) {
    QMessageBox box(QMessageBox::Information, title, text, QMessageBox::Ok, parent);
    box.exec();
}

void RetroTheme::error(QWidget* parent, const QString& title, const QString& text) {
    QMessageBox box(QMessageBox::Critical, title, text, QMessageBox::Ok, parent);
    QApplication::beep();
    box.exec();
}

bool RetroTheme::confirm(QWidget* parent, const QString& title, const QString& text) {
    QMessageBox box(QMessageBox::Question, title, text, QMessageBox::Yes | QMessageBox::No, parent);
    box.setDefaultButton(QMessageBox::No);
    return box.exec() == QMessageBox::Yes;
}

QString RetroTheme::money(double value) {
    return QStringLiteral("$%1").arg(value, 0, 'f', 2);
}
