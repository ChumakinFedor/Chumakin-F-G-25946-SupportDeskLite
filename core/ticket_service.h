#ifndef SUPPORTDESK_TICKET_SERVICE_H
#define SUPPORTDESK_TICKET_SERVICE_H

#include "assignment_rule.h"
#include "support_agent.h"
#include "ticket.h"

#include <QSqlDatabase>
#include <vector>

namespace supportdesk {

class TicketService {
public:
    explicit TicketService(const QString& path);
    ~TicketService();
    TicketService(const TicketService&) = delete;
    TicketService& operator=(const TicketService&) = delete;

    qint64 create_ticket(const TicketFields& fields);
    std::vector<Ticket> read_tickets() const;
    qint64 add_agent(const QString& name, Category specialization);
    std::vector<SupportAgent> read_agents() const;
    void assign_manually(qint64 ticket_id, qint64 agent_id);
    bool assign_automatically(qint64 ticket_id, const AssignmentRule& rule);
    void advance_status(qint64 ticket_id);

private:
    TicketService();
    Ticket require_ticket(qint64 id) const;
    void save_state(const Ticket& ticket, TicketStatus previous);
    QSqlDatabase database_;
};

}

#endif
