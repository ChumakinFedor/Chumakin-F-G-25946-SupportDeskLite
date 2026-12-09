#ifndef SUPPORTDESK_SUPPORT_AGENT_H
#define SUPPORTDESK_SUPPORT_AGENT_H

#include "model_types.h"

#include <QString>
#include <QtTypes>

namespace supportdesk {

class SupportAgent {
public:
    SupportAgent(qint64 id, const QString& name, Category specialization);

    qint64 id() const;
    const QString& name() const;
    Category specialization() const;

private:
    qint64 id_;
    QString name_;
    Category specialization_;
};

}

#endif
