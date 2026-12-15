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

        // Start with an empty trade history for this test case.
        Trade trades[10] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, existing, 0,
            trades, 10, &trade_count, &next_trade_id
        );

        // An empty book ends normally without recording any execution.
        assert(result == MATCH_COMPLETE);
        assert(trade_count == 0);
        assert(next_trade_id == 1);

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

        // Each case starts with an empty execution history.
        Trade trades[10] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, existing, 1,
            trades, 10, &trade_count, &next_trade_id
        );

        // No compatible execution exists, so history stays empty.
        assert(result == MATCH_COMPLETE);
        assert(trade_count == 0);
        assert(next_trade_id == 1);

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

static void test_inactive_orders_do_not_match() {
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

        // Each case starts with an empty execution history.
        Trade trades[10] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, existing, 1,
            trades, 10, &trade_count, &next_trade_id
        );

        // No compatible execution exists, so history stays empty.
        assert(result == MATCH_COMPLETE);
        assert(trade_count == 0);
        assert(next_trade_id == 1);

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

static void test_incompatible_prices_do_not_match() {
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

        // Each case starts with an empty execution history.
        Trade trades[10] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, existing, 1,
            trades, 10, &trade_count, &next_trade_id
        );

        // No compatible execution exists, so history stays empty.
        assert(result == MATCH_COMPLETE);
        assert(trade_count == 0);
        assert(next_trade_id == 1);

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

