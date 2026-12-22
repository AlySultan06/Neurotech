#include "ImageResolver.h"

#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPainter>
#include <QPixmapCache>

#include <vector>
#include <string>

namespace {
QString dataDirectory;
}

void ImageResolver::setDataDir(const QString& dataDir) {
    dataDirectory = dataDir;
}

QString ImageResolver::dataDir() {
    return dataDirectory;
}

QString ImageResolver::resolve(const QString& storedPath) {
    if (storedPath.startsWith(":/") || QFileInfo(storedPath).isAbsolute()) {
        return storedPath;
    }
    return QDir(dataDirectory).filePath(storedPath);
}

QPixmap ImageResolver::placeholder(const QSize& size) {
    const QString key = QStringLiteral("placeholder-%1x%2").arg(size.width()).arg(size.height());
    QPixmap cached;
    if (QPixmapCache::find(key, &cached)) {
        return cached;
    }
    QPixmap pix(size);
    pix.fill(Qt::white);
    QPainter p(&pix);
    p.setPen(QPen(QColor(200, 16, 46, 60), 1));
    for (int x = -size.height(); x < size.width(); x += 8) {
        p.drawLine(x, size.height(), x + size.height(), 0);
    }
    p.setPen(QPen(QColor(200, 16, 46), 2));
    p.drawRect(1, 1, size.width() - 2, size.height() - 2);
    QFont f(QStringLiteral("VT323"));
    f.setPixelSize(qMax(12, size.height() / 6));
    p.setFont(f);
    p.drawText(pix.rect(), Qt::AlignCenter, QStringLiteral("NO IMAGE"));
    p.end();
    QPixmapCache::insert(key, pix);
    return pix;
}

QPixmap ImageResolver::load(const QString& storedPath, const QSize& size) {
    const QString path = resolve(storedPath);
    const QString key = QStringLiteral("%1@%2x%3").arg(path).arg(size.width()).arg(size.height());
    QPixmap cached;
    if (QPixmapCache::find(key, &cached)) {
        return cached;
    }
    QPixmap original(path);
    if (original.isNull()) {
        return placeholder(size);
    }
    QPixmap scaled = original.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QPixmap canvas(size);
    canvas.fill(Qt::white);
    QPainter p(&canvas);
    p.drawPixmap((size.width() - scaled.width()) / 2, (size.height() - scaled.height()) / 2, scaled);
    p.end();
    QPixmapCache::insert(key, canvas);
    return canvas;
}

QPixmap ImageResolver::firstImage(const std::vector<std::string>& paths, const QSize& size) {
    if (paths.empty()) {
        return placeholder(size);
    }
    return load(QString::fromStdString(paths.front()), size);
}
