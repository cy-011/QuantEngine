#include <stdio.h>
#include <limits.h>

#include "order.h"
#include "matching_engine.h"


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
) {

    // Reject unsupported instruments before changing storage or reading input.
    if (!is_valid_instrument(instrument_id)) {
        printf("Invalid instrument. Order was not added.\n");
        return INPUT_INVALID;
    }

    // Reclaim filled and cancelled slots before checking storage capacity.
    // Preserve active orders' arrival order and original IDs.
    *order_count = compact_orders(orders, *order_count);

    // Dereference the pointer to check the current count.
    if (*order_count >= capacity) {
        printf("Order storage is full.\n");
        return INPUT_INVALID;
    }

    // Use the side supplied by the caller.
    Order new_order;
    new_order.side = side;
    // The existing entry function creates limit orders.
    new_order.order_type = ORDER_LIMIT;

    // Keep the current CLI on one instrument for now.
    new_order.instrument_id = instrument_id;

    // Accept a positive price that fits in an int.
    InputResult price_result = read_int(
            "Enter price in cents (1050 = $10.50): ",
            1, INT_MAX, &new_order.price_cents);

    if (price_result == INPUT_END) {
        return INPUT_END;
    }

    if (price_result == INPUT_INVALID) {
        printf("Invalid price. Order was not added.\n");
        return INPUT_INVALID;
    }

    // Accept a positive quantity that fits in an int.
    InputResult quantity_result = read_int(
            "Enter quantity: ",
            1, INT_MAX, &new_order.quantity);

    if (quantity_result == INPUT_END) {
        return INPUT_END;
    }

    if (quantity_result == INPUT_INVALID) {
        printf("Invalid quantity. Order was not added.\n");
        return INPUT_INVALID;
    }

    // Read the next ID through its pointer.
    new_order.id = *next_order_id;

    // Match first, recording each execution before quantities change.
    MatchResult match_result = match_order(
        &new_order, orders, *order_count,
        trades, trade_capacity, trade_count, next_trade_id
    );

    // Keep the accepted limit order's remainder if recording capacity is reached.
    if (match_result == MATCH_TRADE_CAPACITY) {
        printf("Trade storage is full. Unfilled quantity remains active.\n");
    }

    // Store the incoming order with its remaining quantity.
    orders[*order_count] = new_order;

    // Update the original variables belonging to main.
    (*order_count)++;
    (*next_order_id)++;

    if (side == BUY) {
        printf("Buy order added. ID: %d\n", new_order.id);
    } else {
        printf("Sell order added. ID: %d\n", new_order.id);
    }

    return INPUT_OK;
}

InputResult add_market_order(
    OrderSide side,
    int instrument_id,
    Order orders[],
    int order_count,
    int *next_order_id,
    Trade trades[],
    int trade_capacity,
    int *trade_count,
    int *next_trade_id
) {
    // Reject unsupported values before reading input or changing state.
    if (side != BUY && side != SELL) {
        printf("Invalid order side. Order was not added.\n");
        return INPUT_INVALID;
    }

    if (!is_valid_instrument(instrument_id)) {
        printf("Invalid instrument. Order was not added.\n");
        return INPUT_INVALID;
    }

    Order incoming = {
        .side = side,
        .order_type = ORDER_MARKET,
        .instrument_id = instrument_id,
        .price_cents = 0
    };

    // Market orders request quantity without specifying a limit price.
    InputResult result = read_int(
        "Enter quantity: ", 1, INT_MAX, &incoming.quantity
    );

    if (result == INPUT_END) {
        return INPUT_END;
    }

    if (result == INPUT_INVALID) {
        printf("Invalid quantity. Order was not added.\n");
        return INPUT_INVALID;
    }

    // Only valid input receives an order ID.
    incoming.id = *next_order_id;
    int requested_quantity = incoming.quantity;

    MatchResult match_result = match_order(
        &incoming, orders, order_count,
        trades, trade_capacity, trade_count, next_trade_id
    );

    int filled_quantity = requested_quantity - incoming.quantity;

    // Earlier executions remain valid if trade capacity stops matching.
    if (match_result == MATCH_TRADE_CAPACITY) {
        printf("Trade storage is full. Market matching stopped.\n");
    }

    printf(
        "Market %s ORDER ID: %d | Instrument: %s "
        " | Requested: %d | Filled: %d | Cancelled: %d\n",
        side == BUY ? "buy" : "sell",
        incoming.id,
        get_instrument_symbol(instrument_id),
        requested_quantity,
        filled_quantity,
        incoming.quantity
    );

    // Accept the order oncem even if no quantity could execute.
    (*next_order_id)++;

    // Discard the local remainder; never append to it to order storage.
    return INPUT_OK;
}

int cancel_order(Order orders[], int order_count, int order_id) {

    for (int i = 0; i < order_count; i++) {
        if (orders[i].id == order_id) {
            if (orders[i].quantity == 0) {
                printf("Order %d is already inactive.\n", order_id);
                return 0;
            }

            orders[i].quantity = 0;
            printf("Order %d cancelled.\n", order_id);
            return 1;
        }
    }

    printf("Order %d was not found.\n", order_id);
    return 0;
}

int compact_orders(Order orders[], int order_count) {

    // The next position available for an active order.
    int write_index = 0;

    for (int read_index = 0; read_index < order_count; read_index ++) {
        // Filled and cancelled records no longer need a storage slot.
        if (orders[read_index].quantity == 0) {
            continue;
        }

        // Copy the whole order only when it needs to move.
        if (write_index != read_index) {
            orders[write_index] = orders[read_index];
        }

        write_index++;
    }

    // Entries beyond this count are no longer part of the active storage.
    return write_index;
}