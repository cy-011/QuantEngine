#include "trade.h"

int record_trade(
    Trade trades[],
    int capacity,
    int *trade_count,
    int *next_trade_id,
    int buy_order_id,
    int sell_order_id,
    int instrument_id,
    int price_cents,
    int quantity
) {
    // Check capacity before changing storage or counters.
    if (*trade_count >= capacity) {
        return 0;
    }

    // Copy the execution details into a separate trade record.
    Trade new_trade = {
        .id = *next_trade_id,
        .buy_order_id = buy_order_id,
        .sell_order_id = sell_order_id,
        .instrument_id = instrument_id,
        .price_cents = price_cents,
        .quantity = quantity
    };

    // Append at the next unused position.
    trades[*trade_count] = new_trade;

    // Advance the caller's counters only after storing the record.
    (*trade_count)++;
    (*next_trade_id)++;

    return 1;
}