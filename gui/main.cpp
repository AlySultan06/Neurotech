#include "DataLocator.h"
#include "ImageResolver.h"
#include "MainWindow.h"
#include "RetroTheme.h"
#include "Session.h"
#include "StoreBackend.h"

#include <QApplication>
#include <QDir>
#include <QMessageBox>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Neurotech"));
    RetroTheme::apply(app);

    const QString projectDir = DataLocator::findProjectDir();
    if (projectDir.isEmpty()) {
        QMessageBox::critical(nullptr, QStringLiteral("Neurotech"),
                              QStringLiteral("The data folder could not be found.\n\n"
                                             "Keep the 'data' folder next to the program (or in a parent folder), "
                                             "or set NEUROTECH_HOME to the folder that contains 'data'."));
        return 1;
    }
    QDir::setCurrent(projectDir);
    ImageResolver::setDataDir(QDir(projectDir).filePath(QStringLiteral("data")));

    StoreBackend store;
    std::string problems;
    if (!store.loadAll(problems)) {
        QMessageBox::warning(nullptr, QStringLiteral("Neurotech"),
                             QStringLiteral("Some data could not be loaded:\n\n%1\nFolder: %2")
                                 .arg(QString::fromStdString(problems), projectDir));
    }

    Session session;
    MainWindow window(store, session);
    window.show();
    return app.exec();
}
