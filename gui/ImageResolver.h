#pragma once

#include <QPixmap>
#include <QSize>
#include <QString>

namespace ImageResolver {
void setDataDir(const QString& dataDir);
QString dataDir();
QString resolve(const QString& storedPath);
QPixmap load(const QString& storedPath, const QSize& size);
QPixmap firstImage(const std::vector<std::string>& paths, const QSize& size);
QPixmap placeholder(const QSize& size);
}
