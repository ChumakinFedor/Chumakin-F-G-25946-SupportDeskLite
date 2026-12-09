#include "main_window.h"
#include "ui_main_window.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextDocument>

#include <stdexcept>
#include <utility>

namespace supportdesk {
namespace {

const QStringList categories{"Программное обеспечение", "Оборудование", "Сеть и интернет",
                             "Учётные записи и доступ", "Прочее"};
const QStringList statuses{"Новая", "Назначена", "В работе", "Закрыта"};

void configure_table(QTableWidget* table, const QStringList& columns) {
    table->setColumnCount(static_cast<int>(columns.size()));
    table->setHorizontalHeaderLabels(columns);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
}

void add_row(QTableWidget* table, const QStringList& cells) {
    const int row = table->rowCount();
    table->insertRow(row);
    for (int column = 0; column < cells.size(); ++column) {
        table->setItem(row, column, new QTableWidgetItem(cells[column]));
    }
}

QPushButton* add_button(QHBoxLayout* row, const char* name, const QString& label) {
    QPushButton* button = new QPushButton(label, row->parentWidget());
    button->setObjectName(QString::fromLatin1(name));
    row->addWidget(button);
    return button;
}

bool submit(QDialog& dialog, QFormLayout& form, const QString& title) {
    dialog.setWindowTitle(title);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form.addRow(&buttons);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    return dialog.exec() == QDialog::Accepted;
}

void inform(QWidget* parent, const QString& title, const QString& text) {
    QMessageBox dialog(QMessageBox::Information, {}, title + "\n\n" + text, QMessageBox::Ok, parent);
    dialog.setTextFormat(Qt::PlainText);
    dialog.exec();
}

}

MainWindow::MainWindow(TicketService& service, QWidget* parent)
    : QMainWindow(parent), service_(service) {
    Ui::MainWindow ui;
    ui.setupUi(this);
    tickets_table_ = ui.tickets_table;
    agents_table_ = ui.agents_table;
    configure_table(tickets_table_, {"Номер", "Тема", "Категория", "Статус", "Исполнитель"});
    configure_table(agents_table_, {"Номер", "Имя", "Специализация"});
    agents_table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tickets_table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    tickets_table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    QPushButton* const create_button = add_button(ui.tickets_actions, "create_button", "Создать");
    QPushButton* const open_button = add_button(ui.tickets_actions, "open_button", "Открыть");
    QPushButton* const assign_button = add_button(ui.tickets_actions, "assign_button", "Назначить");
    QPushButton* const status_button = add_button(ui.tickets_actions, "status_button", "Изменить статус");
    QPushButton* const agent_button = add_button(ui.agents_actions, "agent_button", "Добавить");
    ui.agents_actions->addStretch();
    for (QPushButton* button : {open_button, assign_button, status_button}) {
        button->setEnabled(false);
    }
    connect(create_button, &QPushButton::clicked, this, &MainWindow::create_ticket);
    connect(open_button, &QPushButton::clicked, this, &MainWindow::open_ticket);
    connect(assign_button, &QPushButton::clicked, this, &MainWindow::assign_ticket);
    connect(status_button, &QPushButton::clicked, this, &MainWindow::change_status);
    connect(agent_button, &QPushButton::clicked, this, &MainWindow::add_agent);
    connect(tickets_table_, &QTableWidget::itemSelectionChanged, this, [this, open_button, assign_button, status_button] {
        const Ticket* ticket = selected_ticket();
        open_button->setEnabled(ticket != nullptr);
        const bool active = ticket && ticket->status() != TicketStatus::Closed;
        assign_button->setEnabled(active);
        status_button->setEnabled(active);
    });
    refresh();
}

void MainWindow::refresh() {
    try {
        std::vector<Ticket> tickets = service_.read_tickets();
        agents_ = service_.read_agents();
        tickets_ = std::move(tickets);
    } catch (const std::exception& error) {
        inform(this, "Не удалось обновить таблицы", QString::fromUtf8(error.what()));
        return;
    }
    tickets_table_->setRowCount(0);
    agents_table_->setRowCount(0);
    for (const Ticket& ticket : tickets_) {
        add_row(tickets_table_, {QString::number(ticket.id()), ticket.fields().subject,
                categories.at(static_cast<int>(ticket.fields().category)),
                statuses.at(static_cast<int>(ticket.status())), agent_label(ticket.agent_id())});
    }
    for (const SupportAgent& agent : agents_) {
        add_row(agents_table_, {QString::number(agent.id()), agent.name(),
                categories.at(static_cast<int>(agent.specialization()))});
    }
}

void MainWindow::write(const std::function<void()>& operation) {
    try {
        operation();
    } catch (const std::exception& error) {
        inform(this, "Операция не выполнена", QString::fromUtf8(error.what()));
        return;
    }
    refresh();
}

const Ticket* MainWindow::selected_ticket() const {
    const QList<QTableWidgetItem*> selected = tickets_table_->selectedItems();
    if (selected.isEmpty()) {
        return nullptr;
    }
    const qint64 id = tickets_table_->item(selected.front()->row(), 0)->text().toLongLong();
    for (const Ticket& ticket : tickets_) {
        if (ticket.id() == id) {
            return &ticket;
        }
    }
    return nullptr;
}

QString MainWindow::agent_label(std::optional<qint64> id) const {
    for (const SupportAgent& agent : agents_) {
        if (agent.id() == id) {
            return agent.name();
        }
    }
    return id ? QString::number(*id) : QStringLiteral("—");
}

void MainWindow::create_ticket() {
    QDialog dialog(this);
    QFormLayout form(&dialog);
    QLineEdit author, subject;
    QPlainTextEdit description;
    QComboBox category;
    category.addItems(categories);
    form.addRow("Автор", &author);
    form.addRow("Тема", &subject);
    form.addRow("Описание", &description);
    form.addRow("Категория", &category);
    if (submit(dialog, form, "Создать заявку")) {
        QString text = description.document()->toRawText();
        text.replace(QChar::ParagraphSeparator, '\n');
        write([&] { service_.create_ticket({author.text(), subject.text(), text,
                                            static_cast<Category>(category.currentIndex())}); });
    }
}

void MainWindow::open_ticket() {
    const Ticket* ticket = selected_ticket();
    if (!ticket) {
        return;
    }
    const TicketFields& fields = ticket->fields();
    inform(this, QStringLiteral("Заявка №%1").arg(ticket->id()),
           QStringLiteral("Тема: %1\nАвтор: %2\nКатегория: %3\nСтатус: %4\nИсполнитель: %5\n\n%6")
               .arg(fields.subject, fields.author, categories.at(static_cast<int>(fields.category)),
                    statuses.at(static_cast<int>(ticket->status())), agent_label(ticket->agent_id()), fields.description));
}

void MainWindow::assign_ticket() {
    const Ticket* ticket = selected_ticket();
    if (!ticket) {
        return;
    }
    QDialog dialog(this);
    QFormLayout form(&dialog);
    QComboBox choice;
    choice.addItems({"Первый подходящий", "Минимальная нагрузка"});
    for (const SupportAgent& agent : agents_) {
        if (agent.specialization() == ticket->fields().category) {
            choice.addItem(QStringLiteral("Вручную: №%1 · %2").arg(agent.id()).arg(agent.name()), agent.id());
        }
    }
    if (choice.count() == 2) {
        inform(this, "Назначить исполнителя", "Нет подходящих исполнителей.");
        return;
    }
    form.addRow("Способ или исполнитель", &choice);
    if (submit(dialog, form, "Назначить исполнителя")) {
        write([&] {
            if (choice.currentData().isValid()) {
                service_.assign_manually(ticket->id(), choice.currentData().toLongLong());
            } else {
                const FirstAvailableRule first;
                const LeastLoadedRule least;
                const AssignmentRule& rule = choice.currentIndex() == 0 ?
                    static_cast<const AssignmentRule&>(first) : least;
                if (!service_.assign_automatically(ticket->id(), rule)) {
                    throw std::logic_error("Нет подходящих исполнителей.");
                }
            }
        });
    }
}

void MainWindow::change_status() {
    if (const Ticket* ticket = selected_ticket()) {
        write([&] { service_.advance_status(ticket->id()); });
    }
}

void MainWindow::add_agent() {
    QDialog dialog(this);
    QFormLayout form(&dialog);
    QLineEdit name;
    QComboBox specialization;
    specialization.addItems(categories);
    form.addRow("Имя", &name);
    form.addRow("Специализация", &specialization);
    if (submit(dialog, form, "Добавить исполнителя")) {
        write([&] { service_.add_agent(name.text(), static_cast<Category>(specialization.currentIndex())); });
    }
}

}
