#include "order_book.h"

int collect_active_indices(
    const Order orders[],
    int order_count,
    OrderSide side,
    int indices[],
    int capacity
) {
    int required_count = 0;

    // Count matching active orders before writing any output.
    for (int i=0; i < order_count; i++) {
        if (orders[i].side == side && orders[i].quantity > 0) {
            required_count++;
        }
    }

    // Reject insufficient capcacity without changing indices.
    if (required_count > capacity) {
        return -1;
    }

    int collected_count = 0;

    // Collect array positions in their original arrival orders.
    for (int i=0; i < order_count; i++) {
        if (orders[i].side == side && orders[i].quantity > 0) {
            indices[collected_count] = i;
            collected_count++;
        }
    }

    return collected_count;
}