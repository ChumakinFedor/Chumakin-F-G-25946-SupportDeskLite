#include "ticket.h"

#include <stdexcept>

namespace supportdesk {

Ticket::Ticket(const TicketFields& fields, qint64 id, TicketStatus status,
               std::optional<qint64> agent_id)
    : fields_(fields), id_(id), status_(status), agent_id_(agent_id) {
    if (fields.author.trimmed().isEmpty() || fields.subject.trimmed().isEmpty() ||
        fields.description.trimmed().isEmpty()) {
        throw std::invalid_argument("Заполните автора, тему и описание заявки.");
    }
    if (!is_valid_category(fields.category) || id < 0 ||
        status < TicketStatus::New || status > TicketStatus::Closed) {
        throw std::invalid_argument("Неверный номер, категория или статус заявки.");
    }
    const bool needs_agent = status != TicketStatus::New;
    if (needs_agent != agent_id.has_value() || (agent_id && *agent_id <= 0)) {
        throw std::invalid_argument("Исполнитель не соответствует статусу заявки.");
    }
}

qint64 Ticket::id() const { return id_; }
const TicketFields& Ticket::fields() const { return fields_; }
TicketStatus Ticket::status() const { return status_; }
std::optional<qint64> Ticket::agent_id() const { return agent_id_; }

void Ticket::assign_agent(qint64 agent_id) {
    if (status_ != TicketStatus::New) {
        throw std::logic_error("Назначить исполнителя можно только новой заявке.");
    }
    if (agent_id <= 0) {
        throw std::invalid_argument("Номер исполнителя должен быть положительным.");
    }
    agent_id_ = agent_id;
    status_ = TicketStatus::Assigned;
}

void Ticket::advance_status() {
    if (status_ == TicketStatus::Assigned) {
        status_ = TicketStatus::InProgress;
    } else if (status_ == TicketStatus::InProgress) {
        status_ = TicketStatus::Closed;
    } else {
        throw std::logic_error("Следующий статус недоступен.");
    }
}

}
