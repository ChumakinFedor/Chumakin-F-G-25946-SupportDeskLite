#ifndef SUPPORTDESK_TICKET_H
#define SUPPORTDESK_TICKET_H

#include "model_types.h"

#include <QString>
#include <QtTypes>
#include <optional>

namespace supportdesk {

struct TicketFields {
    QString author;
    QString subject;
    QString description;
    Category category = Category::Other;
};

class Ticket {
public:
    explicit Ticket(const TicketFields& fields, qint64 id = 0,
                    TicketStatus status = TicketStatus::New,
                    std::optional<qint64> agent_id = std::nullopt);

    qint64 id() const;
    const TicketFields& fields() const;
    TicketStatus status() const;
    std::optional<qint64> agent_id() const;

    void assign_agent(qint64 agent_id);
    void advance_status();

private:
    TicketFields fields_;
    qint64 id_;
    TicketStatus status_;
    std::optional<qint64> agent_id_;
};

}

#endif
