#include "ticket_service.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

#include <stdexcept>

namespace supportdesk {
namespace {

QSqlQuery run(const QSqlDatabase& database, const QString& sql, const QVariantList& values = {}) {
    QSqlQuery query(database);
    if (query.prepare(sql)) {
        for (const QVariant& value : values) {
            query.addBindValue(value);
        }
        if (query.exec()) {
            return query;
        }
    }
    throw std::runtime_error(query.lastError().text().toStdString());
}

bool next_row(QSqlQuery& query) {
    const bool has_row = query.next();
    if (!has_row && query.lastError().isValid()) {
        throw std::runtime_error(query.lastError().text().toStdString());
    }
    return has_row;
}

}

// Делегирование обеспечивает удаление соединения при ошибке открытия или создания таблиц.
TicketService::TicketService()
    : database_(QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QUuid::createUuid().toString())) {}

TicketService::TicketService(const QString& path) : TicketService() {
    database_.setDatabaseName(path);
    if (!database_.open()) {
        throw std::runtime_error(database_.lastError().text().toStdString());
    }
    run(database_, QStringLiteral("PRAGMA foreign_keys=ON"));
    run(database_, QStringLiteral(
        "CREATE TABLE IF NOT EXISTS agents (id INTEGER PRIMARY KEY, name TEXT NOT NULL, "
        "specialization INTEGER NOT NULL CHECK (specialization BETWEEN 0 AND 4))"));
    run(database_, QStringLiteral(
        "CREATE TABLE IF NOT EXISTS tickets (id INTEGER PRIMARY KEY, author TEXT NOT NULL, "
        "subject TEXT NOT NULL, description TEXT NOT NULL, "
        "category INTEGER NOT NULL CHECK (category BETWEEN 0 AND 4), "
        "status INTEGER NOT NULL CHECK (status BETWEEN 0 AND 3), "
        "agent_id INTEGER REFERENCES agents(id), CHECK ((status = 0) = (agent_id IS NULL)))"));
}

TicketService::~TicketService() {
    const QString name = database_.connectionName();
    database_ = QSqlDatabase();
    QSqlDatabase::removeDatabase(name);
}

qint64 TicketService::create_ticket(const TicketFields& fields) {
    const Ticket ticket(fields);
    return run(database_, QStringLiteral(
        "INSERT INTO tickets (author, subject, description, category, status) VALUES (?, ?, ?, ?, ?)"),
        {fields.author, fields.subject, fields.description, static_cast<int>(fields.category),
         static_cast<int>(ticket.status())}).lastInsertId().toLongLong();
}

std::vector<Ticket> TicketService::read_tickets() const {
    QSqlQuery query = run(database_, QStringLiteral(
        "SELECT id, author, subject, description, category, status, agent_id FROM tickets ORDER BY id"));
    std::vector<Ticket> tickets;
    while (next_row(query)) {
        const TicketFields fields{query.value(1).toString(), query.value(2).toString(),
                                  query.value(3).toString(), static_cast<Category>(query.value(4).toInt())};
        std::optional<qint64> agent_id;
        if (!query.isNull(6)) {
            agent_id = query.value(6).toLongLong();
        }
        tickets.emplace_back(fields, query.value(0).toLongLong(),
                             static_cast<TicketStatus>(query.value(5).toInt()), agent_id);
    }
    return tickets;
}

qint64 TicketService::add_agent(const QString& name, Category specialization) {
    const SupportAgent agent(0, name, specialization);
    return run(database_, QStringLiteral("INSERT INTO agents (name, specialization) VALUES (?, ?)"),
               {agent.name(), static_cast<int>(agent.specialization())}).lastInsertId().toLongLong();
}

std::vector<SupportAgent> TicketService::read_agents() const {
    QSqlQuery query = run(database_, QStringLiteral("SELECT id, name, specialization FROM agents ORDER BY id"));
    std::vector<SupportAgent> agents;
    while (next_row(query)) {
        agents.emplace_back(query.value(0).toLongLong(), query.value(1).toString(),
                            static_cast<Category>(query.value(2).toInt()));
    }
    return agents;
}

Ticket TicketService::require_ticket(qint64 id) const {
    for (const Ticket& ticket : read_tickets()) {
        if (ticket.id() == id) {
            return ticket;
        }
    }
    throw std::out_of_range("Заявка не найдена.");
}

void TicketService::save_state(const Ticket& ticket, TicketStatus previous) {
    const QSqlQuery query = run(database_, QStringLiteral(
        "UPDATE tickets SET status = ?, agent_id = ? WHERE id = ? AND status = ?"),
        {static_cast<int>(ticket.status()), *ticket.agent_id(), ticket.id(), static_cast<int>(previous)});
    if (query.numRowsAffected() != 1) {
        throw std::runtime_error("Не удалось изменить заявку. Её статус уже изменился.");
    }
}

void TicketService::assign_manually(qint64 ticket_id, qint64 agent_id) {
    Ticket ticket = require_ticket(ticket_id);
    const std::vector<SupportAgent> agents = read_agents();
    for (const SupportAgent& agent : agents) {
        if (agent.id() == agent_id) {
            if (agent.specialization() != ticket.fields().category) {
                throw std::logic_error("Специализация исполнителя не совпадает с категорией заявки.");
            }
            ticket.assign_agent(agent_id);
            save_state(ticket, TicketStatus::New);
            return;
        }
    }
    throw std::out_of_range("Исполнитель не найден.");
}

bool TicketService::assign_automatically(qint64 ticket_id, const AssignmentRule& rule) {
    const Ticket ticket = require_ticket(ticket_id);
    QSqlQuery query = run(database_, QStringLiteral(
        "SELECT agents.id, COUNT(tickets.id) FROM agents "
        "LEFT JOIN tickets ON tickets.agent_id = agents.id AND tickets.status IN (?, ?) "
        "WHERE agents.specialization = ? GROUP BY agents.id"),
        {static_cast<int>(TicketStatus::Assigned), static_cast<int>(TicketStatus::InProgress),
         static_cast<int>(ticket.fields().category)});
    std::vector<AgentLoad> candidates;
    while (next_row(query)) {
        candidates.push_back({query.value(0).toLongLong(),
                              static_cast<std::size_t>(query.value(1).toULongLong())});
    }
    const std::optional<qint64> chosen = rule.choose_agent(candidates);
    if (!chosen) {
        return false;
    }
    assign_manually(ticket_id, *chosen);
    return true;
}

void TicketService::advance_status(qint64 ticket_id) {
    Ticket ticket = require_ticket(ticket_id);
    const TicketStatus previous = ticket.status();
    ticket.advance_status();
    save_state(ticket, previous);
}

}
