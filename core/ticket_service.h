#ifndef SUPPORTDESK_TICKET_SERVICE_H
#define SUPPORTDESK_TICKET_SERVICE_H

#include "assignment_rule.h"
#include "support_agent.h"
#include "ticket.h"

#include <QSqlDatabase>
#include <vector>

namespace supportdesk {

/// Операции с заявками и исполнителями в базе SQLite.
class TicketService {
public:
    /**
     * @brief Открывает базу SQLite и создаёт недостающие таблицы.
     * @param path Путь к файлу или `:memory:` для базы в памяти.
     * @throw std::runtime_error Не удалось открыть базу или подготовить её схему.
     */
    explicit TicketService(const QString& path);

    /// Закрывает соединение с базой.
    ~TicketService();
    /// Запрещает копировать сервис, который владеет соединением с базой.
    TicketService(const TicketService&) = delete;
    /// Запрещает заменять сервис копированием.
    TicketService& operator=(const TicketService&) = delete;

    /**
     * @brief Сохраняет новую заявку без исполнителя.
     * @param fields Данные из формы заявки.
     * @return Номер заявки, присвоенный SQLite.
     */
    qint64 create_ticket(const TicketFields& fields);

    /// Читает заявки в порядке возрастания номера.
    std::vector<Ticket> read_tickets() const;

    /**
     * @brief Сохраняет нового исполнителя.
     * @param name Имя исполнителя.
     * @param specialization Категория заявок, которые может получить исполнитель.
     * @return Номер исполнителя, присвоенный SQLite.
     */
    qint64 add_agent(const QString& name, Category specialization);

    /// Читает исполнителей в порядке возрастания номера.
    std::vector<SupportAgent> read_agents() const;

    /**
     * @brief Назначает выбранного исполнителя новой заявке.
     * @param ticket_id Номер заявки.
     * @param agent_id Номер исполнителя подходящей специализации.
     */
    void assign_manually(qint64 ticket_id, qint64 agent_id);

    /**
     * @brief Назначает исполнителя, которого правило выбрало среди подходящих.
     * @param ticket_id Номер новой заявки.
     * @param rule Правило автоматического назначения.
     * @return `true` при назначении или `false`, если правило не выбрало исполнителя.
     */
    bool assign_automatically(qint64 ticket_id, const AssignmentRule& rule);

    /**
     * @brief Сохраняет переход в работу или закрытие заявки.
     * @param ticket_id Номер заявки.
     */
    void advance_status(qint64 ticket_id);

private:
    TicketService();
    Ticket require_ticket(qint64 id) const;
    void save_state(const Ticket& ticket, TicketStatus previous);
    QSqlDatabase database_;
};

}

#endif
