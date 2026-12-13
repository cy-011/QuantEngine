#ifndef TRADE_H
#define TRADE_H

typedef struct {
    int id;              // Unique ID for this execution.
    int buy_order_id;    // Buy order participating in the trade.
    int sell_order_id;   // Sell order participating in the trade.
    int instrument_id;   // Instrument that was traded.
    int price_cents;     // Execution price in whole cents.
    int quantity;        // Quantity executed in this trade.
} Trade;

// Append one trade and advance the count and next ID on success.
// Return 1 if stored, or 0 if storage is full.
// On failure, leave storage and counters unchanted,
// Modify orders or print output.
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
);

// Display recorded executions in their original execution order.
// Show an empty-history message when trade_count is zero.
// Trade records are never modified.
void display_trade_history(
    const Trade trades[],
    int trade_count
);

#endif