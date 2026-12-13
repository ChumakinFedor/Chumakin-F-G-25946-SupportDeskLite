#ifndef SUPPORTDESK_SUPPORT_AGENT_H
#define SUPPORTDESK_SUPPORT_AGENT_H

#include "model_types.h"

#include <QString>
#include <QtTypes>

namespace supportdesk {

/// Исполнитель с именем и одной специализацией.
class SupportAgent {
public:
    /**
     * @brief Создаёт исполнителя и проверяет его данные.
     * @param id Номер исполнителя. Ноль допустим до сохранения в базе.
     * @param name Имя исполнителя.
     * @param specialization Категория заявок, которые может получить исполнитель.
     * @throw std::invalid_argument Имя, номер или специализация недопустимы.
     */
    SupportAgent(qint64 id, const QString& name, Category specialization);

    /// Возвращает номер исполнителя.
    qint64 id() const;
    /// Возвращает имя исполнителя.
    const QString& name() const;
    /// Возвращает специализацию исполнителя.
    Category specialization() const;

private:
    qint64 id_;
    QString name_;
    Category specialization_;
};

}

#endif
