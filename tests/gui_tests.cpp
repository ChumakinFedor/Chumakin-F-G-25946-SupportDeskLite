#include "main_window.h"

#include <QComboBox>
#include <QDir>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QProcess>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTest>
#include <QTimer>

using namespace supportdesk;

namespace {

void click(MainWindow& window, const char* name, const std::function<void(QDialog&)>& action = {}) {
    QPushButton* button = window.findChild<QPushButton*>(QString::fromLatin1(name));
    QVERIFY(button && button->isEnabled());
    if (action) {
        QTimer::singleShot(0, &window, [action] {
            QDialog* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            action(*dialog);
            if (dialog->isVisible()) {
                dialog->reject();
            }
        });
    }
    QTest::mouseClick(button, Qt::LeftButton);
}

void choose(QDialog& dialog, int index) {
    dialog.findChild<QComboBox*>()->setCurrentIndex(index);
    dialog.accept();
}

void expect_message(QDialog& dialog, const QString& text) {
    QMessageBox* message = qobject_cast<QMessageBox*>(&dialog);
    QVERIFY(message && message->text().contains(text));
}

}

class GuiTest : public QObject {
    Q_OBJECT

private slots:
    void workflow();
    void refusals();
    void startup();
};

void GuiTest::workflow() {
    TicketService service(":memory:");
    const qint64 first = service.add_agent("Олег", Category::Software);
    service.add_agent("Нина", Category::Hardware);
    for (const QString& subject : {QString("Первое автоназначение"), QString("Второе автоназначение")}) {
        service.create_ticket({"Автор", subject, "Описание", Category::Software});
    }
    MainWindow window(service);
    window.show();
    QTabWidget* tabs = window.findChild<QTabWidget*>("sections");
    QTest::mouseClick(tabs->tabBar(), Qt::LeftButton, Qt::NoModifier, tabs->tabBar()->tabRect(1).center());
    QCOMPARE(tabs->currentIndex(), 1);
    click(window, "agent_button", [](QDialog& dialog) {
        dialog.findChild<QLineEdit*>()->setText("Ирина");
        dialog.accept();
    });
    const qint64 second = service.read_agents().back().id();
    QCOMPARE(window.findChild<QTableWidget*>("agents_table")->item(2, 1)->text(), QString("Ирина"));
    tabs->setCurrentIndex(0);
    click(window, "create_button", [](QDialog& dialog) {
        const QList<QLineEdit*> fields = dialog.findChildren<QLineEdit*>();
        QCOMPARE(fields.size(), 2);
        fields[0]->setText("Автор");
        fields[1]->setText("<b>Сбой</b>");
        dialog.findChild<QPlainTextEdit*>()->setPlainText("Текст\nзаявки");
        dialog.accept();
    });
    QTableWidget* tickets = window.findChild<QTableWidget*>("tickets_table");
    QCOMPARE(tickets->rowCount(), 3);
    QCOMPARE(tickets->item(2, 1)->text(), QString("<b>Сбой</b>"));
    tickets->selectRow(2);
    click(window, "open_button", [](QDialog& dialog) {
        QMessageBox* details = qobject_cast<QMessageBox*>(&dialog);
        QVERIFY(details);
        QCOMPARE(details->textFormat(), Qt::PlainText);
        expect_message(dialog, "<b>Сбой</b>");
        expect_message(dialog, "Текст\nзаявки");
    });
    click(window, "assign_button", [](QDialog& dialog) { choose(dialog, 3); });
    QCOMPARE(service.read_tickets().back().agent_id(), second);
    QCOMPARE(tickets->item(2, 4)->text(), QString("Ирина"));
    for (int step = 0; step < 2; ++step) {
        tickets->selectRow(2);
        click(window, "status_button");
    }
    QCOMPARE(service.read_tickets().back().status(), TicketStatus::Closed);
    QCOMPARE(tickets->item(2, 3)->text(), QString("Закрыта"));
    tickets->selectRow(2);
    QVERIFY(!window.findChild<QPushButton*>("assign_button")->isEnabled());
    QVERIFY(!window.findChild<QPushButton*>("status_button")->isEnabled());

    tickets->selectRow(0);
    click(window, "assign_button", [](QDialog& dialog) { dialog.reject(); });
    QVERIFY(!service.read_tickets().front().agent_id());
    for (int strategy = 0; strategy < 2; ++strategy) {
        tickets->selectRow(strategy);
        click(window, "assign_button", [strategy](QDialog& dialog) { choose(dialog, strategy); });
    }
    QCOMPARE(service.read_tickets()[0].agent_id(), first);
    QCOMPARE(service.read_tickets()[1].agent_id(), second);
}

void GuiTest::refusals() {
    TicketService service(":memory:");
    service.create_ticket({"Автор", "Тема", "Описание", Category::Other});
    MainWindow window(service);
    window.show();
    click(window, "create_button", [](QDialog& dialog) { dialog.reject(); });
    QTableWidget* tickets = window.findChild<QTableWidget*>("tickets_table");
    QCOMPARE(tickets->rowCount(), 1);
    tickets->selectRow(0);
    click(window, "status_button", [](QDialog& dialog) {
        expect_message(dialog, "Операция не выполнена");
    });
    click(window, "assign_button", [](QDialog& dialog) {
        expect_message(dialog, "Нет подходящих");
    });
    QCOMPARE(service.read_tickets().size(), 1);
    QCOMPARE(service.read_tickets().front().status(), TicketStatus::New);

    QSqlQuery sql(QSqlDatabase::database(QSqlDatabase::connectionNames().front()));
    window.findChild<QTabWidget*>()->setCurrentIndex(1);
    click(window, "agent_button", [](QDialog& dialog) { dialog.reject(); });
    for (const QString& command : {QString("PRAGMA query_only=ON"), QString("DROP TABLE tickets")}) {
        QVERIFY(sql.exec(command));
        click(window, "agent_button", [&window, &command](QDialog& dialog) {
            QTimer::singleShot(0, &window, [&command] {
                QMessageBox* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                QVERIFY(message);
                expect_message(*message, command.startsWith("PRAGMA") ?
                               "Операция не выполнена" : "Не удалось обновить таблицы");
                message->accept();
            });
            dialog.findChild<QLineEdit*>()->setText("Тест");
            dialog.accept();
        });
        QCOMPARE(service.read_agents().size(), command.startsWith("PRAGMA") ? 0 : 1);
        QVERIFY(sql.exec("PRAGMA query_only=OFF"));
    }
    QCOMPARE(tickets->rowCount(), 1);
}

void GuiTest::startup() {
    const QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(QDir(dir.path()).mkdir("supportdesk-lite.sqlite"));
    const QString good = dir.filePath("valid");
    const QString probe = qEnvironmentVariable("LITE_STARTUP_PROBE");
    for (const QString& path : {good, dir.path(), probe, QString("")}) {
        QProcess app;
        QVERIFY(qputenv("SUPPORTDESK_LITE_DATA_DIR", path.toUtf8()));
        app.start(probe, QStringList{});
        QVERIFY(app.waitForFinished(3000));
        QCOMPARE(app.exitStatus(), QProcess::NormalExit);
        QCOMPARE(app.exitCode(), path == good ? 0 : 1);
    }
    QVERIFY(QDir(good).exists("supportdesk-lite.sqlite"));
}

QTEST_MAIN(GuiTest)
#include "gui_tests.moc"
