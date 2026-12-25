#include <stdio.h>
#include <limits.h>

#include "order.h"
#include "matching_engine.h"

SubmitResult submit_order(
    OrderSide side,
    OrderType order_type,
    int instrument_id,
    int price_cents,
    int quantity,
    Order orders[],
    int capacity,
    int *order_count,
    int *next_order_id,
    Trade trades[],
    int trade_capacity,
    int *trade_count,
    int *next_trade_id
) {
    // Start with no assigned ID, executions or remaining quantites.
    SubmitResult result = {0};
    result.status = SUBMIT_INVALID;

    // Reject invalid order values before changing engine state.
    if ((side != BUY && side != SELL) ||
        (order_type != ORDER_LIMIT && order_type != ORDER_MARKET) ||
        !is_valid_instrument(instrument_id) ||
        quantity <= 0) {
        return result;
    }

    if ((order_type == ORDER_LIMIT && price_cents <= 0) ||
        (order_type == ORDER_MARKET && price_cents != 0)) {
        return result;
    }

    result.requested_quantity = quantity;

    // Limit orders need a slot for their possible remainder.
    if (order_type == ORDER_LIMIT) {
        *order_count = compact_orders(orders, *order_count);

        if (*order_count >= capacity) {
            result.status = SUBMIT_ORDER_CAPACITY;
            return result;
        }
    }

    Order incoming = {
        .id = *next_order_id,
        .side = side,
        .order_type = order_type,
        .instrument_id = instrument_id,
        .price_cents = price_cents,
        .quantity = quantity
    };

    MatchResult match_result = match_order(
        &incoming, orders, *order_count,
        trades, trade_capacity, trade_count, next_trade_id
    );

    result.filled_quantity = quantity - incoming.quantity;
    result.trade_capacity_stop =
        match_result == MATCH_TRADE_CAPACITY;

    if (order_type == ORDER_LIMIT) {
        // Keep existing storage behaviour, inclkuding fully filled records.
        orders[*order_count] = incoming;
        (*order_count)++;
        result.resting_quantity = incoming.quantity;
    } else {
        // Market reminders never enter resting storage.
        result.cancelled_quantity = incoming.quantity;
    }

    // Every accepted order consumes exactly one ID.
    result.status = SUBMIT_ACCEPTED;
    result.order_id = incoming.id;
    (*next_order_id)++;

    return result;
}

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

    // Submit the values collected from keyboard input.
    SubmitResult submitted = submit_order(
        side, ORDER_LIMIT, instrument_id,
        new_order.price_cents, new_order.quantity,
        orders, capacity, order_count, next_order_id,
        trades, trade_capacity, trade_count, next_trade_id
    );

    if (submitted.status == SUBMIT_INVALID) {
        printf("Invalid order. Order was not added.\n");
        return INPUT_INVALID;
    }

    if (submitted.status == SUBMIT_ORDER_CAPACITY) {
        printf("Order storage is full.\n");
        return INPUT_INVALID;
    }

    // Report a matching stop while preserving the accepted remainder.
    if (submitted.trade_capacity_stop) {
        printf("Trade storage is full. Unfilled quantity remains active.\n");
    }

    if (side == BUY) {
        printf("Buy order added. ID: %d\n", submitted.order_id);
    } else {
        printf("Sell order added. ID: %d\n", submitted.order_id);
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

    // Market orders do not need a resting-storage slot.
    // Capacity is unsud for MARKET submissions, so pass zero.
    SubmitResult submitted = submit_order(
        side, ORDER_MARKET, instrument_id,
        0, incoming.quantity,
        orders, 0, &order_count, next_order_id,
        trades, trade_capacity, trade_count, next_trade_id
    );

    if (submitted.status != SUBMIT_ACCEPTED) {
        printf("Invalid market order. Order was not added.\n");
        return INPUT_INVALID;
    }

    if (submitted.trade_capacity_stop) {
        printf("Trade storage is full. Market matching stopped.\n");
    }

    printf(
        "Market %s order ID: %d | Instrument: %s"
        " | Requested: %d | Filled: %d | Cancelled: %d\n",
        side == BUY ? "Buy" : "Sell",
        submitted.order_id,
        get_instrument_symbol(instrument_id),
        submitted.requested_quantity,
        submitted.filled_quantity,
        submitted.cancelled_quantity
    );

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