static void test_exact_price_full_and_partial_fills() {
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

            // Each fill case starts with a separate execution history.
            Trade trades[10] = {0};
            int trade_count = 0;
            int next_trade_id = 1;

            MatchResult result = match_order(
                &incoming, existing, 1,
                trades, 10, &trade_count, &next_trade_id
            );

            // Matching ends normally, including when available liquidity runs out.
            assert(result == MATCH_COMPLETE);
            assert(trade_count == 1);
            assert(next_trade_id == 2);

            // Verify every field of the recorded execution.
            assert(trades[0].id == 1);
            assert(trades[0].buy_order_id == (side == BUY ? 20 : 10));
            assert(trades[0].sell_order_id == (side == SELL ? 20 : 10));
            assert(trades[0].instrument_id == DEFAULT_INSTRUMENT_ID);
            assert(trades[0].price_cents == 1000);
            assert(trades[0].quantity == expected_trade);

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

static void test_best_price_priority() {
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

        // Start a separate execution history for each incoming side.
        Trade trades[10] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, existing, 2,
            trades, 10, &trade_count, &next_trade_id
        );

        assert(result == MATCH_COMPLETE);
        assert(trade_count == 1);
        assert(next_trade_id == 2);

        // The later, better-priced resting order has ID 20.
        assert(trades[0].id == 1);
        assert(trades[0].buy_order_id == (side == BUY ? 30 : 20));
        assert(trades[0].sell_order_id == (side == SELL ? 30 : 20));
        assert(trades[0].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(trades[0].price_cents == better_price);
        assert(trades[0].quantity == 2);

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

static void test_equal_price_arrival_priority() {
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

        // Start a separate execution history for each incoming side.
        Trade trades[10] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, existing, 2,
            trades, 10, &trade_count, &next_trade_id
        );

        assert(result == MATCH_COMPLETE);
        assert(trade_count == 1);
        assert(next_trade_id == 2);

        // The earlier resting order is ID 90, despite its larger ID.
        assert(trades[0].id == 1);
        assert(trades[0].buy_order_id == (side == BUY ? 100 : 90));
        assert(trades[0].sell_order_id == (side == SELL ? 100 : 90));
        assert(trades[0].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(trades[0].price_cents == 1000);
        assert(trades[0].quantity == 2);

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

static void test_multiple_matches_and_unrelated_orders() {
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

        // Keep all executions from this incoming order in one history.
        Trade trades[10] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, existing, 6,
            trades, 10, &trade_count, &next_trade_id
        );

        assert(result == MATCH_COMPLETE);
        assert(trade_count == 3);
        assert(next_trade_id == 4);

        // Verify price-time execution order and sequential trade IDs.
        const int expected_resting_ids[] = {20, 30, 10};
        const int expected_quantities[] = {2, 3, 2};
        const int expected_prices[] = {
            best_price, best_price, next_price
        };

        for (int i = 0; i < 3; i++) {
            assert(trades[i].id == i + 1);
            assert(trades[i].buy_order_id ==
                (side == BUY ? 100 : expected_resting_ids[i]));
            assert(trades[i].sell_order_id ==
                (side == SELL ? 100 : expected_resting_ids[i]));
            assert(trades[i].instrument_id == DEFAULT_INSTRUMENT_ID);
            assert(trades[i].price_cents == expected_prices[i]);
            assert(trades[i].quantity == expected_quantities[i]);
        }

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

static void test_zero_trade_capacity_prevents_execution() {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        Order existing[] = {
            { .id = 10, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = 1000, .quantity = 3 }
        };

        Order incoming = {
            .id = 20, .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = 1000, .quantity = 2
        };

        // Valid backing storage exists, but no trade slots are available.
        Trade trades[1] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, existing, 1,
            trades, 0, &trade_count, &next_trade_id
        );

        // A compatible execution exists, but recording cannot proceed.
        assert(result == MATCH_TRADE_CAPACITY);
        assert(trade_count == 0);
        assert(next_trade_id == 1);

        // Neither order may lose quantity for an unrecorded execution.
        assert(incoming.id == 20);
        assert(incoming.side == (OrderSide)side);
        assert(incoming.instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(incoming.price_cents == 1000);
        assert(incoming.quantity == 2);

        assert(existing[0].id == 10);
        assert(existing[0].side == opposite);
        assert(existing[0].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(existing[0].price_cents == 1000);
        assert(existing[0].quantity == 3);

        // Rejected recording must not write to backing storage.
        assert(trades[0].id == 0);
        assert(trades[0].buy_order_id == 0);
        assert(trades[0].sell_order_id == 0);
        assert(trades[0].instrument_id == 0);
        assert(trades[0].price_cents == 0);
        assert(trades[0].quantity == 0);
    }
}

static void test_trade_capacity_reached_mid_match() {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        Order existing[] = {
            { .id = 10, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = 1000, .quantity = 2 },

            { .id = 20, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = 1000, .quantity = 3 }
        };

        Order incoming = {
            .id = 30, .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = 1000, .quantity = 4
        };

        // There is room for only the first execution.
        Trade trades[1] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, existing, 2,
            trades, 1, &trade_count, &next_trade_id
        );

        assert(result == MATCH_TRADE_CAPACITY);
        assert(trade_count == 1);
        assert(next_trade_id == 2);

        // First execution completed; second execution did not happen.
        assert(incoming.quantity == 2);
        assert(existing[0].quantity == 0);
        assert(existing[1].quantity == 3);

        // The completed trade remains stored correctly.
        assert(trades[0].id == 1);
        assert(trades[0].buy_order_id == (side == BUY ? 30 : 10));
        assert(trades[0].sell_order_id == (side == SELL ? 30 : 10));
        assert(trades[0].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(trades[0].price_cents == 1000);
        assert(trades[0].quantity == 2);

        // Executed quantities must agree across orders and history.
        assert(4 - incoming.quantity == trades[0].quantity);
        assert((2 - existing[0].quantity) +
               (3 - existing[1].quantity) == trades[0].quantity);
    }
}

static void test_final_trade_slot_completes_order() {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        Order existing[] = {
            { .id = 10, .side = opposite,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = 1000, .quantity = 3 }
        };

        Order incoming = {
            .id = 20, .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = 1000, .quantity = 2
        };

        Trade trades[1] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, existing, 1,
            trades, 1, &trade_count, &next_trade_id
        );

        // Storage is now full, but no further execution is needed.
        assert(result == MATCH_COMPLETE);
        assert(incoming.quantity == 0);
        assert(existing[0].quantity == 1);
        assert(trade_count == 1);
        assert(next_trade_id == 2);

        assert(trades[0].id == 1);
        assert(trades[0].buy_order_id == (side == BUY ? 20 : 10));
        assert(trades[0].sell_order_id == (side == SELL ? 20 : 10));
        assert(trades[0].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(trades[0].price_cents == 1000);
        assert(trades[0].quantity == 2);
    }
}

static void test_full_trade_storage_without_match() {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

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
            .price_cents = incoming_price, .quantity = 2
        };

        // The history is already full with an earlier execution.
        Trade trades[1] = {
            { .id = 1, .buy_order_id = 50, .sell_order_id = 60,
              .instrument_id = DEFAULT_INSTRUMENT_ID,
              .price_cents = 900, .quantity = 4 }
        };
        int trade_count = 1;
        int next_trade_id = 2;

        MatchResult result = match_order(
            &incoming, existing, 1,
            trades, 1, &trade_count, &next_trade_id
        );

        // No compatible execution exists, so capacity does not block anything.
        assert(result == MATCH_COMPLETE);
        assert(incoming.quantity == 2);
        assert(existing[0].quantity == 3);
        assert(trade_count == 1);
        assert(next_trade_id == 2);

        // The earlier history must remain unchanged.
        assert(trades[0].id == 1);
        assert(trades[0].buy_order_id == 50);
        assert(trades[0].sell_order_id == 60);
        assert(trades[0].instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(trades[0].price_cents == 900);
        assert(trades[0].quantity == 4);
    }
}

