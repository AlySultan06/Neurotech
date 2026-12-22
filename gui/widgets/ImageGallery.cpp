#include "ImageGallery.h"

#include "ImageResolver.h"

#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
const QSize MainSize(380, 300);
const QSize ThumbSize(64, 50);
}

ImageGallery::ImageGallery(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    mainImage = new QLabel(this);
    mainImage->setObjectName(QStringLiteral("Panel"));
    mainImage->setAlignment(Qt::AlignCenter);
    mainImage->setFixedSize(MainSize + QSize(12, 12));
    layout->addWidget(mainImage);

    thumbStrip = new QWidget(this);
    thumbLayout = new QHBoxLayout(thumbStrip);
    thumbLayout->setContentsMargins(0, 0, 0, 0);
    thumbLayout->setSpacing(6);
    layout->addWidget(thumbStrip);
    layout->addStretch();
}

void ImageGallery::setImages(const std::vector<std::string>& paths) {
    images = paths;
    for (QPushButton* thumb : thumbs) {
        thumb->deleteLater();
    }
    thumbs.clear();

    if (images.empty()) {
        mainImage->setPixmap(ImageResolver::placeholder(MainSize));
        thumbStrip->hide();
        return;
    }
    for (size_t i = 0; i < images.size(); ++i) {
        auto* thumb = new QPushButton(thumbStrip);
        thumb->setCheckable(true);
        thumb->setIcon(QIcon(ImageResolver::load(QString::fromStdString(images[i]), ThumbSize)));
        thumb->setIconSize(ThumbSize);
        thumb->setCursor(Qt::PointingHandCursor);
        connect(thumb, &QPushButton::clicked, this, [this, i] { show(static_cast<int>(i)); });
        thumbLayout->addWidget(thumb);
        thumbs.push_back(thumb);
    }
    thumbLayout->addStretch();
    thumbStrip->setVisible(images.size() > 1);
    show(0);
}

void ImageGallery::show(int index) {
    if (index < 0 || index >= static_cast<int>(images.size())) {
        return;
    }
    for (size_t i = 0; i < thumbs.size(); ++i) {
        thumbs[i]->setChecked(static_cast<int>(i) == index);
    }
    mainImage->setPixmap(ImageResolver::load(QString::fromStdString(images[static_cast<size_t>(index)]), MainSize));

    auto* effect = new QGraphicsOpacityEffect(mainImage);
    mainImage->setGraphicsEffect(effect);
    auto* fade = new QPropertyAnimation(effect, "opacity", mainImage);
    fade->setDuration(220);
    fade->setStartValue(0.2);
    fade->setEndValue(1.0);
    connect(fade, &QPropertyAnimation::finished, mainImage, [this] { mainImage->setGraphicsEffect(nullptr); });
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}
