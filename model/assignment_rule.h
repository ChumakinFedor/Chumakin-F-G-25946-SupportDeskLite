#ifndef SUPPORTDESK_ASSIGNMENT_RULE_H
#define SUPPORTDESK_ASSIGNMENT_RULE_H

#include <QtTypes>
#include <cstddef>
#include <optional>
#include <vector>

namespace supportdesk {

struct AgentLoad {
    qint64 agent_id;
    std::size_t active_count;
};

class AssignmentRule {
public:
    virtual ~AssignmentRule() = default;
    virtual std::optional<qint64> choose_agent(const std::vector<AgentLoad>& candidates) const = 0;
};

class FirstAvailableRule : public AssignmentRule {
public:
    std::optional<qint64> choose_agent(const std::vector<AgentLoad>& candidates) const override;
};

class LeastLoadedRule : public AssignmentRule {
public:
    std::optional<qint64> choose_agent(const std::vector<AgentLoad>& candidates) const override;
};

}

#endif