static void test_different_instruments_do_not_match() {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        Order existing[] = {
            { .id = 10, .side = opposite,
              .instrument_id = 2,
              .price_cents = 1000, .quantity = 3 }
        };

        Order incoming = {
            .id = 20, .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = 1000, .quantity = 2
        };

        Trade trades[1] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, existing, 1,
            trades, 1, &trade_count, &next_trade_id
        );

        // Prices match, but instruments differ: no execution is allowed.
        assert(result == MATCH_COMPLETE);
        assert(trade_count == 0);
        assert(next_trade_id == 1);

        assert(incoming.id == 20);
        assert(incoming.side == (OrderSide)side);
        assert(incoming.instrument_id == DEFAULT_INSTRUMENT_ID);
        assert(incoming.price_cents == 1000);
        assert(incoming.quantity == 2);

        assert(existing[0].id == 10);
        assert(existing[0].side == opposite);
        assert(existing[0].instrument_id == 2);
        assert(existing[0].price_cents == 1000);
        assert(existing[0].quantity == 3);

        // No trade record should have been written.
        assert(trades[0].id == 0);
        assert(trades[0].buy_order_id == 0);
        assert(trades[0].sell_order_id == 0);
        assert(trades[0].instrument_id == 0);
        assert(trades[0].price_cents == 0);
        assert(trades[0].quantity == 0);
    }
}

static void test_market_buy_multiple_prices() {
    // Store the more expensive sell first to check best-price priority.
    Order orders[] = {
        {.id = 1, .side = SELL, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1050, .quantity = 4},

        {.id = 2, .side = SELL, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 2}
    };

    Order incoming = {
        .id = 3,
        .side = BUY,
        .order_type = ORDER_MARKET,
        .instrument_id = INSTRUMENT_AAPL,
        .price_cents = 0,  // Unused for a market order.
        .quantity = 5
    };

    Trade trades[2] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    MatchResult result = match_order(
        &incoming, orders, 2,
        trades, 2, &trade_count, &next_trade_id
    );

    // Buy all 5 units through two executions.
    assert(result == MATCH_COMPLETE);
    assert(incoming.quantity == 0);
    assert(incoming.price_cents == 0);
    assert(incoming.order_type == ORDER_MARKET);
    assert(trade_count == 2);
    assert(next_trade_id == 3);

    // The cheaper sell fills first, despite appearing later in storage.
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 3);
    assert(trades[0].sell_order_id == 2);
    assert(trades[0].instrument_id == INSTRUMENT_AAPL);
    assert(trades[0].price_cents == 1000);
    assert(trades[0].quantity == 2);

    // The remaining 3 units execute at the next sell price.
    assert(trades[1].id == 2);
    assert(trades[1].buy_order_id == 3);
    assert(trades[1].sell_order_id == 1);
    assert(trades[1].instrument_id == INSTRUMENT_AAPL);
    assert(trades[1].price_cents == 1050);
    assert(trades[1].quantity == 3);

    assert(orders[0].quantity == 1);
    assert(orders[1].quantity == 0);
}

