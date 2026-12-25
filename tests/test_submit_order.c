#include <assert.h>
#include <stdio.h>

#include "order.h"

static void test_limit_order_without_match(void) {
    Order orders[2] = {0};
    int order_count = 0;
    int next_order_id = 1;

    Trade trades[2] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    SubmitResult result = submit_order(
        BUY, ORDER_LIMIT, INSTRUMENT_AAPL, 1000, 5,
        orders, 2, &order_count, &next_order_id,
        trades, 2, &trade_count, &next_trade_id
    );

    // The accepted order rests because no sell is available.
    assert(result.status == SUBMIT_ACCEPTED);
    assert(result.order_id == 1);
    assert(result.requested_quantity == 5);
    assert(result.filled_quantity == 0);
    assert(result.resting_quantity == 5);
    assert(result.cancelled_quantity == 0);
    assert(result.trade_capacity_stop == 0);

    // Acceptance consumes one order slot and one order ID.
    assert(order_count == 1);
    assert(next_order_id == 2);
    assert(orders[0].id == 1);
    assert(orders[0].side == BUY);
    assert(orders[0].order_type == ORDER_LIMIT);
    assert(orders[0].instrument_id == INSTRUMENT_AAPL);
    assert(orders[0].price_cents == 1000);
    assert(orders[0].quantity == 5);

    // No matching means no trade record or trade ID is created.
    assert(trade_count == 0);
    assert(next_trade_id == 1);
    assert(trades[0].id == 0);
}

static void test_limit_order_partial_fill(void) {
    Order orders[2] = {
        {.id = 1, .side = SELL, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 2}
    };

    int order_count = 1;
    int next_order_id = 2;

    Trade trades[2] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    // Buy 5 units, but only 2 are available.
    SubmitResult result = submit_order(
        BUY, ORDER_LIMIT, INSTRUMENT_AAPL, 1050, 5,
        orders, 2, &order_count, &next_order_id,
        trades, 2, &trade_count, &next_trade_id
    );

    assert(result.status == SUBMIT_ACCEPTED);
    assert(result.order_id == 2);
    assert(result.requested_quantity == 5);
    assert(result.filled_quantity == 2);
    assert(result.resting_quantity == 3);
    assert(result.cancelled_quantity == 0);
    assert(result.trade_capacity_stop == 0);

    // The sell fills; the buy remainder rests at its own limit price.
    assert(order_count == 2);
    assert(next_order_id == 3);
    assert(orders[0].quantity == 0);
    assert(orders[1].id == 2);
    assert(orders[1].side == BUY);
    assert(orders[1].order_type == ORDER_LIMIT);
    assert(orders[1].instrument_id == INSTRUMENT_AAPL);
    assert(orders[1].price_cents == 1050);
    assert(orders[1].quantity == 3);

    // Execution uses the existing sell's price, not the incoming limit.
    assert(trade_count == 1);
    assert(next_trade_id == 2);
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 2);
    assert(trades[0].sell_order_id == 1);
    assert(trades[0].instrument_id == INSTRUMENT_AAPL);
    assert(trades[0].price_cents == 1000);
    assert(trades[0].quantity == 2);
}

static void test_market_order_partial_fill(void) {
    Order orders[1] = {
        {.id = 1, .side = SELL, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 2}
    };

    int order_count = 1;
    int next_order_id = 2;

    Trade trades[2] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    // The only storage slot is occupied, but market orders need no slot.
    SubmitResult result = submit_order(
        BUY, ORDER_MARKET, INSTRUMENT_AAPL, 0, 5,
        orders, 1, &order_count, &next_order_id,
        trades, 2, &trade_count, &next_trade_id
    );

    assert(result.status == SUBMIT_ACCEPTED);
    assert(result.order_id == 2);
    assert(result.requested_quantity == 5);
    assert(result.filled_quantity == 2);
    assert(result.resting_quantity == 0);
    assert(result.cancelled_quantity == 3);
    assert(result.trade_capacity_stop == 0);

    // Only the existing sell remains in storage, now fully filled.
    assert(order_count == 1);
    assert(next_order_id == 3);
    assert(orders[0].id == 1);
    assert(orders[0].side == SELL);
    assert(orders[0].order_type == ORDER_LIMIT);
    assert(orders[0].instrument_id == INSTRUMENT_AAPL);
    assert(orders[0].price_cents == 1000);
    assert(orders[0].quantity == 0);

    assert(trade_count == 1);
    assert(next_trade_id == 2);
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 2);
    assert(trades[0].sell_order_id == 1);
    assert(trades[0].instrument_id == INSTRUMENT_AAPL);
    assert(trades[0].price_cents == 1000);
    assert(trades[0].quantity == 2);
}

