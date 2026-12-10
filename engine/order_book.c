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
    for (int i = 0; i < order_count; i++) {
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
    for (int i = 0; i < order_count; i++) {
        if (orders[i].side == side && orders[i].quantity > 0) {
            indices[collected_count] = i;
            collected_count++;
        }
    }

    return collected_count;
}

void sort_order_indices(
    const Order orders[],
    int indices[],
    int count,
    OrderSide side
) {
    // The first entry alone is already sorted.
    for (int i = 0; i < count; i++) {
        int key = indices[i];
        int key_price = orders[key].price_cents;
        int j = i - 1;

        while (j >= 0) {
            int previous_price = orders[indices[j]].price_cents;

            // Shift only entries with worst price priority.
            int should_shift =
                (side == BUY && previous_price < key_price) ||
                (side == SELL && previous_price > key_price);

            // Equal prices stay in arrival order.
            if (!should_shift) {
                break;
            }

            indices[j + 1] = indices[j];
            j--;
        }

        // Place the saved index in its sorted position.
        indices[j + 1] = key;
    }
}