#include <stdio.h>
#include "order.h"

int main() {

    Order order = {
        .id = 1,
        .side = BUY,
        .price_cents = 1050,
        .quantity = 10
    };

    printf("Order ID: %d\n", order.id);

    if (order.side == BUY) {
        printf("Side: BUY\n");
    } else {
        printf("Side: SELL\n");
    }

    printf("Price: $%d.%02d\n", 
            order.price_cents / 100,
            order.price_cents % 100);
        
    printf("Quantity: %d\n", order.quantity);


    return 0;
}