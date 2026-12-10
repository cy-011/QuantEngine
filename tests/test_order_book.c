#include <assert.h>
#include <stdio.h>

#include "order_book.h"

int main(void) {
    // Use IDs different from array positions to check index collection.
    Order orders[] = {
        { .id = 10, .side = BUY,  .price_cents = 1000, .quantity = 5 },
        { .id = 20, .side = SELL, .price_cents = 1200, .quantity = 3 },
        { .id = 30, .side = BUY,  .price_cents = 1100, .quantity = 2 },
        { .id = 40, .side = SELL, .price_cents = 1300, .quantity = 0 }
    };

    int indices[4] = {-1, -1, -1, -1};

    // Collect active buys in arrival order, not price order.
    int count = collect_active_indices(
        orders, 4, BUY, indices, 4
    );

    assert(count == 2);
    assert(indices[0] == 0);
    assert(indices[1] == 2);
    assert(indices[2] == -1);
    assert(indices[3] == -1);

    // Collect active sells; exclude the zero-quantity sell.
    count = collect_active_indices(
        orders, 4, SELL, indices, 4
    );

    assert(count == 1);
    assert(indices[0] == 1);

    // Exact capacity must succeed.
int exact_indices[2] = {-1, -1};

count = collect_active_indices(
    orders, 4, BUY, exact_indices, 2
);

assert(count == 2);
assert(exact_indices[0] == 0);
assert(exact_indices[1] == 2);

// Insufficient capacity must leave the entire output unchanged.
int small_indices[2] = {77, 88};

count = collect_active_indices(
    orders, 4, BUY, small_indices, 1
);

assert(count == -1);
assert(small_indices[0] == 77);
assert(small_indices[1] == 88);

// Zero capacity must fail when matching active orders exist.
count = collect_active_indices(
    orders, 4, BUY, small_indices, 0
);

assert(count == -1);
assert(small_indices[0] == 77);
assert(small_indices[1] == 88);

// Empty storage requires no output capacity and must write nothing.
count = collect_active_indices(
    orders, 0, BUY, small_indices, 0
);

assert(count == 0);
assert(small_indices[0] == 77);
assert(small_indices[1] == 88);

// A buy-only book has no active sells, even with zero output capacity.
Order buy_only[] = {
    { .id = 50, .side = BUY, .price_cents = 900, .quantity = 4 }
};

count = collect_active_indices(
    buy_only, 1, SELL, small_indices, 0
);

assert(count == 0);
assert(small_indices[0] == 77);
assert(small_indices[1] == 88);

// Stored records with zero quantity must be excluded on both sides.
Order inactive_orders[] = {
    { .id = 60, .side = BUY,  .price_cents = 800,  .quantity = 0 },
    { .id = 70, .side = SELL, .price_cents = 1400, .quantity = 0 }
};

for (int side = BUY; side <= SELL; side++) {
    count = collect_active_indices(
        inactive_orders, 2, (OrderSide)side, small_indices, 0
    );

    assert(count == 0);
    assert(small_indices[0] == 77);
    assert(small_indices[1] == 88);
}

// Check every original order field after the collection calls.
const Order expected[] = {
    { .id = 10, .side = BUY,  .price_cents = 1000, .quantity = 5 },
    { .id = 20, .side = SELL, .price_cents = 1200, .quantity = 3 },
    { .id = 30, .side = BUY,  .price_cents = 1100, .quantity = 2 },
    { .id = 40, .side = SELL, .price_cents = 1300, .quantity = 0 }
};

for (int i = 0; i < 4; i++) {
    assert(orders[i].id == expected[i].id);
    assert(orders[i].side == expected[i].side);
    assert(orders[i].price_cents == expected[i].price_cents);
    assert(orders[i].quantity == expected[i].quantity);
}

// A sell-only book must collect sells and report no buys.
Order sell_only[] = {
    { .id = 80, .side = SELL, .price_cents = 1500, .quantity = 6 }
};

int sell_indices[1] = {-1};

count = collect_active_indices(
    sell_only, 1, SELL, sell_indices, 1
);

assert(count == 1);
assert(sell_indices[0] == 0);

// No buys exist, so zero output capacity is sufficient.
sell_indices[0] = -1;

count = collect_active_indices(
    sell_only, 1, BUY, sell_indices, 0
);

assert(count == 0);
assert(sell_indices[0] == -1);

    // Only entries below the returned count belong to this result.
    printf("Active order collection tests passed.\n");
    return 0;
}