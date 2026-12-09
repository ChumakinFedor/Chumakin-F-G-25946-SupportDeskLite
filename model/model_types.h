#ifndef SUPPORTDESK_MODEL_TYPES_H
#define SUPPORTDESK_MODEL_TYPES_H

namespace supportdesk {

enum class Category { Software, Hardware, Network, AccountAccess, Other };
enum class TicketStatus { New, Assigned, InProgress, Closed };

constexpr bool is_valid_category(Category category) {
    return category >= Category::Software && category <= Category::Other;
}

}

#endif
