#ifndef SUPPORTDESK_TICKET_H
#define SUPPORTDESK_TICKET_H

#include "model_types.h"

#include <QString>
#include <QtTypes>
#include <optional>

namespace supportdesk {

/// Данные, которые оператор вводит при создании заявки.
struct TicketFields {
    QString author;                    ///< Имя автора.
    QString subject;                   ///< Тема заявки.
    QString description;               ///< Описание обращения.
    Category category = Category::Other; ///< Категория заявки.
};

/// Заявка с проверкой назначения и переходов между статусами.
class Ticket {
public:
    /**
     * @brief Создаёт новую заявку или восстанавливает сохранённую.
     * @param fields Автор, тема, описание и категория.
     * @param id Номер заявки. Ноль означает, что номера в базе ещё нет.
     * @param status Текущий статус заявки.
     * @param agent_id Номер исполнителя. У новой заявки исполнитель отсутствует.
     * @throw std::invalid_argument Поля или состояние заявки недопустимы.
     */
    explicit Ticket(const TicketFields& fields, qint64 id = 0,
                    TicketStatus status = TicketStatus::New,
                    std::optional<qint64> agent_id = std::nullopt);

    /// Возвращает номер заявки.
    qint64 id() const;
    /// Возвращает данные заявки.
    const TicketFields& fields() const;
    /// Возвращает текущий статус.
    TicketStatus status() const;
    /// Возвращает номер исполнителя или пустое значение.
    std::optional<qint64> agent_id() const;

    /**
     * @brief Назначает исполнителя новой заявке и переводит её в Assigned.
     * @param agent_id Положительный номер исполнителя.
     * @throw std::logic_error Заявка уже вышла из статуса New.
     * @throw std::invalid_argument Номер исполнителя не положительный.
     */
    void assign_agent(qint64 agent_id);

    /**
     * @brief Переводит назначенную заявку в работу или закрывает заявку в работе.
     * @throw std::logic_error У заявки нет допустимого следующего статуса.
     */
    void advance_status();

private:
    TicketFields fields_;
    qint64 id_;
    TicketStatus status_;
    std::optional<qint64> agent_id_;
};

}

#endif
