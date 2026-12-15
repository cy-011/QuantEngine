#include <assert.h>
#include <stdio.h>

#include "order.h"

static void test_market_entry_with_full_storage() {
    // Both order slots are occupied by active limit orders.
    Order orders[2] = {
        {.id = 1, .side = SELL, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 2},

        {.id = 2, .side = BUY, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 900, .quantity = 4}
    };

    int order_count = 2;
    int next_order_id = 3;

    Trade trades[2] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    // Scripted input requests 5 units; only 2 can execute.
    InputResult result = add_market_order(
        BUY, INSTRUMENT_AAPL, orders, order_count, &next_order_id,
        trades, 2, &trade_count, &next_trade_id
    );

    assert(result == INPUT_OK);
    assert(next_order_id == 4);

    // No market order or remainder is appended to storage.
    assert(order_count == 2);
    assert(orders[0].id == 1);
    assert(orders[0].side == SELL);
    assert(orders[0].order_type == ORDER_LIMIT);
    assert(orders[0].instrument_id == INSTRUMENT_AAPL);
    assert(orders[0].price_cents == 1000);
    assert(orders[0].quantity == 0);

    // The unrelated same-side order stays unchanged.
    assert(orders[1].id == 2);
    assert(orders[1].side == BUY);
    assert(orders[1].order_type == ORDER_LIMIT);
    assert(orders[1].instrument_id == INSTRUMENT_AAPL);
    assert(orders[1].price_cents == 900);
    assert(orders[1].quantity == 4);

    // Only the completed execution enters trade history.
    assert(trade_count == 1);
    assert(next_trade_id == 2);
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 3);
    assert(trades[0].sell_order_id == 1);
    assert(trades[0].instrument_id == INSTRUMENT_AAPL);
    assert(trades[0].price_cents == 1000);
    assert(trades[0].quantity == 2);
}

static void test_market_entry_rejected_input() {
    Order orders[1] = {
        {.id = 1, .side = SELL, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 2}
    };

    int next_order_id = 2;
    Trade trades[1] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    // Scripted input supplies zero, then a negative quantity.
    for (int i = 0; i < 2; i++) {
        InputResult result = add_market_order(
            BUY, INSTRUMENT_AAPL, orders, 1, &next_order_id,
            trades, 1, &trade_count, &next_trade_id
        );

        assert(result == INPUT_INVALID);
        assert(next_order_id == 2);
        assert(orders[0].quantity == 2);
        assert(trade_count == 0);
        assert(next_trade_id == 1);
        assert(trades[0].id == 0);
    }

    // The input file ends here, before a quantity is supplied.
    InputResult result = add_market_order(
        BUY, INSTRUMENT_AAPL, orders, 1, &next_order_id,
        trades, 1, &trade_count, &next_trade_id
    );

    assert(result == INPUT_END);
    assert(next_order_id == 2);
    assert(orders[0].quantity == 2);
    assert(trade_count == 0);
    assert(next_trade_id == 1);
    assert(trades[0].id == 0);
}

static void test_market_entry_capacity_stop() {
    Order orders[2] = {
        {.id = 1, .side = SELL, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1000, .quantity = 2},

        {.id = 2, .side = SELL, .order_type = ORDER_LIMIT,
         .instrument_id = INSTRUMENT_AAPL,
         .price_cents = 1100, .quantity = 3}
    };

    int next_order_id = 3;

    // Only one execution can be recorded.
    Trade trades[1] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    // Scripted input requests 5 units.
    InputResult result = add_market_order(
        BUY, INSTRUMENT_AAPL, orders, 2, &next_order_id,
        trades, 1, &trade_count, &next_trade_id
    );

    // The order is accepted even though capacity stops matching.
    assert(result == INPUT_OK);
    assert(next_order_id == 4);

    // The first sell fills; the blocked second sell stays unchanged.
    assert(orders[0].id == 1);
    assert(orders[0].quantity == 0);
    assert(orders[1].id == 2);
    assert(orders[1].quantity == 3);
    assert(orders[1].order_type == ORDER_LIMIT);

    // Preserve the completed execution.
    assert(trade_count == 1);
    assert(next_trade_id == 2);
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 3);
    assert(trades[0].sell_order_id == 1);
    assert(trades[0].instrument_id == INSTRUMENT_AAPL);
    assert(trades[0].price_cents == 1000);
    assert(trades[0].quantity == 2);
}

int main() {

    test_market_entry_with_full_storage();
    test_market_entry_capacity_stop();
    test_market_entry_rejected_input();

    printf("Market-order entry tests passed.\n");
    return 0;
}