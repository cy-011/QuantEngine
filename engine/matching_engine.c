#include <stdio.h>
#include "matching_engine.h"

MatchResult match_order(
    Order *incoming,
    Order orders[],
    int order_count,
    Trade trades[],
    int trade_capacity,
    int *trade_count,
    int *next_trade_id
) {

    // Keep matching until the incoming order is filled
    // or no compatible orders remain.
    while (incoming->quantity > 0) {
        int best_index = -1;

        for (int i = 0; i < order_count; i++) {

            // Orders for different instruments must never match.
            if (orders[i].instrument_id != incoming->instrument_id) {
                continue;
            }

            // Skip filled orders and orders on the same side.
            if (orders[i].quantity <= 0 || orders[i].side == incoming->side) {
                continue;
            }

            // Only limit orders may provide resting liquidity.
            if (orders[i].order_type != ORDER_LIMIT) {
                continue;
            }

            // Only limit orders impose an incoming price restriction.
            // Market orders use the best avaiable resting limit prices.
            if (incoming->order_type == ORDER_LIMIT) {
                if (incoming->side == BUY) {
                    // A buyrder cannot pay above their limit price.
                    if (orders[i].price_cents > incoming->price_cents) {
                        continue;
                    }
                } else {
                    // A seller cannot accept below their limit price.
                    if (orders[i].price_cents < incoming->price_cents) {
                        continue;
                    }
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

        // Identify the buy and sell independently of which side arrived.
        int buy_order_id = incoming->side == BUY
            ? incoming->id : orders[best_index].id;

        int sell_order_id = incoming->side == SELL
            ? incoming->id : orders[best_index].id;

        // Record first: an unrecorded execution must not change quantities.
        int recorded = record_trade(
            trades, trade_capacity, trade_count, next_trade_id,
            buy_order_id, sell_order_id, incoming->instrument_id,
            trade_price, trade_quantity
        );

        if (!recorded) {
            return MATCH_TRADE_CAPACITY;
        }

        // Apply only the execution that was successfully recorded.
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

    return MATCH_COMPLETE;
}