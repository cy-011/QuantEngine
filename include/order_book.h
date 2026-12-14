#ifndef ORDER_BOOK_H
#define ORDER_BOOK_H

#include "order.h"

// Collect active order indices for the requested instrument and side.
// Return the number collected, or -1 if capacity is insufficient.
// On insufficient capacity, leave indices unchanged.
// Original orders are never modified.
int collect_active_indices(
    const Order orders[],
    int order_count,
    int instrument_id,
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

// Return 1 and write the best active price for the instrument and side.
// BUY finds the highest price; SELL finds the lowest.
// Return 0 without changing output if that side has no active orders.
int get_best_price(
    const Order orders[],
    int order_count,
    int instrument_id,
    OrderSide side,
    int *price_cents
);

// Return 1 and write best ask minus best bid for the requested instrument.
// Return 0 without changing output if either side is unavailable.
// Original orders are never modified.
int get_spread(
    const Order orders[],
    int order_count,
    int instrument_id,
    int *spread_cents
);

// Display active buys and sells in price-time order,
// followed by best bid, best ask and spread.
// Each workspace must hold up to capacity indices.
// Report insufficient capacity without displaying a partial book.
// Original orders are nevere modified.
void display_order_book(
    const Order orders[],
    int order_count,
    int instrument_id,
    int buy_indices[],
    int sell_indices[],
    int capacity
);

#endif