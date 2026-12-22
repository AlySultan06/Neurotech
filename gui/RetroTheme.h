#pragma once

#include <QColor>
#include <QPixmap>
#include <QString>

class QApplication;
class QWidget;
class QPushButton;
class QLabel;

namespace RetroTheme {
const QColor Red(200, 16, 46);
const QColor DarkRed(122, 0, 25);
const QColor Pink(244, 199, 206);
const QColor Face(255, 245, 246);

void apply(QApplication& app);
QPixmap checkerboard(int cell = 12);
QPixmap appIcon();

QLabel* pageTitle(const QString& text, QWidget* parent = nullptr);
QLabel* sectionTitle(const QString& text, QWidget* parent = nullptr);
QPushButton* accentButton(const QString& text, QWidget* parent = nullptr);
QPushButton* linkButton(const QString& text, QWidget* parent = nullptr);

void info(QWidget* parent, const QString& title, const QString& text);
void error(QWidget* parent, const QString& title, const QString& text);
bool confirm(QWidget* parent, const QString& title, const QString& text);

QString money(double value);
}
