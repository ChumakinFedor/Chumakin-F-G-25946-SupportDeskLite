#ifndef SUPPORTDESK_MODEL_TYPES_H
#define SUPPORTDESK_MODEL_TYPES_H

/// Типы и классы SupportDesk Lite.
namespace supportdesk {

/// Категории заявок и специализации исполнителей.
enum class Category {
    Software,      ///< Программное обеспечение.
    Hardware,      ///< Оборудование.
    Network,       ///< Сеть и интернет.
    AccountAccess, ///< Учётные записи и доступ.
    Other          ///< Прочее.
};

/// Статусы заявки от регистрации до закрытия.
enum class TicketStatus {
    New,        ///< Заявка ждёт исполнителя.
    Assigned,   ///< Исполнитель назначен.
    InProgress, ///< Заявка в работе.
    Closed      ///< Заявка закрыта и доступна для просмотра.
};

/// Проверяет, входит ли значение в перечень категорий.
constexpr bool is_valid_category(Category category) {
    return category >= Category::Software && category <= Category::Other;
}

}

#endif
