#include "assignment_rule.h"

namespace supportdesk {

std::optional<qint64> FirstAvailableRule::choose_agent(const std::vector<AgentLoad>& candidates) const {
    std::optional<qint64> best;
    for (const AgentLoad& candidate : candidates) {
        if (!best || candidate.agent_id < *best) {
            best = candidate.agent_id;
        }
    }
    return best;
}

std::optional<qint64> LeastLoadedRule::choose_agent(const std::vector<AgentLoad>& candidates) const {
    const AgentLoad* best = nullptr;
    for (const AgentLoad& candidate : candidates) {
        if (best == nullptr || candidate.active_count < best->active_count ||
            (candidate.active_count == best->active_count && candidate.agent_id < best->agent_id)) {
            best = &candidate;
        }
    }
    if (best == nullptr) {
        return std::nullopt;
    }
    return best->agent_id;
}

}
