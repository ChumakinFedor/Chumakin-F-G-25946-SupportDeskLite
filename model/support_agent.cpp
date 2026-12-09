#include "support_agent.h"

#include <stdexcept>

namespace supportdesk {

SupportAgent::SupportAgent(qint64 id, const QString& name, Category specialization)
    : id_(id), name_(name), specialization_(specialization) {
    if (name.trimmed().isEmpty()) {
        throw std::invalid_argument("Укажите имя исполнителя.");
    }
    if (id < 0 || !is_valid_category(specialization)) {
        throw std::invalid_argument("Неверный номер или специализация исполнителя.");
    }
}

qint64 SupportAgent::id() const { return id_; }
const QString& SupportAgent::name() const { return name_; }
Category SupportAgent::specialization() const { return specialization_; }

}
