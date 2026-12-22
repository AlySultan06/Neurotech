#pragma once

#include <QWidget>
#include <string>
#include <vector>

class QLabel;
class QHBoxLayout;
class QPushButton;

class ImageGallery : public QWidget {
    Q_OBJECT
public:
    explicit ImageGallery(QWidget* parent = nullptr);
    void setImages(const std::vector<std::string>& paths);

private:
    void show(int index);

    QLabel* mainImage;
    QWidget* thumbStrip;
    QHBoxLayout* thumbLayout;
    std::vector<std::string> images;
    std::vector<QPushButton*> thumbs;
};
