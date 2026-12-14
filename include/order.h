#ifndef ORDER_H
#define ORDER_H

#include "input.h"
#include "trade.h"
#include "instrument.h"

typedef enum {
    BUY, 
    SELL
} OrderSide;

// Use one instrument until multi-instrument CLI support is added.
#define DEFAULT_INSTRUMENT_ID INSTRUMENT_AAPL

typedef struct {
    int id;             // Unique order ID within a program run.
    OrderSide side;     // BUY or SELL.
    int instrument_id;  // Instrument this order belongs to.
    int price_cents;    // Limit price in whole cents.
    int quantity;       // Remaining quantity available to trade.
} Order;

// Read, match and store a buy or sell limit order.
// Record each execution before changing order quantities.
// Preserve any unfilled remainder if trade storage becomes full.
// Update the order count and next order ID only after acceptance.
InputResult add_order(
    OrderSide side,
    int instrument_id,
    Order orders[],
    int capacity,
    int *order_count,
    int *next_order_id,
    Trade trades[],
    int trade_capacity,
    int *trade_count,
    int *next_trade_id
);

// Cancel the remaining quantity of an order by its ID.
// Return 1 on success, or 0 if missing or already inactive.
int cancel_order(Order orders[], int order_count, int order_id);

// Pack active orders into the start of the array in arrival order.
// Return the new logical order count.
// Preserve active order fields and IDs; ignore entries beyond the result
int compact_orders(Order orders[], int order_count);

#endif