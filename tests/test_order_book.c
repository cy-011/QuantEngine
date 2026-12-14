#include <assert.h>
#include <stdio.h>
#include <limits.h>

#include "order_book.h"

static void test_active_collection() {
    // Use IDs different from array positions to check index collection.
    Order orders[] = {
        { .id = 10, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 5 },
        { .id = 20, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1200, .quantity = 3 },
        { .id = 30, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1100, .quantity = 2 },
        { .id = 40, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1300, .quantity = 0 }
    };

    int indices[4] = {-1, -1, -1, -1};

    // Collect active buys in arrival order, not price order.
    int count = collect_active_indices(
        orders, 4, DEFAULT_INSTRUMENT_ID, BUY, indices, 4
    );

    assert(count == 2);
    assert(indices[0] == 0);
    assert(indices[1] == 2);
    assert(indices[2] == -1);
    assert(indices[3] == -1);

    // Collect active sells; exclude the zero-quantity sell.
    count = collect_active_indices(
        orders, 4, DEFAULT_INSTRUMENT_ID, SELL, indices, 4
    );

    assert(count == 1);
    assert(indices[0] == 1);

    // Exact capacity must succeed.
    int exact_indices[2] = {-1, -1};

    count = collect_active_indices(
        orders, 4, DEFAULT_INSTRUMENT_ID, BUY, exact_indices, 2
    );

    assert(count == 2);
    assert(exact_indices[0] == 0);
    assert(exact_indices[1] == 2);

    // Insufficient capacity must leave the entire output unchanged.
    int small_indices[2] = {77, 88};

    count = collect_active_indices(
        orders, 4, DEFAULT_INSTRUMENT_ID, BUY, small_indices, 1
    );

    assert(count == -1);
    assert(small_indices[0] == 77);
    assert(small_indices[1] == 88);

    // Zero capacity must fail when matching active orders exist.
    count = collect_active_indices(
        orders, 4, DEFAULT_INSTRUMENT_ID, BUY, small_indices, 0
    );

    assert(count == -1);
    assert(small_indices[0] == 77);
    assert(small_indices[1] == 88);

    // Empty storage requires no output capacity and must write nothing.
    count = collect_active_indices(
        orders, 0, DEFAULT_INSTRUMENT_ID, BUY, small_indices, 0
    );

    assert(count == 0);
    assert(small_indices[0] == 77);
    assert(small_indices[1] == 88);

    // A buy-only book has no active sells, even with zero output capacity.
    Order buy_only[] = {
        { .id = 50, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 900, .quantity = 4 }
    };

    count = collect_active_indices(
        buy_only, 1, DEFAULT_INSTRUMENT_ID, SELL, small_indices, 0
    );

    assert(count == 0);
    assert(small_indices[0] == 77);
    assert(small_indices[1] == 88);

    // Stored records with zero quantity must be excluded on both sides.
    Order inactive_orders[] = {
        { .id = 60, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 800,  .quantity = 0 },
        { .id = 70, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1400, .quantity = 0 }
    };

    for (int side = BUY; side <= SELL; side++) {
        count = collect_active_indices(
            inactive_orders, 2, DEFAULT_INSTRUMENT_ID, (OrderSide)side, small_indices, 0
        );

        assert(count == 0);
        assert(small_indices[0] == 77);
        assert(small_indices[1] == 88);
    }

    // Check every original order field after the collection calls.
    const Order expected[] = {
        { .id = 10, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 5 },
        { .id = 20, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1200, .quantity = 3 },
        { .id = 30, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1100, .quantity = 2 },
        { .id = 40, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1300, .quantity = 0 }
    };

    for (int i = 0; i < 4; i++) {
        assert(orders[i].id == expected[i].id);
        assert(orders[i].side == expected[i].side);
        assert(orders[i].instrument_id == expected[i].instrument_id);
        assert(orders[i].price_cents == expected[i].price_cents);
        assert(orders[i].quantity == expected[i].quantity);
    }

    // A sell-only book must collect sells and report no buys.
    Order sell_only[] = {
        { .id = 80, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1500, .quantity = 6 }
    };

    int sell_indices[1] = {-1};

    count = collect_active_indices(
        sell_only, 1, DEFAULT_INSTRUMENT_ID, SELL, sell_indices, 1
    );

    assert(count == 1);
    assert(sell_indices[0] == 0);

    // No buys exist, so zero output capacity is sufficient.
    sell_indices[0] = -1;

    count = collect_active_indices(
        sell_only, 1, DEFAULT_INSTRUMENT_ID, BUY, sell_indices, 0
    );

    assert(count == 0);
    assert(sell_indices[0] == -1);
}