static void test_invalid_submission_preserves_state(void) {
    Order orders[1] = {
        {.id = 1, .side = SELL, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 0}
    };

    int order_count = 1;
    int next_order_id = 3;

    Trade trades[1] = {
        {.id = 1, .buy_order_id = 2, .sell_order_id = 1,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 2}
    };

    int trade_count = 1;
    int next_trade_id = 2;

    // Start with valid values, then invalidate one field per case.
    for (int test_case = 0; test_case < 6; test_case++) {
        OrderSide side = BUY;
        OrderType type = ORDER_LIMIT;
        int instrument = INSTRUMENT_AAPL;
        int price = 1000;
        int quantity = 5;

        switch (test_case) {
            case 0: side = (OrderSide)99; break;
            case 1: type = (OrderType)99; break;
            case 2: instrument = 99; break;
            case 3: quantity = 0; break;
            case 4: price = 0; break;
            case 5: type = ORDER_MARKET; break;
            // Case 5 keeps price 1000, which is invalid for MARKET.
        }

        SubmitResult result = submit_order(
            side, type, instrument, price, quantity,
            orders, 1, &order_count, &next_order_id,
            trades, 1, &trade_count, &next_trade_id
        );

        assert(result.status == SUBMIT_INVALID);
        assert(result.order_id == 0);
        assert(result.requested_quantity == 0);
        assert(result.filled_quantity == 0);
        assert(result.resting_quantity == 0);
        assert(result.cancelled_quantity == 0);
        assert(result.trade_capacity_stop == 0);

        // Invalid values must be rejected before compaction.
        assert(order_count == 1);
        assert(next_order_id == 3);
        assert(orders[0].id == 1);
        assert(orders[0].side == SELL);
        assert(orders[0].order_type == ORDER_LIMIT);
        assert(orders[0].instrument_id == INSTRUMENT_AAPL);
        assert(orders[0].price_cents == 1000);
        assert(orders[0].quantity == 0);

        // Existing execution history and counters stay unchanged.
        assert(trade_count == 1);
        assert(next_trade_id == 2);
        assert(trades[0].id == 1);
        assert(trades[0].buy_order_id == 2);
        assert(trades[0].sell_order_id == 1);
        assert(trades[0].instrument_id == INSTRUMENT_AAPL);
        assert(trades[0].price_cents == 1000);
        assert(trades[0].quantity == 2);
    }
}

static void test_limit_capacity_and_reclaim(void) {
    Order orders[1] = {
        {.id = 1, .side = SELL, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 2}
    };

    int order_count = 1;
    int next_order_id = 2;

    Trade trades[1] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    // The buy could match, but full active storage must reject it first.
    SubmitResult result = submit_order(
        BUY, ORDER_LIMIT, INSTRUMENT_AAPL, 1000, 5,
        orders, 1, &order_count, &next_order_id,
        trades, 1, &trade_count, &next_trade_id
    );

    assert(result.status == SUBMIT_ORDER_CAPACITY);
    assert(result.order_id == 0);
    assert(result.requested_quantity == 5);
    assert(result.filled_quantity == 0);
    assert(result.resting_quantity == 0);
    assert(result.cancelled_quantity == 0);
    assert(result.trade_capacity_stop == 0);

    // Rejection must happen before matching or consuming an ID.
    assert(order_count == 1);
    assert(next_order_id == 2);
    assert(orders[0].id == 1);
    assert(orders[0].quantity == 2);
    assert(trade_count == 0);
    assert(next_trade_id == 1);

    // Cancel the existing order to make its slot reclaimable.
    assert(cancel_order(orders, order_count, 1) == 1);

    result = submit_order(
        BUY, ORDER_LIMIT, INSTRUMENT_AAPL, 1000, 5,
        orders, 1, &order_count, &next_order_id,
        trades, 1, &trade_count, &next_trade_id
    );

    // Compaction frees the slot; the same next ID can now be assigned.
    assert(result.status == SUBMIT_ACCEPTED);
    assert(result.order_id == 2);
    assert(result.requested_quantity == 5);
    assert(result.filled_quantity == 0);
    assert(result.resting_quantity == 5);
    assert(result.cancelled_quantity == 0);
    assert(result.trade_capacity_stop == 0);

    assert(order_count == 1);
    assert(next_order_id == 3);
    assert(orders[0].id == 2);
    assert(orders[0].side == BUY);
    assert(orders[0].order_type == ORDER_LIMIT);
    assert(orders[0].instrument_id == INSTRUMENT_AAPL);
    assert(orders[0].price_cents == 1000);
    assert(orders[0].quantity == 5);
    assert(trade_count == 0);
    assert(next_trade_id == 1);
}

