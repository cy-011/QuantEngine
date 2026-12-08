#include <assert.h>
#include <stdio.h>

#include "order.h"

int main () {
    // Begin with empty sotrage and the first available ID.
    Order orders[100] = {0};
    int order_count = 0;
    int next_order_id = 1;

    // Read price and quantity from standard input.
    // The terminal command will supply these from out text file
    InputResult result = add_order(
        BUY, orders , 100, &order_count, &next_order_id
    );
    
    // Check every field of the sotred buy order.
    assert(result == INPUT_OK);
    assert(order_count == 1);
    assert(next_order_id == 2);

    // Check every field of the stored buy order.
    assert(orders[0].id == 1);
    assert(orders[0].side == BUY);
    assert(orders[0].price_cents == 1000);
    assert(orders[0].quantity == 5);

    // Add another buy so no matching occuers between the orders.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id
    );

    // Each accepted order advances the count and next ID once.
    assert(result == INPUT_OK);
    assert(order_count == 2);
    assert(next_order_id == 3);

    // Check the second order's stored values.
    assert(orders[1].id == 2);
    assert(orders[1].side == BUY);
    assert(orders[1].price_cents == 900);
    assert(orders[1].quantity == 3);

    // Adding the second order must preserve the first.
    assert(orders[0].id == 1);
    assert(orders[0].side == BUY);
    assert(orders[0].price_cents == 1000);
    assert(orders[0].quantity == 5);

    // The sell price exceeds both buy prices, so no trade should occur.
    result = add_order(
        SELL, orders, 100, &order_count, &next_order_id
    );

    assert(result == INPUT_OK);
    assert(order_count == 3);
    assert(next_order_id == 4);

    // Check the stored sell order.
    assert(orders[2].id == 3);
    assert(orders[2].side == SELL);
    assert(orders[2].price_cents == 1200);
    assert(orders[2].quantity == 4);

    // Neither existing buy should have traded.
    assert(orders[0].quantity == 5);
    assert(orders[1].quantity == 3);

    // Reject a zero price without changing storage or the next ID.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id
    );

    assert(result == INPUT_INVALID);
    assert(order_count == 3);
    assert(next_order_id == 4);

    // Existing orders must retain their quantities.
    assert(orders[0].quantity == 5);
    assert(orders[1].quantity == 3);
    assert(orders[2].quantity == 4);

    // The unused slot must remain unchanged.
    assert(orders[3].id == 0);
    assert(orders[3].quantity == 0);

    // Accept the price, then reject a zero quantity.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id
    );

    // A rejected quantity must not consume storage or an ID.
    assert(result == INPUT_INVALID);
    assert(order_count == 3);
    assert(next_order_id == 4);

    // Existing orders and the unused slot remain unchanged.
    assert(orders[0].quantity == 5);
    assert(orders[1].quantity == 3);
    assert(orders[2].quantity == 4);
    assert(orders[3].id == 0);
    assert(orders[3].quantity == 0);

    // Use a separate array with one slot, already occupied.
    Order full_orders[1] = {
        { .id = 1, .side = BUY, .price_cents = 1000, .quantity = 5 }
    };
    int full_count = 1;
    int full_next_id = 2;

    // Adding another order must fail before requesting input.
    result = add_order(
        SELL, full_orders, 1, &full_count, &full_next_id
    );

    assert(result == INPUT_INVALID);
    assert(full_count == 1);
    assert(full_next_id == 2);

    // The existing order must remain unchanged.
    assert(full_orders[0].id == 1);
    assert(full_orders[0].side == BUY);
    assert(full_orders[0].price_cents == 1000);
    assert(full_orders[0].quantity == 5);

    // A valid price remains, but input ends before quantity is read.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id
    );

    // End of input must not add an order or consume an ID.
    assert(result == INPUT_END);
    assert(order_count == 3);
    assert(next_order_id == 4);

    // Existing quantities and the unused slot remain unchanged.
    assert(orders[0].quantity == 5);
    assert(orders[1].quantity == 3);
    assert(orders[2].quantity == 4);
    assert(orders[3].id == 0);
    assert(orders[3].quantity == 0);

    // Input is now exhausted, so this call ends at the price prompt.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id
    );

    assert(result == INPUT_END);
    assert(order_count == 3);
    assert(next_order_id == 4);

    assert(orders[0].quantity == 5);
    assert(orders[1].quantity == 3);
    assert(orders[2].quantity == 4);
    assert(orders[3].id == 0);
    assert(orders[3].quantity == 0);

    printf("Order-entry tests passed.\n");
    return 0;
}
