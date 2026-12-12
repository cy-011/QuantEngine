#include <assert.h>
#include <stdio.h>

#include <order.h>

static void test_cancel_remaining_quantity() {
    // Model an order with only 2 units remaining after a partial fill.
    Order partial_orders[] = {
        { .id = 10,
          .side = BUY,
          .instrument_id = DEFAULT_INSTRUMENT_ID,
          .price_cents = 1000,
          .quantity = 2 }
    };

    int result = cancel_order(partial_orders, 1, 10);

    // Cancellation removes the remaining quantity and preserves other fields.
    assert(result == 1);
    assert(partial_orders[0].quantity == 0);
    assert(partial_orders[0].id == 10);
    assert(partial_orders[0].side == BUY);
    assert(partial_orders[0].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(partial_orders[0].price_cents == 1000);
}

static void test_cancel_active_inactive_and_missing() {
    // Create two active orders without using interactive input.
    Order orders[] = {
        {.id = 1, 
         .side = BUY,
         .instrument_id = DEFAULT_INSTRUMENT_ID,
         .price_cents = 1000,
         .quantity = 5},

        {.id = 2,
         .side = SELL, 
         .instrument_id = DEFAULT_INSTRUMENT_ID,
         .price_cents = 1200, 
         .quantity = 3}
    };

    int order_count = 2;

    // Cancel ID 1 and check that only its quantity changes.
    int result = cancel_order(orders, order_count, 1);

    assert(result == 1);
    assert(orders[0].quantity == 0);
    assert(orders[0].id == 1);
    assert(orders[0].side == BUY);
    assert(orders[0].instrument_id == DEFAULT_INSTRUMENT_ID);

    assert(orders[0].price_cents == 1000);

    assert(orders[1].id == 2);
    assert(orders[1].side == SELL);
    assert(orders[1].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(orders[1].price_cents == 1200);
    assert(orders[1].quantity == 3);

    // Repeating cancellation must report failure.
    result = cancel_order(orders, order_count, 1);
    assert(result == 0);
    assert(orders[0].quantity == 0);

    // An unknown ID must leave existing quantities uncahnged.
    result = cancel_order(orders, order_count, 99);
    assert(result == 0);
    assert(orders[0].quantity == 0);
    assert(orders[1].quantity == 3);

    // An empty book must report failure without accessing an order.
    result = cancel_order(orders, 0, 2);
    assert(result == 0);
    assert(orders[1].quantity == 3);
}

int main() {
    test_cancel_active_inactive_and_missing();
    test_cancel_remaining_quantity();

    printf("All cancellation tests passed.\n");
    return 0;
}