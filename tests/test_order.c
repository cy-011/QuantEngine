#include <assert.h>
#include <stdio.h>

#include <order.h>

int main() {
    // Create two active orders without using interactive input.
    Order orders[] = {
        {.id = 1, .side = BUY, .price_cents = 1000, .quantity = 5},
        {.id = 2, .side = SELL, .price_cents = 1200, .quantity = 3}
    };

    int order_count = 2;

    // Cancel ID 1 and check that only its quantity changes.
    int result = cancel_order(orders, order_count, 1);

    assert(result == 1);
    assert(orders[0].quantity == 0);
    assert(orders[0].id == 1);
    assert(orders[0].side == BUY);
    assert(orders[0].price_cents == 1000);

    assert(orders[1].id == 2);
    assert(orders[1].side == SELL);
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

    printf("All cancellation tests passed.\n");
    return 0;
}