static void test_market_order_insufficient_liquidity() {
    // Check both market buys and market sells.
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        Order orders[] = {
            {.id = 1, .side = opposite,
             .order_type = ORDER_LIMIT,
             .instrument_id = INSTRUMENT_AAPL,
             .price_cents = 1000, .quantity = 2}
        };

        Order incoming = {
            .id = 2,
            .side = (OrderSide)side,
            .order_type = ORDER_MARKET,
            .instrument_id = INSTRUMENT_AAPL,
            .price_cents = 0,
            .quantity = 5
        };

        Trade trades[1] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, orders, 1,
            trades, 1, &trade_count, &next_trade_id
        );

        // Liquidity ran out normally; storage did not block a trade.
        assert(result == MATCH_COMPLETE);

        // Only 2 of the requested 5 units could execute.
        assert(incoming.quantity == 3);
        assert(orders[0].quantity == 0);
        assert(trade_count == 1);
        assert(next_trade_id == 2);

        assert(trades[0].id == 1);
        assert(trades[0].instrument_id == INSTRUMENT_AAPL);
        assert(trades[0].price_cents == 1000);
        assert(trades[0].quantity == 2);

        if (side == BUY) {
            assert(trades[0].buy_order_id == 2);
            assert(trades[0].sell_order_id == 1);
        } else {
            assert(trades[0].buy_order_id == 1);
            assert(trades[0].sell_order_id == 2);
        }
    }
}

static void test_market_sell_multiple_prices() {
    // Store the lower bid first to check best-price priority.
    Order orders[] = {
        {.id = 1, .side = BUY, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 4},

        {.id = 2, .side = BUY, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1100, .quantity = 2}
    };

    Order incoming = {
        .id = 3,
        .side = SELL,
        .order_type = ORDER_MARKET,
        .instrument_id = INSTRUMENT_AAPL,
        .price_cents = 0,
        .quantity = 5
    };

    Trade trades[2] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    MatchResult result = match_order(
        &incoming, orders, 2,
        trades, 2, &trade_count, &next_trade_id
    );

    assert(result == MATCH_COMPLETE);
    assert(incoming.quantity == 0);
    assert(incoming.price_cents == 0);
    assert(incoming.order_type == ORDER_MARKET);
    assert(trade_count == 2);
    assert(next_trade_id == 3);

    // Sell to the highest bid first.
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 2);
    assert(trades[0].sell_order_id == 3);
    assert(trades[0].instrument_id == INSTRUMENT_AAPL);
    assert(trades[0].price_cents == 1100);
    assert(trades[0].quantity == 2);

    // Sell the remaining 3 units to the next bid.
    assert(trades[1].id == 2);
    assert(trades[1].buy_order_id == 1);
    assert(trades[1].sell_order_id == 3);
    assert(trades[1].instrument_id == INSTRUMENT_AAPL);
    assert(trades[1].price_cents == 1000);
    assert(trades[1].quantity == 3);

    assert(orders[0].quantity == 1);
    assert(orders[1].quantity == 0);
}