static void test_price_time_sorting() {

    // Prices begin in arrival order, including two equal-price buys.
    Order buy_sort_orders[] = {
        { .id = 10, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 5 },
        { .id = 20, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1100, .quantity = 3 },
        { .id = 30, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1100, .quantity = 2 },
        { .id = 40, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 900,  .quantity = 4 }
    };

    int buy_sort_indices[4];

    // Collect first so equal-price entries begin in arrival order.
    int buy_sort_count = collect_active_indices(
        buy_sort_orders, 4, DEFAULT_INSTRUMENT_ID, BUY, buy_sort_indices, 4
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
        { .id = 50, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1300, .quantity = 5 },
        { .id = 60, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1200, .quantity = 3 },
        { .id = 70, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1200, .quantity = 2 },
        { .id = 80, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1400, .quantity = 4 }
    };

    int sell_sort_indices[4];

    int sell_sort_count = collect_active_indices(
        sell_sort_orders, 4, DEFAULT_INSTRUMENT_ID, SELL, sell_sort_indices, 4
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
        { .id = 90,  .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 900,  .quantity = 1 },

        { .id = 100, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 2 },

        { .id = 110, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1100, .quantity = 3 }
    };

    Order reverse_sells[] = {
        { .id = 120, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1400, .quantity = 4 },
        { .id = 130, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1300, .quantity = 5 },
        { .id = 140, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1200, .quantity = 6 }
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
        assert(reverse_buys[i].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(reverse_buys[i].price_cents == 900 + 100 * i);
        assert(reverse_buys[i].quantity == 1 + i);

        assert(reverse_sells[i].id == 120 + 10 * i);
        assert(reverse_sells[i].side == SELL);
        assert(reverse_sells[i].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(reverse_sells[i].price_cents == 1400 - 100 * i);
        assert(reverse_sells[i].quantity == 4 + i);
    }
}

static void test_best_prices_and_spread() {

    // Inactive orders have better prices but must be ignored.
    Order price_orders[] = {
        { .id = 1, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 5 },
        { .id = 2, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1100, .quantity = 2 },
        { .id = 3, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1400, .quantity = 3 },
        { .id = 4, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1300, .quantity = 4 },
        { .id = 5, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1200, .quantity = 0 },
        { .id = 6, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1250, .quantity = 0 }
    };

    int best_price = -1;

    // Best bid is the highest active buy price.
    int price_found = get_best_price(
        price_orders, 6, DEFAULT_INSTRUMENT_ID, BUY, &best_price
    );

    assert(price_found == 1);
    assert(best_price == 1100);

    // Best ask is the lowest active sell price.
    price_found = get_best_price(
        price_orders, 6, DEFAULT_INSTRUMENT_ID, SELL, &best_price
    );

    assert(price_found == 1);
    assert(best_price == 1300);
    

    // Empty storage must leave the output unchanged.
    best_price = 777;

    price_found = get_best_price(
        price_orders, 0, DEFAULT_INSTRUMENT_ID, BUY, &best_price
    );

    assert(price_found == 0);
    assert(best_price == 777);

    // A buy-only book has no best ask.
    Order one_buy[] = {
        { .id = 10, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 900, .quantity = 2 }
    };

    price_found = get_best_price(
        one_buy, 1, DEFAULT_INSTRUMENT_ID, SELL, &best_price
    );

    assert(price_found == 0);
    assert(best_price == 777);

    // A sell-only book has no best bid.
    Order one_sell[] = {
        { .id = 20, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1500, .quantity = 3 }
    };

    price_found = get_best_price(
        one_sell, 1, DEFAULT_INSTRUMENT_ID, BUY, &best_price
    );

    assert(price_found == 0);
    assert(best_price == 777);

    // Stored orders can exist while neither side has an active price.
    Order inactive_prices[] = {
        { .id = 30, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 0 },
        { .id = 40, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1300, .quantity = 0 }
    };

    for (int side = BUY; side <= SELL; side++) {
        price_found = get_best_price(
            inactive_prices, 2, DEFAULT_INSTRUMENT_ID, (OrderSide)side, &best_price
        );

        assert(price_found == 0);
        assert(best_price == 777);
    }

    // A single active buy or sell must return its price.
    price_found = get_best_price(one_buy, 1, DEFAULT_INSTRUMENT_ID, BUY, &best_price);
    assert(price_found == 1);
    assert(best_price == 900);

    price_found = get_best_price(one_sell, 1, DEFAULT_INSTRUMENT_ID, SELL, &best_price);
    assert(price_found == 1);
    assert(best_price == 1500);

    // Both sides must support the smallest and largest valid prices.
    Order boundary_prices[] = {
        { .id = 50, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1, .quantity = 1 },
        { .id = 60, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = INT_MAX, .quantity = 1 },
        { .id = 70, .side = SELL,  .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = INT_MAX, .quantity = 1 },
        { .id = 80, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1, .quantity = 1 }
    };

    price_found = get_best_price(boundary_prices, 4, DEFAULT_INSTRUMENT_ID, BUY, &best_price);
    assert(price_found == 1);
    assert(best_price == INT_MAX);

    price_found = get_best_price(boundary_prices, 4, DEFAULT_INSTRUMENT_ID, SELL, &best_price);
    assert(price_found == 1);
    assert(best_price == 1);

    // Simulate the best buy and sell becoming filled or cancelled.
    price_orders[1].quantity = 0;
    price_orders[3].quantity = 0;

    // Fresh queries must find the next available prices.
    price_found = get_best_price(price_orders, 6, DEFAULT_INSTRUMENT_ID, BUY, &best_price);
    assert(price_found == 1);
    assert(best_price == 1000);

    price_found = get_best_price(price_orders, 6, DEFAULT_INSTRUMENT_ID, SELL, &best_price);
    assert(price_found == 1);
    assert(best_price == 1400);

    // Expected state includes the quantity changes made by the test itself.
    const Order expected_price_orders[] = {
        { .id = 1, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 5 },
        { .id = 2, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1100, .quantity = 0 },
        { .id = 3, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1400, .quantity = 3 },
        { .id = 4, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1300, .quantity = 0 },
        { .id = 5, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1200, .quantity = 0 },
        { .id = 6, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1250, .quantity = 0 }
    };

    for (int i = 0; i < 6; i++) {
        assert(price_orders[i].id == expected_price_orders[i].id);
        assert(price_orders[i].side == expected_price_orders[i].side);
        assert(price_orders[i].instrument_id == 
            expected_price_orders[i].instrument_id);
        assert(price_orders[i].price_cents ==
            expected_price_orders[i].price_cents);
        assert(price_orders[i].quantity ==
            expected_price_orders[i].quantity);
    }


    // Use a separate book so earlier test changes cannot affect these checks.
    Order spread_orders[] = {
    { .id = 1, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 5 },
    { .id = 2, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1400, .quantity = 3 },
    { .id = 3, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1100, .quantity = 2 },
    { .id = 4, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1300, .quantity = 4 },
    { .id = 5, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1250, .quantity = 0 },
    { .id = 6, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1150, .quantity = 0 }
    };

    int spread_cents = -1;

    int spread_found = get_spread(
        spread_orders, 6, DEFAULT_INSTRUMENT_ID, &spread_cents
    );

    // Best ask 1300 minus best bid 1100 equals 200 cents.
    assert(spread_found == 1);
    assert(spread_cents == 200);

    // Empty storage must leave output unchanged.
    spread_cents = 777;
    spread_found = get_spread(spread_orders, 0, DEFAULT_INSTRUMENT_ID, &spread_cents);

    assert(spread_found == 0);
    assert(spread_cents == 777);

    // A buy-only book has no spread.
    spread_found = get_spread(one_buy, 1, DEFAULT_INSTRUMENT_ID, &spread_cents);

    assert(spread_found == 0);
    assert(spread_cents == 777);

    // A sell-only book has no spread.
    spread_found = get_spread(one_sell, 1, DEFAULT_INSTRUMENT_ID, &spread_cents);

    assert(spread_found == 0);
    assert(spread_cents == 777);

    // Stored but inactive orders also provide no spread.
    spread_found = get_spread(inactive_prices, 2, DEFAULT_INSTRUMENT_ID, &spread_cents);

    assert(spread_found == 0);
    assert(spread_cents == 777);

    // Directly constructed books can have equal or crossed prices.
    Order spread_edges[] = {
        { .id = 10, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 1 },
        { .id = 20, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 1 }
    };

    // Equal best prices produce a valid zero spread.
    spread_found = get_spread(spread_edges, 2, DEFAULT_INSTRUMENT_ID, &spread_cents);
    assert(spread_found == 1);
    assert(spread_cents == 0);

    // A crossed book produces a valid negative spread.
    spread_edges[0].price_cents = 1100;

    spread_found = get_spread(spread_edges, 2, DEFAULT_INSTRUMENT_ID, &spread_cents);
    assert(spread_found == 1);
    assert(spread_cents == -100);

    // Check the largest positive difference between valid prices.
    spread_edges[0].price_cents = 1;
    spread_edges[1].price_cents = INT_MAX;

    spread_found = get_spread(spread_edges, 2, DEFAULT_INSTRUMENT_ID, &spread_cents);
    assert(spread_found == 1);
    assert(spread_cents == INT_MAX - 1);

    // Check the corresponding negative difference.
    spread_edges[0].price_cents = INT_MAX;
    spread_edges[1].price_cents = 1;

    spread_found = get_spread(spread_edges, 2, DEFAULT_INSTRUMENT_ID, &spread_cents);
    assert(spread_found == 1);
    assert(spread_cents == 1 - INT_MAX);

    // Simulate the best buy and sell becoming inactive.
    spread_orders[2].quantity = 0;
    spread_orders[3].quantity = 0;

    // The remaining best ask is 1400 and best bid is 1000.
    spread_found = get_spread(spread_orders, 6, DEFAULT_INSTRUMENT_ID, &spread_cents);

    assert(spread_found == 1);
    assert(spread_cents == 400);

    // Expected state includes only the changes made by this test.
    const Order expected_spread_orders[] = {
        { .id = 1, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 5 },
        { .id = 2, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1400, .quantity = 3 },
        { .id = 3, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1100, .quantity = 0 },
        { .id = 4, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1300, .quantity = 0 },
        { .id = 5, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1250, .quantity = 0 },
        { .id = 6, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1150, .quantity = 0 }
    };

    // Spread queries must not modify any original order fields.
    for (int i = 0; i < 6; i++) {
        assert(spread_orders[i].id == expected_spread_orders[i].id);
        assert(spread_orders[i].side == expected_spread_orders[i].side);
        assert(spread_orders[i].instrument_id ==
            expected_spread_orders[i].instrument_id);
        assert(spread_orders[i].price_cents ==
            expected_spread_orders[i].price_cents);
        assert(spread_orders[i].quantity ==
            expected_spread_orders[i].quantity);
    }
}

static void test_display_edge_cases() {
    Order display_orders[] = {
        { .id = 101, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 2 },
        { .id = 102, .side = SELL, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 3 }
    };

    int buy_indices[1];
    int sell_indices[1];

    printf("\n--- Display check: zero spread ---\n");
    display_order_book(
        display_orders, 2, DEFAULT_INSTRUMENT_ID, buy_indices, sell_indices, 1
    );

    // Construct a crossed book to check negative-cent formatting.
    display_orders[0].price_cents = 1005;

    printf("\n--- Display check: negative five-cent spread ---\n");
    display_order_book(
        display_orders, 2, DEFAULT_INSTRUMENT_ID, buy_indices, sell_indices, 1
    );

    printf("\n--- Display check: insufficient workspace ---\n");
    display_order_book(
        display_orders, 2, DEFAULT_INSTRUMENT_ID, buy_indices, sell_indices, 0
    );

    // Display must preserve every field of the original orders.
    assert(display_orders[0].id == 101);
    assert(display_orders[0].side == BUY);
    assert(display_orders[0].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(display_orders[0].price_cents == 1005);
    assert(display_orders[0].quantity == 2);

    assert(display_orders[1].id == 102);
    assert(display_orders[1].side == SELL);
    assert(display_orders[1].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(display_orders[1].price_cents == 1000);
    assert(display_orders[1].quantity == 3);
}

static void test_collection_filters_instruments() {
    Order orders[] = {
        {.id = 1, .side = BUY,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 2},

        {.id = 2, .side = BUY,
         .instrument_id = INSTRUMENT_MSFT,
         .price_cents = 2000, .quantity = 3},

        {.id = 3, .side = SELL,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1200, .quantity = 4},

        {.id = 4, .side = BUY,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1100, .quantity = 0},

        {.id = 5, .side = BUY,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 900, .quantity = 5}
    };

    int indices[2] = {-1, -1};

    // AAPL collection excludes MSFT, sells and inactive orders.
    int count = collect_active_indices(
        orders, 5, INSTRUMENT_AAPL, BUY, indices, 2
    );

    assert(count == 2);
    assert(indices[0] == 0);
    assert(indices[1] == 4);

    // Capacity depends only on the selected instrument and side.
    count = collect_active_indices(
        orders, 5, INSTRUMENT_MSFT, BUY, indices, 1
    );

    assert(count == 1);
    assert(indices[0] == 1);

    // Collect only the selected instrument's sells.
    count = collect_active_indices(
        orders, 5, INSTRUMENT_AAPL, SELL, indices, 1
    );

    assert(count == 1);
    assert(indices[0] == 2);

    // An instrument without orders leaves the output unchanged.
    indices[0] = 77;
    count = collect_active_indices(
        orders, 5, INSTRUMENT_GOOGL, BUY, indices, 0
    );

    assert(count == 0);
    assert(indices[0] == 77);

    // Insufficient capacity must not partially overwrite output.
    indices[0] = 77;
    indices[1] = 88;

    count = collect_active_indices(
        orders, 5, INSTRUMENT_AAPL, BUY, indices, 1
    );

    assert(count == -1);
    assert(indices[0] == 77);
    assert(indices[1] == 88);
}

static void test_prices_filter_instruments() {
    Order orders[] = {
        {.id = 1, .side = BUY,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 2},

        {.id = 2, .side = SELL,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1200, .quantity = 3},

        {.id = 3, .side = BUY,
         .instrument_id = INSTRUMENT_MSFT,
         .price_cents = 2000, .quantity = 4},

        {.id = 4, .side = SELL,
         .instrument_id = INSTRUMENT_MSFT,
         .price_cents = 2300, .quantity = 5}
    };

    int price;
    int spread;

    // MSFT's higher bid must not affect AAPL.
    assert(get_best_price(
        orders, 4, INSTRUMENT_AAPL, BUY, &price) == 1);
    assert(price == 1000);

    assert(get_best_price(
        orders, 4, INSTRUMENT_AAPL, SELL, &price) == 1);
    assert(price == 1200);

    assert(get_spread(
        orders, 4, INSTRUMENT_AAPL, &spread) == 1);
    assert(spread == 200);

    // AAPL's lower ask must not affect MSFT.
    assert(get_best_price(
        orders, 4, INSTRUMENT_MSFT, BUY, &price) == 1);
    assert(price == 2000);

    assert(get_best_price(
        orders, 4, INSTRUMENT_MSFT, SELL, &price) == 1);
    assert(price == 2300);

    assert(get_spread(
        orders, 4, INSTRUMENT_MSFT, &spread) == 1);
    assert(spread == 300);

    // Missing prices must preserve the caller's output.
    price = 77;
    assert(get_best_price(
        orders, 4, INSTRUMENT_GOOGL, BUY, &price) == 0);
    assert(price == 77);

    spread = 88;
    assert(get_spread(
        orders, 4, INSTRUMENT_GOOGL, &spread) == 0);
    assert(spread == 88);

    // Without an active AAPL sell, its spread is unavailable.
    // MSFT's active sell must not be used as a substitute.
    orders[1].quantity = 0;

    spread = 99;
    assert(get_spread(
        orders, 4, INSTRUMENT_AAPL, &spread) == 0);
    assert(spread == 99);
}

int main() {
    
    test_active_collection();
    test_price_time_sorting();
    test_best_prices_and_spread();
    test_display_edge_cases();
    test_collection_filters_instruments();
    test_prices_filter_instruments();

    printf("All order book tests passed.\n");
    return 0;
}