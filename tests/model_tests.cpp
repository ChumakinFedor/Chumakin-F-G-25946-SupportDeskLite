#include "assignment_rule.h"
#include "support_agent.h"
#include "ticket.h"

#include <gtest/gtest.h>

#include <stdexcept>

namespace supportdesk {
namespace {

class TicketTest : public testing::Test {
protected:
    const TicketFields fields{
        QStringLiteral(" Ирина\u00a0"), QStringLiteral(" Не работает VPN "),
        QStringLiteral("Ошибка подключения\nПовторяется утром.\n"), Category::Network
    };
};

TEST_F(TicketTest, NewTicketPreservesTextAndRejectsInvalidFields) {
    const Ticket ticket(fields);
    EXPECT_EQ(ticket.id(), 0);
    EXPECT_EQ(ticket.status(), TicketStatus::New);
    EXPECT_FALSE(ticket.agent_id());
    EXPECT_EQ(ticket.fields().author, fields.author);
    EXPECT_EQ(ticket.fields().subject, fields.subject);
    EXPECT_EQ(ticket.fields().description, fields.description);
    EXPECT_EQ(ticket.fields().category, Category::Network);

    TicketFields invalid = fields;
    invalid.author.clear();
    EXPECT_THROW(Ticket{invalid}, std::invalid_argument);
    invalid = fields;
    invalid.subject = QStringLiteral("\t\u00a0\u2003\n");
    EXPECT_THROW(Ticket{invalid}, std::invalid_argument);
    invalid = fields;
    invalid.description.clear();
    EXPECT_THROW(Ticket{invalid}, std::invalid_argument);
    invalid = fields;
    invalid.category = static_cast<Category>(-1);
    EXPECT_THROW(Ticket{invalid}, std::invalid_argument);
}

TEST_F(TicketTest, RestoresOnlyConsistentState) {
    const Ticket saved(fields, 5'000'000'010, TicketStatus::InProgress, 5'000'000'011);
    EXPECT_EQ(saved.id(), 5'000'000'010);
    EXPECT_EQ(saved.status(), TicketStatus::InProgress);
    EXPECT_EQ(saved.agent_id(), 5'000'000'011);

    EXPECT_THROW(Ticket(fields, -1), std::invalid_argument);
    EXPECT_THROW(Ticket(fields, 9, static_cast<TicketStatus>(4), 7), std::invalid_argument);
    EXPECT_THROW(Ticket(fields, 9, static_cast<TicketStatus>(-1), 7), std::invalid_argument);
    EXPECT_THROW(Ticket(fields, 9, TicketStatus::New, 7), std::invalid_argument);
    EXPECT_THROW(Ticket(fields, 9, TicketStatus::Assigned), std::invalid_argument);
    EXPECT_THROW(Ticket(fields, 9, TicketStatus::Closed, 0), std::invalid_argument);
}

TEST_F(TicketTest, AssignsOnceAndMovesOneStepAtATime) {
    Ticket ticket(fields);
    EXPECT_THROW(ticket.advance_status(), std::logic_error);
    EXPECT_THROW(ticket.assign_agent(0), std::invalid_argument);
    EXPECT_EQ(ticket.status(), TicketStatus::New);
    EXPECT_FALSE(ticket.agent_id());

    ticket.assign_agent(7);
    EXPECT_EQ(ticket.status(), TicketStatus::Assigned);
    EXPECT_THROW(ticket.assign_agent(8), std::logic_error);
    ticket.advance_status();
    EXPECT_EQ(ticket.status(), TicketStatus::InProgress);
    EXPECT_THROW(ticket.assign_agent(8), std::logic_error);
    ticket.advance_status();
    EXPECT_THROW(ticket.advance_status(), std::logic_error);
    EXPECT_THROW(ticket.assign_agent(8), std::logic_error);
    EXPECT_EQ(ticket.status(), TicketStatus::Closed);
    EXPECT_EQ(ticket.agent_id(), 7);
}

TEST(SupportAgentTest, PreservesNameAndValidatesFields) {
    const QString name = QStringLiteral(" Елена\u00a0");
    const SupportAgent agent(42, name, Category::Hardware);
    EXPECT_EQ(agent.id(), 42);
    EXPECT_EQ(agent.name(), name);
    EXPECT_EQ(agent.specialization(), Category::Hardware);

    EXPECT_THROW(SupportAgent(0, QStringLiteral("\u00a0\u2003"), Category::Network),
                 std::invalid_argument);
    EXPECT_THROW(SupportAgent(-1, name, Category::Network), std::invalid_argument);
    EXPECT_THROW(SupportAgent(0, name, static_cast<Category>(5)), std::invalid_argument);
}

TEST(AssignmentRuleTest, DispatchesBothRulesAndResolvesTies) {
    const FirstAvailableRule first;
    const LeastLoadedRule least;
    const AssignmentRule& first_rule = first;
    const AssignmentRule& least_rule = least;
    const std::vector<AgentLoad> candidates{{5, 1}, {1, 3}, {2, 1}, {7, 4}};

    EXPECT_EQ(first_rule.choose_agent(candidates), 1);
    EXPECT_EQ(least_rule.choose_agent(candidates), 2);
    EXPECT_EQ(least_rule.choose_agent({{5, 3}, {9, 0}}), 9);
    EXPECT_FALSE(first_rule.choose_agent({}));
    EXPECT_FALSE(least_rule.choose_agent({}));
}

}
}