static void test_market_order_without_liquidity() {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        Order orders[] = {
            // Same-side orders cannot provide liquidity.
            {.id = 1, .side = (OrderSide)side,
             .order_type = ORDER_LIMIT,
             .instrument_id = INSTRUMENT_AAPL,
             .price_cents = 1000, .quantity = 2},

            // Another instrument must not provide liquidity.
            {.id = 2, .side = opposite,
             .order_type = ORDER_LIMIT,
             .instrument_id = INSTRUMENT_MSFT,
             .price_cents = 1000, .quantity = 3},

            // Filled orders cannot provide liquidity.
            {.id = 3, .side = opposite,
             .order_type = ORDER_LIMIT,
             .instrument_id = INSTRUMENT_AAPL,
             .price_cents = 1000, .quantity = 0}
        };

        // Check both an empty book and a book with no eligible orders.
        for (int count = 0; count <= 3; count += 3) {
            Order incoming = {
                .id = 4,
                .side = (OrderSide)side,
                .order_type = ORDER_MARKET,
                .instrument_id = INSTRUMENT_AAPL,
                .price_cents = 0,
                .quantity = 5
            };

            Trade trades[1] = {0};
            int trade_count = 0;
            int next_trade_id = 1;

            MatchResult result = match_order(
                &incoming, orders, count,
                trades, 1, &trade_count, &next_trade_id
            );

            // No execution means the full quantity remains unfilled.
            assert(result == MATCH_COMPLETE);
            assert(incoming.quantity == 5);
            assert(trade_count == 0);
            assert(next_trade_id == 1);
            assert(trades[0].id == 0);

            // Unrelated and inactive orders remain unchanged.
            assert(orders[0].quantity == 2);
            assert(orders[1].quantity == 3);
            assert(orders[2].quantity == 0);
        }
    }
}

static void test_market_order_trade_capacity() {
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        // Test no free trade slots, then one free slot.
        for (int capacity = 0; capacity <= 1; capacity++) {
            Order orders[] = {
                {.id = 1, .side = opposite,
                 .order_type = ORDER_LIMIT,
                 .instrument_id = INSTRUMENT_AAPL,
                 .price_cents = 1000, .quantity = 2},

                {.id = 2, .side = opposite,
                 .order_type = ORDER_LIMIT,
                 .instrument_id = INSTRUMENT_AAPL,
                 .price_cents = 1000, .quantity = 3}
            };

            Order incoming = {
                .id = 3,
                .side = (OrderSide)side,
                .order_type = ORDER_MARKET,
                .instrument_id = INSTRUMENT_AAPL,
                .price_cents = 0,
                .quantity = 5
            };

            Trade trades[1] = {0};
            int trade_count = 0;
            int next_trade_id = 1;

            MatchResult result = match_order(
                &incoming, orders, 2,
                trades, capacity, &trade_count, &next_trade_id
            );

            assert(result == MATCH_TRADE_CAPACITY);

            if (capacity == 0) {
                // A blocked execution must not change quantities or IDs.
                assert(incoming.quantity == 5);
                assert(orders[0].quantity == 2);
                assert(orders[1].quantity == 3);
                assert(trade_count == 0);
                assert(next_trade_id == 1);
                assert(trades[0].id == 0);
            } else {
                // Preserve the first execution; block the second.
                assert(incoming.quantity == 3);
                assert(orders[0].quantity == 0);
                assert(orders[1].quantity == 3);
                assert(trade_count == 1);
                assert(next_trade_id == 2);

                assert(trades[0].id == 1);
                assert(trades[0].instrument_id == INSTRUMENT_AAPL);
                assert(trades[0].price_cents == 1000);
                assert(trades[0].quantity == 2);

                if (side == BUY) {
                    assert(trades[0].buy_order_id == 3);
                    assert(trades[0].sell_order_id == 1);
                } else {
                    assert(trades[0].buy_order_id == 1);
                    assert(trades[0].sell_order_id == 3);
                }
            }
        }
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
    test_zero_trade_capacity_prevents_execution();
    test_trade_capacity_reached_mid_match();
    test_final_trade_slot_completes_order();
    test_full_trade_storage_without_match();
    test_different_instruments_do_not_match();

    test_market_buy_multiple_prices();
    test_market_sell_multiple_prices();
    test_market_order_insufficient_liquidity();
    test_market_order_without_liquidity();
    test_market_order_trade_capacity();

    printf("Matching tests passed.\n");
    return 0;
}