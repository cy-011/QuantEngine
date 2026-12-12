#include <assert.h>
#include <stdio.h>

#include "matching_engine.h"

static void test_empty_book() {
    // Provide valid storage, buy tell the matcher no orders are stored.
    Order existing[1] = {0};

    for (int side = BUY; side <= SELL; side++) {
        Order incoming = {
            .id = 1,
            .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = 1000,
            .quantity = 5
        };

        match_order(&incoming, existing, 0);

        // Nothing can trade, so every incoming field stays unchanged.
        assert(incoming.id == 1);
        assert(incoming.side == (OrderSide)side);
        assert(incoming.instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(incoming.price_cents == 1000);
        assert(incoming.quantity == 5);

        // The matcher must not touch storage outside the stated count.
        assert(existing[0].id == 0);
        assert(existing[0].side == BUY);
        assert(existing[0].instrument_id == 0);
        assert(existing[0].price_cents == 0);
        assert(existing[0].quantity == 0);
    }
}

static void test_same_side_orders_do_not_match() {
    for (int side = BUY; side <= SELL; side++) {
        Order existing[] = {
            {
                .id = 10,
                .side = (OrderSide)side,
                .instrument_id = DEFAULT_INSTRUMENT_ID,
                .price_cents = 1000,
                .quantity = 3
            }
        };

        Order incoming = {
            .id = 20,
            .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = 1000,
            .quantity = 5
        };

        match_order(&incoming, existing, 1);

        // Equal prices cannot cause orders on the same side to trade.
        assert(incoming.id == 20);
        assert(incoming.side == (OrderSide)side);
        assert(incoming.instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(incoming.price_cents == 1000);
        assert(incoming.quantity == 5);

        assert(existing[0].id == 10);
        assert(existing[0].side == (OrderSide)side);
        assert(existing[0].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(existing[0].price_cents == 1000);
        assert(existing[0].quantity == 3);
    }
}

static void test_inactive_orders_do_not_match(void) {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        // Prices are compatible, but the resting order is inactive.
        Order existing[] = {
            { .id = 10, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = 1000, .quantity = 0 }
        };

        Order incoming = {
            .id = 20, .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = 1000, .quantity = 5
        };

        match_order(&incoming, existing, 1);

        assert(incoming.id == 20);
        assert(incoming.side == (OrderSide)side);
        assert(incoming.instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(incoming.price_cents == 1000);
        assert(incoming.quantity == 5);

        assert(existing[0].id == 10);
        assert(existing[0].side == opposite);
        assert(existing[0].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(existing[0].price_cents == 1000);
        assert(existing[0].quantity == 0);
    }
}

static void test_incompatible_prices_do_not_match(void) {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        // Buy limit 1000 cannot meet sell limit 1100.
        int incoming_price = side == BUY ? 1000 : 1100;
        int resting_price = side == BUY ? 1100 : 1000;

        Order existing[] = {
            { .id = 10, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = resting_price, .quantity = 3 }
        };

        Order incoming = {
            .id = 20, .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = incoming_price, .quantity = 5
        };

        match_order(&incoming, existing, 1);

        // Both quantities and all other fields must remain unchanged.
        assert(incoming.id == 20);
        assert(incoming.side == (OrderSide)side);
        assert(incoming.instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(incoming.price_cents == incoming_price);
        assert(incoming.quantity == 5);

        assert(existing[0].id == 10);
        assert(existing[0].side == opposite);
        assert(existing[0].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(existing[0].price_cents == resting_price);
        assert(existing[0].quantity == 3);
    }
}

static void test_exact_price_full_and_partial_fills(void) {
    // Cases: equal quantities, smaller incoming, larger incoming.
    const int incoming_quantities[] = {3, 2, 5};
    const int resting_quantities[] = {3, 5, 2};

    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        for (int test = 0; test < 3; test++) {
            Order existing[] = {
                { .id = 10, .side = opposite,
                    .instrument_id = DEFAULT_INSTRUMENT_ID,
                  .price_cents = 1000,
                  .quantity = resting_quantities[test] }
            };

            Order incoming = {
                .id = 20, .side = (OrderSide)side,
                .instrument_id = DEFAULT_INSTRUMENT_ID,
                .price_cents = 1000,
                .quantity = incoming_quantities[test]
            };

            // The execution quantity is the smaller available quantity.
            int expected_trade = incoming_quantities[test];

            if (resting_quantities[test] < expected_trade) {
                expected_trade = resting_quantities[test];
            }

            match_order(&incoming, existing, 1);

            assert(incoming.quantity ==
                   incoming_quantities[test] - expected_trade);
            assert(existing[0].quantity ==
                   resting_quantities[test] - expected_trade);

            // Both sides must lose exactly the same quantity.
            assert(incoming_quantities[test] - incoming.quantity ==
                   resting_quantities[test] - existing[0].quantity);

            // Matching must preserve identities, sides and limit prices.
            assert(incoming.id == 20);
            assert(incoming.side == (OrderSide)side);
            assert(incoming.instrument_id == DEFAULT_INSTRUMENT_ID);
            assert(incoming.price_cents == 1000);

            assert(existing[0].id == 10);
            assert(existing[0].side == opposite);
            assert(existing[0].instrument_id == DEFAULT_INSTRUMENT_ID);
            assert(existing[0].price_cents == 1000);
        }
    }
}

static void test_best_price_priority(void) {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        // Incoming buys prefer lower sells; incoming sells prefer higher buys.
        int earlier_price = side == BUY ? 1100 : 1000;
        int better_price = side == BUY ? 1000 : 1100;
        int incoming_price = side == BUY ? 1200 : 900;

        Order existing[] = {
            { .id = 10, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = earlier_price, .quantity = 3 },
            { .id = 20, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = better_price, .quantity = 3 }
        };

        Order incoming = {
            .id = 30, .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = incoming_price, .quantity = 2
        };

        match_order(&incoming, existing, 2);

        // Only the later, better-priced order should trade.
        assert(incoming.quantity == 0);
        assert(existing[0].quantity == 3);
        assert(existing[1].quantity == 1);

        // Verify quantity conservation.
        assert(2 - incoming.quantity ==
               (3 - existing[0].quantity) +
               (3 - existing[1].quantity));

        // Matching must preserve all other order fields.
        assert(incoming.id == 30);
        assert(incoming.side == (OrderSide)side);
        assert(incoming.instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(incoming.price_cents == incoming_price);

        assert(existing[0].id == 10);
        assert(existing[0].side == opposite);
        assert(existing[0].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(existing[0].price_cents == earlier_price);

        assert(existing[1].id == 20);
        assert(existing[1].side == opposite);
        assert(existing[1].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(existing[1].price_cents == better_price);
    }
}

static void test_equal_price_arrival_priority(void) {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        // Array position represents arrival order, regardless of ID value.
        Order existing[] = {
            { .id = 90, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = 1000, .quantity = 3 },
            { .id = 10, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = 1000, .quantity = 3 }
        };

        Order incoming = {
            .id = 100, .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = 1000, .quantity = 2
        };

        match_order(&incoming, existing, 2);

        // The first array entry must trade before the second.
        assert(incoming.quantity == 0);
        assert(existing[0].quantity == 1);
        assert(existing[1].quantity == 3);

        // Both sides must lose the same total quantity.
        assert(2 - incoming.quantity ==
               (3 - existing[0].quantity) +
               (3 - existing[1].quantity));

        // Preserve identities, sides and prices.
        assert(incoming.id == 100);
        assert(incoming.side == (OrderSide)side);
        assert(incoming.instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(incoming.price_cents == 1000);

        assert(existing[0].id == 90);
        assert(existing[0].side == opposite);
        assert(existing[0].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(existing[0].price_cents == 1000);

        assert(existing[1].id == 10);
        assert(existing[1].side == opposite);
        assert(existing[1].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(existing[1].price_cents == 1000);
    }
}

static void test_multiple_matches_and_unrelated_orders(void) {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        int best_price = side == BUY ? 1000 : 1200;
        int next_price = 1100;
        int incompatible_price = side == BUY ? 1300 : 900;
        int incoming_price = side == BUY ? 1200 : 1000;

        Order existing[] = {
            // Earlier arrival, but worse price than index 1.
            { .id = 10, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = next_price, .quantity = 4 },

            { .id = 20, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = best_price, .quantity = 2 },

            // Later order at the same best price.
            { .id = 30, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = best_price, .quantity = 3 },

            // These orders must remain untouched.
            { .id = 40, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = incompatible_price, .quantity = 6 },

            { .id = 50, .side = (OrderSide)side,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = best_price, .quantity = 7 },

            { .id = 60, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = best_price, .quantity = 0 }
        };

        Order before[6];

        // Save original fields for comparison after matching.
        for (int i = 0; i < 6; i++) {
            before[i] = existing[i];
        }

        Order incoming = {
            .id = 100, .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = incoming_price, .quantity = 7
        };

        match_order(&incoming, existing, 6);

        // Consume 2 + 3 at the best price, then 2 at the next price.
        assert(incoming.quantity == 0);
        assert(existing[0].quantity == 2);
        assert(existing[1].quantity == 0);
        assert(existing[2].quantity == 0);

        int resting_reduction = 0;

        for (int i = 0; i < 6; i++) {
            resting_reduction += before[i].quantity -
                                 existing[i].quantity;

            assert(existing[i].id == before[i].id);
            assert(existing[i].side == before[i].side);
            assert(existing[i].instrument_id == before[i].instrument_id);
            assert(existing[i].price_cents == before[i].price_cents);

            // Incompatible, same-side and inactive orders stay unchanged.
            if (i >= 3) {
                assert(existing[i].quantity == before[i].quantity);
            }
        }

        assert(resting_reduction == 7 - incoming.quantity);
        assert(incoming.id == 100);
        assert(incoming.side == (OrderSide)side);
        assert(incoming.instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(incoming.price_cents == incoming_price);
    }
}

int main() {

    test_empty_book();
    test_same_side_orders_do_not_match();
    test_inactive_orders_do_not_match();
    test_incompatible_prices_do_not_match();
    test_exact_price_full_and_partial_fills();
    test_best_price_priority();
    test_equal_price_arrival_priority();
    test_multiple_matches_and_unrelated_orders();

    printf("Matching tests passed.\n");
    return 0;
}