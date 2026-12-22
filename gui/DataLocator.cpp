#include "DataLocator.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

static bool hasDataFolder(const QString& path) {
    return QFileInfo::exists(QDir(path).filePath(QStringLiteral("data/products.dat")));
}

QString DataLocator::findProjectDir() {
    const QString fromEnv = qEnvironmentVariable("NEUROTECH_HOME");
    if (!fromEnv.isEmpty() && hasDataFolder(fromEnv)) {
        return QDir(fromEnv).absolutePath();
    }

    QDir dir(QCoreApplication::applicationDirPath());
    for (int level = 0; level <= 4; ++level) {
        if (hasDataFolder(dir.path())) {
            return dir.absolutePath();
        }
        if (!dir.cdUp()) {
            break;
        }
    }
    return QString();
}
