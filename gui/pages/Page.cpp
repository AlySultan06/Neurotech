#include "Page.h"

#include "ImageResolver.h"
#include "RetroTheme.h"
#include "Session.h"
#include "StoreBackend.h"

bool Page::persist() {
    if (!store.saveAll()) {
        RetroTheme::error(this, QStringLiteral("Save failed"),
                          QStringLiteral("The data files could not be written.\nFolder: %1")
                              .arg(ImageResolver::dataDir()));
        emit statusMessage(QStringLiteral("SAVE FAILED"), true);
        return false;
    }
    session.notifyDataChanged();
    return true;
}
