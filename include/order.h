#ifndef ORDER_H
#define ORDER_H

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

#endif