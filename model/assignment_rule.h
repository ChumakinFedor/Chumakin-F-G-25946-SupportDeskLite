#ifndef SUPPORTDESK_ASSIGNMENT_RULE_H
#define SUPPORTDESK_ASSIGNMENT_RULE_H

#include <QtTypes>
#include <cstddef>
#include <optional>
#include <vector>

namespace supportdesk {

/// Кандидат на назначение и его текущая нагрузка.
struct AgentLoad {
    qint64 agent_id;          ///< Номер исполнителя.
    std::size_t active_count; ///< Число заявок в Assigned и InProgress.
};

/// Общий интерфейс правил автоматического назначения.
class AssignmentRule {
public:
    /// Позволяет удалять наследников через указатель на базовый класс.
    virtual ~AssignmentRule() = default;

    /**
     * @brief Выбирает одного исполнителя.
     * @param candidates Кандидаты подходящей специализации.
     * @return Номер выбранного исполнителя или пустое значение для пустого списка.
     */
    virtual std::optional<qint64> choose_agent(const std::vector<AgentLoad>& candidates) const = 0;
};

/// Правило выбора исполнителя с наименьшим номером.
class FirstAvailableRule : public AssignmentRule {
public:
    /// @brief Выбирает кандидата с наименьшим номером независимо от нагрузки.
    /// @copydetails AssignmentRule::choose_agent
    std::optional<qint64> choose_agent(const std::vector<AgentLoad>& candidates) const override;
};

/// Правило выбора исполнителя с наименьшей нагрузкой.
class LeastLoadedRule : public AssignmentRule {
public:
    /// @brief Выбирает кандидата с наименьшей нагрузкой, при равенстве — с меньшим номером.
    /// @copydetails AssignmentRule::choose_agent
    std::optional<qint64> choose_agent(const std::vector<AgentLoad>& candidates) const override;
};

}

#endif
