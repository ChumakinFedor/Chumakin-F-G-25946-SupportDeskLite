#ifndef SUPPORTDESK_MAIN_WINDOW_H
#define SUPPORTDESK_MAIN_WINDOW_H

#include "ticket_service.h"

#include <QMainWindow>
#include <functional>

class QTableWidget;

namespace supportdesk {

/// Главное окно со списками заявок и исполнителей.
class MainWindow : public QMainWindow {
public:
    /**
     * @brief Создаёт окно и загружает данные в таблицы.
     * @param service Сервис заявок, который должен существовать дольше окна.
     * @param parent Родительский виджет или `nullptr`.
     */
    explicit MainWindow(TicketService& service, QWidget* parent = nullptr);

private:
    void refresh();
    void write(const std::function<void()>& operation);
    const Ticket* selected_ticket() const;
    QString agent_label(std::optional<qint64> id) const;
    void create_ticket();
    void open_ticket();
    void assign_ticket();
    void change_status();
    void add_agent();

    TicketService& service_;
    QTableWidget* tickets_table_;
    QTableWidget* agents_table_;
    std::vector<Ticket> tickets_;
    std::vector<SupportAgent> agents_;
};

}

#endif
