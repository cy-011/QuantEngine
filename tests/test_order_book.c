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

    // Prices begin in arrival order, including two equal-price buys.
    Order buy_sort_orders[] = {
        { .id = 10, .side = BUY, .price_cents = 1000, .quantity = 5 },
        { .id = 20, .side = BUY, .price_cents = 1100, .quantity = 3 },
        { .id = 30, .side = BUY, .price_cents = 1100, .quantity = 2 },
        { .id = 40, .side = BUY, .price_cents = 900,  .quantity = 4 }
    };

    int buy_sort_indices[4];

    // Collect first so equal-price entries begin in arrival order.
    int buy_sort_count = collect_active_indices(
        buy_sort_orders, 4, BUY, buy_sort_indices, 4
    );

    assert(buy_sort_count == 4);

    sort_order_indices(
        buy_sort_orders, buy_sort_indices, buy_sort_count, BUY
    );

    // Highest price first; equal prices keep index 1 before index 2.
    assert(buy_sort_indices[0] == 1);
    assert(buy_sort_indices[1] == 2);
    assert(buy_sort_indices[2] == 0);
    assert(buy_sort_indices[3] == 3);

    // Sell prices should sort lowest first, keeping equal-price arrival order.
    Order sell_sort_orders[] = {
        { .id = 50, .side = SELL, .price_cents = 1300, .quantity = 5 },
        { .id = 60, .side = SELL, .price_cents = 1200, .quantity = 3 },
        { .id = 70, .side = SELL, .price_cents = 1200, .quantity = 2 },
        { .id = 80, .side = SELL, .price_cents = 1400, .quantity = 4 }
    };

    int sell_sort_indices[4];

    int sell_sort_count = collect_active_indices(
        sell_sort_orders, 4, SELL, sell_sort_indices, 4
    );

    assert(sell_sort_count == 4);

    sort_order_indices(
        sell_sort_orders, sell_sort_indices, sell_sort_count, SELL
    );

    // Lowest price first; index 1 stays ahead of equal-price index 2.
    assert(sell_sort_indices[0] == 1);
    assert(sell_sort_indices[1] == 2);
    assert(sell_sort_indices[2] == 0);
    assert(sell_sort_indices[3] == 3);

    // Sorting an empty list must leave its storage untouched.
    int empty_sort_indices[1] = {77};

    sort_order_indices(buy_sort_orders, empty_sort_indices, 0, BUY);
    assert(empty_sort_indices[0] == 77);

    sort_order_indices(sell_sort_orders, empty_sort_indices, 0, SELL);
    assert(empty_sort_indices[0] == 77);

    // A single-entry list must remain unchanged.
    int single_sort_indices[1] = {0};

    sort_order_indices(buy_sort_orders, single_sort_indices, 1, BUY);
    assert(single_sort_indices[0] == 0);

    sort_order_indices(sell_sort_orders, single_sort_indices, 1, SELL);
    assert(single_sort_indices[0] == 0);

    // Sorting already sorted lists must preserve their order.
    sort_order_indices(
        buy_sort_orders, buy_sort_indices, buy_sort_count, BUY
    );
    assert(buy_sort_indices[0] == 1);
    assert(buy_sort_indices[1] == 2);
    assert(buy_sort_indices[2] == 0);
    assert(buy_sort_indices[3] == 3);

    sort_order_indices(
        sell_sort_orders, sell_sort_indices, sell_sort_count, SELL
    );
    assert(sell_sort_indices[0] == 1);
    assert(sell_sort_indices[1] == 2);
    assert(sell_sort_indices[2] == 0);
    assert(sell_sort_indices[3] == 3);

    // Separate fixtures begin in the opposite price order to the result.
    Order reverse_buys[] = {
        { .id = 90,  .side = BUY, .price_cents = 900,  .quantity = 1 },
        { .id = 100, .side = BUY, .price_cents = 1000, .quantity = 2 },
        { .id = 110, .side = BUY, .price_cents = 1100, .quantity = 3 }
    };

    Order reverse_sells[] = {
        { .id = 120, .side = SELL, .price_cents = 1400, .quantity = 4 },
        { .id = 130, .side = SELL, .price_cents = 1300, .quantity = 5 },
        { .id = 140, .side = SELL, .price_cents = 1200, .quantity = 6 }
    };

    int reverse_buy_indices[] = {0, 1, 2};
    int reverse_sell_indices[] = {0, 1, 2};

    sort_order_indices(reverse_buys, reverse_buy_indices, 3, BUY);
    sort_order_indices(reverse_sells, reverse_sell_indices, 3, SELL);

    for (int i = 0; i < 3; i++) {
        assert(reverse_buy_indices[i] == 2 - i);
        assert(reverse_sell_indices[i] == 2 - i);
    }

    // Sorting indices must preserve every field of the original orders.
    for (int i = 0; i < 3; i++) {
        assert(reverse_buys[i].id == 90 + 10 * i);
        assert(reverse_buys[i].side == BUY);
        assert(reverse_buys[i].price_cents == 900 + 100 * i);
        assert(reverse_buys[i].quantity == 1 + i);

        assert(reverse_sells[i].id == 120 + 10 * i);
        assert(reverse_sells[i].side == SELL);
        assert(reverse_sells[i].price_cents == 1400 - 100 * i);
        assert(reverse_sells[i].quantity == 4 + i);
    }

    // Only entries below the returned count belong to this result.
    printf("Order book collection and sorting tests passed.\n");
    return 0;
}