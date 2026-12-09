#include <QApplication>
#include <QTimer>

static void finish_startup() {
    QTimer::singleShot(0, &QApplication::closeAllWindows);
}

Q_COREAPP_STARTUP_FUNCTION(finish_startup)
