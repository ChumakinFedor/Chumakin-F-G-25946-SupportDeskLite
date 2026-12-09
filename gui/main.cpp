#include "main_window.h"
#include "ticket_service.h"

#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>

#include <stdexcept>

int main(int argc, char** argv) {
    QApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("SupportDeskLite"));
    application.setApplicationDisplayName(QStringLiteral("SupportDesk Lite"));

    try {
        const QString directory = qEnvironmentVariable("SUPPORTDESK_LITE_DATA_DIR",
            QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
        if (directory.isEmpty() || !QDir().mkpath(directory)) {
            throw std::runtime_error("Не удалось создать папку данных SupportDesk Lite.");
        }
        supportdesk::TicketService service(QDir(directory).filePath(QStringLiteral("supportdesk-lite.sqlite")));
        supportdesk::MainWindow window(service);
        window.show();
        return application.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, QStringLiteral("Не удалось открыть базу SupportDesk Lite"),
                              QString::fromUtf8(error.what()));
        return 1;
    }
}
