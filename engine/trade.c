#include <stdio.h>

#include "trade.h"
#include "instrument.h"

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

void display_trade_history(
    const Trade trades[], 
    int trade_count
) {
    printf("\n=== Trade History ===\n");

    // No Records exist until an execution has been recorded.
    if (trade_count == 0) {
        printf("No trades recorded.\n");
        return;
    }

    // Records are already stored in execution order.
    for (int i = 0; i < trade_count; i++) {
        const Trade *trade = &trades[i];

        // Display the original execution details, not current order state.
        printf(
            "Trade ID: %d | Buy ID: %d | Sell ID: %d"
            " | Instrument ID: %s | Price: $%d.%02d | Quantity: %d\n",
            trade->id,
            trade->buy_order_id,
            trade->sell_order_id, 
            get_instrument_symbol(trade->instrument_id),
            trade->price_cents / 100,
            trade->price_cents % 100,
            trade->quantity
        );
    }
}