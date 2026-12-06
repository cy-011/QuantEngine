#include <stdio.h>
#include "matching_engine.h"


void match_order(Order *incoming, Order orders[], int order_count) {

    // Keep matching until the incoming order is filled
    // or no compatible orders remain.
    while (incoming->quantity > 0) {
        int best_index = -1;

        for (int i = 0; i < order_count; i++) {
            // Skip filled orders and orders on the same side.
            if (orders[i].quantity <= 0 || orders[i].side == incoming->side) {
                continue;
            }

            if (incoming->side == BUY) {
                // A buyer cannot pay above their limit price.
                if (orders[i].price_cents > incoming->price_cents) {
                    continue;
                }           
            } else {
                // A seller cannot accept below their limit price.
                if (orders[i].price_cents < incoming->price_cents) {
                    continue;
                }
            }

            // Chooce the first compatible orer initially.
            if (best_index == -1) {
                best_index = i;
                continue;
            }

            // Buyers prefer the lowest sell price.
            if (incoming->side == BUY && 
                orders[i].price_cents < orders[best_index].price_cents) {
                best_index = i;
                }

            // Sellers prefer the highest buy price.
            if (incoming->side == SELL && 
                orders[i].price_cents > orders[best_index].price_cents) {
                best_index = i;
                }

            // Equal prices keep the ear;ier array entry.
        }

        if (best_index == -1) {
            break;
        }

        // Trade the smaller of the two remaining quantities.
        int trade_quantity = incoming->quantity;

        if (orders[best_index].quantity < trade_quantity) {
            trade_quantity = orders[best_index].quantity;
        }

        // Execute at the existing order's price.
        int trade_price = orders[best_index].price_cents;

        incoming->quantity -= trade_quantity;
        orders[best_index].quantity -= trade_quantity;

        printf("Trade: incoming ID %d with existing ID %d"
                " | Price: $%d.%02d | Quantity: %d\n", 
                incoming->id,
                orders[best_index].id,
                trade_price / 100,
                trade_price % 100,
                trade_quantity);
        }
}