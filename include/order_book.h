#ifndef ORDER_BOOK_H
#define ORDER_BOOK_H

#include "order.h"

// Collect active order indices for the requested side.
// Return the number collected, or -1 if capacity is insufficient.
// On insufficient capacity, leave indices unchanged.
// Original orders are never modified.
int collect_active_indices(
    const Order orders[],
    int order_count,
    OrderSide side,
    int indices[],
    int capacity
);

// Sort collected indices by price, preserving equal-price arrival order.
// BUY: highest price first. SELL: lowest price first.
// Original orders are never modified.
void sort_order_indices(
    const Order orders[],
    int indices[],
    int count,
    OrderSide side
);

#endif