#include <stdio.h>

#include "order_book.h"

int collect_active_indices(
    const Order orders[],
    int order_count,
    int instrument_id,
    OrderSide side,
    int indices[],
    int capacity
) {
    int required_count = 0;

    // Count matching active orders before writing any output.
    for (int i = 0; i < order_count; i++) {
        if (orders[i].instrument_id == instrument_id &&
            orders[i].side == side &&
            orders[i].quantity > 0) {
            required_count++;
        }
    }

    // Reject insufficient capcacity without changing indices.
    if (required_count > capacity) {
        return -1;
    }

    int collected_count = 0;

    // Collect array positions in their original arrival orders.
    for (int i = 0; i < order_count; i++) {
        if (orders[i].instrument_id == instrument_id &&
            orders[i].side == side &&
            orders[i].quantity > 0) {
            indices[collected_count] = i;
            collected_count++;
        }
    }

    return collected_count;
}

void sort_order_indices(
    const Order orders[],
    int indices[],
    int count,
    OrderSide side
) {
    // The first entry alone is already sorted.
    for (int i = 1; i < count; i++) {
        int key = indices[i];
        int key_price = orders[key].price_cents;
        int j = i - 1;

        while (j >= 0) {
            int previous_price = orders[indices[j]].price_cents;

            // Shift only entries with worst price priority.
            int should_shift =
                (side == BUY && previous_price < key_price) ||
                (side == SELL && previous_price > key_price);

            // Equal prices stay in arrival order.
            if (!should_shift) {
                break;
            }

            indices[j + 1] = indices[j];
            j--;
        }

        // Place the saved index in its sorted position.
        indices[j + 1] = key;
    }
}

int get_best_price(
    const Order orders[],
    int order_count,
    int instrument_id,
    OrderSide side,
    int *price_cents
) {
    int found = 0;
    int best_price = 0;

    for (int i = 0; i < order_count; i++) {
        // Ignore the other instruments, the other side and inactive orders.
        if (orders[i].instrument_id != instrument_id ||
            orders[i].side != side ||
            orders[i].quantity <= 0) {
                continue;
            }

        // Accept the first candidate, then replace it only for a beteer price.
        if (!found ||
            (side == BUY && orders[i].price_cents > best_price) ||
            (side == SELL && orders[i].price_cents < best_price)) {
                best_price = orders[i].price_cents;
                found = 1;
            }
        }

        // Preserve the caller's output when no price is available.
        if (!found) {
            return 0;
        }

        *price_cents = best_price;
        return 1;
}

int get_spread(
    const Order orders[],
    int order_count,
    int instrument_id,
    int *spread_cents
) {
    int best_bid;
    int best_ask;

    // A spread requires an active buy price ofr this instrument.
    if (!get_best_price(
            orders, order_count, instrument_id, BUY, &best_bid)) {
        return 0;
    }
    // It also requires an active sell price for the same instrument.
    if (!get_best_price(
            orders, order_count, instrument_id, SELL, &best_ask)) {
        return 0;
    }

    // Write output only when both prices are available.
    *spread_cents = best_ask - best_bid;
    return 1;
}

void display_order_book(
    const Order orders[],
    int order_count,
    int instrument_id,
    int buy_indices[],
    int sell_indices[],
    int capacity
) {
    // Build separate active-order views without moving original orders.
    int buy_count = collect_active_indices(
        orders, order_count, instrument_id, BUY, buy_indices, capacity
    );
    
    int sell_count = collect_active_indices(
        orders, order_count, instrument_id, SELL, sell_indices, capacity
    );

    // Avoid displaying an incomplete book if either workspace is too small.
    if (buy_count == -1 || sell_count == -1) {
        printf("Order book workspace capacity is insufficient.\n");
        return;
    }

    sort_order_indices(orders, buy_indices, buy_count, BUY);
    sort_order_indices(orders, sell_indices, sell_count, SELL);

    printf("\n=== Order Book: %s - %s ===\n",
           get_instrument_symbol(instrument_id),
           get_instrument_name(instrument_id));

    printf("\nBUY - highest price first\n");

    if (buy_count == 0) {
        printf("No active buy orders.\n");
    }

    for (int i = 0; i < buy_count; i++) {
        // Use the sorted index to access the original order.
        const Order *order = &orders[buy_indices[i]];

        printf("ID: %d | BUY | Price: $%d.%02d | Quantity: %d\n",
            order->id,
            order->price_cents / 100,
            order->price_cents % 100,
            order->quantity);
    }

    printf("\nSELL - lowest price first\n");


    if (sell_count == 0) {
        printf("No active sell orders.\n");
    }

    for (int i = 0; i < sell_count; i++) {
        // Use the sorted index to access the original order.
        const Order *order = &orders[sell_indices[i]];

        printf("ID: %d | SELL | Price: $%d.%02d | Quantity: %d\n",
            order->id,
            order->price_cents / 100,
            order->price_cents % 100,
            order->quantity);
    }

    printf("\n=== Market Summary ===\n");

    int price;

    if (get_best_price(orders, order_count, instrument_id, BUY, &price)) {
        printf("Best bid: $%d.%02d\n", price / 100, price % 100);
    } else {
        printf("Best bid: unavailable\n");
    }

     if (get_best_price(orders, order_count, instrument_id, SELL, &price)) {
        printf("Best ask: $%d.%02d\n", price / 100, price % 100);
    } else {
        printf("Best ask: unavailable\n");
    }

    int spread;

    if (get_spread(orders, order_count, instrument_id, &spread)) {
        // Format the sign separately so negative cents display correctly.
        int magnitude = spread < 0 ? -spread : spread;

        printf("Spread: %s$%d.%02d\n",
            spread < 0 ? "-" : "",
            magnitude / 100,
            magnitude % 100);
    } else {
        printf("Spread: unavailable\n");
    }
}

