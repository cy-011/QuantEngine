#ifndef ORDER_H
#define ORDER_H
#include "input.h"

typedef enum {
    BUY, 
    SELL
} OrderSide;

typedef struct {
    int id;           // Unique number of identifying the order
    OrderSide side;   // Whether it is a `BUY` or `SELL`
    int price_cents;  // Limit price in cents: `1050` means `$10.50`
    int quantity;     // Number of units still available to trade
} Order;

// Read, match and store a buy or sell order.
// Update the count and next ID only when an order is accepted.
InputResult add_order(OrderSide side, 
                      Order orders[],
                      int capacity,
                      int *order_count,
                      int *next_order_id);

#endif