static void test_submission_trade_capacity_stop(void) {
    for (int type = ORDER_LIMIT; type <= ORDER_MARKET; type++) {
        // Check zero available trade slots, then one available slot.
        for (int available = 0; available <= 1; available++) {
            Order orders[3] = {
                {.id = 1, .side = SELL, .order_type = ORDER_LIMIT,
                 .instrument_id = INSTRUMENT_AAPL,
                 .price_cents = 1000, .quantity = 2},

                {.id = 2, .side = SELL, .order_type = ORDER_LIMIT,
                 .instrument_id = INSTRUMENT_AAPL,
                 .price_cents = 1000, .quantity = 3}
            };

            int order_count = 2;
            int next_order_id = 3;

            Trade trades[1] = {0};
            int trade_count = 0;
            int next_trade_id = 1;

            int price = type == ORDER_LIMIT ? 1000 : 0;

            SubmitResult result = submit_order(
                BUY, (OrderType)type, INSTRUMENT_AAPL, price, 5,
                orders, 3, &order_count, &next_order_id,
                trades, available, &trade_count, &next_trade_id
            );

            int expected_fill = available == 1 ? 2 : 0;
            int expected_remaining = 5 - expected_fill;

            // A recording stop does not reject an otherwise accepted order.
            assert(result.status == SUBMIT_ACCEPTED);
            assert(result.order_id == 3);
            assert(result.requested_quantity == 5);
            assert(result.filled_quantity == expected_fill);
            assert(result.trade_capacity_stop == 1);
            assert(next_order_id == 4);

            if (type == ORDER_LIMIT) {
                // Limit remainders stay available in order storage.
                assert(result.resting_quantity == expected_remaining);
                assert(result.cancelled_quantity == 0);
                assert(order_count == 3);
                assert(orders[2].id == 3);
                assert(orders[2].quantity == expected_remaining);
            } else {
                // Market remainders are cancelled instead of stored.
                assert(result.resting_quantity == 0);
                assert(result.cancelled_quantity == expected_remaining);
                assert(order_count == 2);
            }

            assert(result.requested_quantity ==
                   result.filled_quantity +
                   result.resting_quantity +
                   result.cancelled_quantity);

            // Only successfully recorded executions change resting quantities.
            assert(orders[0].quantity == 2 - expected_fill);
            assert(orders[1].quantity == 3);
            assert(trade_count == available);
            assert(next_trade_id == available + 1);

            if (available == 1) {
                assert(trades[0].id == 1);
                assert(trades[0].buy_order_id == 3);
                assert(trades[0].sell_order_id == 1);
                assert(trades[0].instrument_id == INSTRUMENT_AAPL);
                assert(trades[0].price_cents == 1000);
                assert(trades[0].quantity == 2);
            } else {
                assert(trades[0].id == 0);
            }
        }
    }
}

int main(void) {

    test_limit_order_without_match();
    test_limit_order_partial_fill();
    test_market_order_partial_fill();
    test_invalid_submission_preserves_state();
    test_limit_capacity_and_reclaim();
    test_submission_trade_capacity_stop();

    printf("Order submission tests passed.\n");
    return 0;
}