#include "ticket_service.h"

#include <QCoreApplication>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <gtest/gtest.h>
#include <stdexcept>

namespace supportdesk {
namespace {

const TicketFields network{QStringLiteral("Ирина"), QStringLiteral("VPN 'офис'"),
                           QStringLiteral(" Ошибка\nКаждое утро "), Category::Network};

TEST(BackendTest, PersistsManualAssignmentAndStatus) {
    const QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("lite.sqlite"));
    qint64 agent_id = 0;
    {
        TicketService service(path);
        agent_id = service.add_agent(QStringLiteral("Лев"), Category::Network);
        const qint64 wrong = service.add_agent(QStringLiteral("Ира"), Category::Hardware);
        const qint64 ticket = service.create_ticket(network);
        EXPECT_GT(ticket, 0);
        EXPECT_THROW(service.assign_manually(ticket, wrong), std::logic_error);
        EXPECT_THROW(service.assign_manually(ticket, wrong + 1), std::out_of_range);
        EXPECT_THROW(service.advance_status(ticket + 1), std::out_of_range);
        const std::vector<Ticket> pending = service.read_tickets();
        ASSERT_EQ(pending.size(), 1);
        EXPECT_FALSE(pending.front().agent_id());
        service.assign_manually(ticket, agent_id);
        service.advance_status(ticket);
    }
    TicketService reopened(path);
    const std::vector<Ticket> tickets = reopened.read_tickets();
    const std::vector<SupportAgent> agents = reopened.read_agents();
    ASSERT_EQ(tickets.size(), 1);
    ASSERT_EQ(agents.size(), 2);
    EXPECT_EQ(agents.front().name(), QStringLiteral("Лев"));
    EXPECT_EQ(tickets.front().fields().subject, network.subject);
    EXPECT_EQ(tickets.front().fields().description, network.description);
    EXPECT_EQ(tickets.front().status(), TicketStatus::InProgress);
    EXPECT_EQ(tickets.front().agent_id(), agent_id);
    QSqlQuery sql(QSqlDatabase::database(QSqlDatabase::connectionNames().front()));
    ASSERT_TRUE(sql.exec("CREATE TEMP TRIGGER ignore_update BEFORE UPDATE ON tickets BEGIN SELECT RAISE(IGNORE); END"));
    EXPECT_THROW(reopened.advance_status(tickets.front().id()), std::runtime_error);
    EXPECT_EQ(reopened.read_tickets().front().status(), TicketStatus::InProgress);
}

TEST(BackendTest, UsesStrategiesWithCurrentLoadAndMatchingSpecialization) {
    TicketService service(QStringLiteral(":memory:"));
    const FirstAvailableRule first;
    const LeastLoadedRule least;
    const qint64 busy = service.add_agent(QStringLiteral("Анна"), Category::Network);
    const qint64 free = service.add_agent(QStringLiteral("Олег"), Category::Network);
    const qint64 previous = service.create_ticket(network);
    ASSERT_TRUE(service.assign_automatically(previous, first));
    service.advance_status(previous);
    const qint64 next = service.create_ticket(network);
    ASSERT_TRUE(service.assign_automatically(next, least));
    service.advance_status(previous);
    service.advance_status(next);
    service.advance_status(next);
    EXPECT_TRUE(service.assign_automatically(service.create_ticket(network), least));
    TicketFields other = network;
    other.category = Category::Other;
    EXPECT_FALSE(service.assign_automatically(service.create_ticket(other), first));
    const std::vector<Ticket> tickets = service.read_tickets();
    ASSERT_EQ(tickets.size(), 4);
    EXPECT_EQ(tickets[0].agent_id(), busy);
    EXPECT_EQ(tickets[1].agent_id(), free);
    EXPECT_EQ(tickets[2].agent_id(), busy);
    EXPECT_EQ(tickets[3].status(), TicketStatus::New);
}

TEST(BackendTest, ReportsOpeningErrorAndReleasesConnection) {
    const QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QStringList connections = QSqlDatabase::connectionNames();
    EXPECT_THROW(TicketService{directory.path()}, std::runtime_error);
    EXPECT_EQ(QSqlDatabase::connectionNames(), connections);
}

}
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    QCoreApplication application(argc, argv);
    return RUN_ALL_TESTS();
}
