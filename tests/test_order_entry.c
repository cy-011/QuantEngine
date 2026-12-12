#include <assert.h>
#include <stdio.h>
#include <limits.h>

#include "order.h"
#include "trade.h"

static void test_full_storage() {

    // Use a separate array with one slot, already occupied.
    Order full_orders[1] = {
        { .id = 1, .side = BUY, .instrument_id = DEFAULT_INSTRUMENT_ID, .price_cents = 1000, .quantity = 5 }
    };
    int full_count = 1;
    int full_next_id = 2;

    // Provide execution storage for the updated entry interface.
    Trade trades[10] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    // Adding another order must fail before requesting input.
    InputResult result = add_order(
    SELL, full_orders, 1, &full_count, &full_next_id,
    trades, 10, &trade_count, &next_trade_id
    );

    assert(result == INPUT_INVALID);
    assert(full_count == 1);
    assert(full_next_id == 2);

    // Rejected order entry must not record any trades.
    assert(trade_count == 0);
    assert(next_trade_id == 1);

    // The existing order must remain unchanged.
    assert(full_orders[0].id == 1);
    assert(full_orders[0].side == BUY);
    assert(full_orders[0].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(full_orders[0].price_cents == 1000);
    assert(full_orders[0].quantity == 5);
}

static void test_entry_preserves_capacity_stop_remainder(void) {
    Order orders[3] = {
        { .id = 1, .side = SELL,
          .instrument_id = DEFAULT_INSTRUMENT_ID,
          .price_cents = 1000, .quantity = 2 },

        { .id = 2, .side = SELL,
          .instrument_id = DEFAULT_INSTRUMENT_ID,
          .price_cents = 1000, .quantity = 3 }
    };

    int order_count = 2;
    int next_order_id = 3;

    // Only the first execution can be recorded.
    Trade trades[1] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    // Scripted input supplies price 1000 and quantity 4.
    InputResult result = add_order(
        BUY, orders, 3, &order_count, &next_order_id,
        trades, 1, &trade_count, &next_trade_id
    );

    assert(result == INPUT_OK);
    assert(order_count == 3);
    assert(next_order_id == 4);

    // The first sell fills; the second execution is blocked.
    assert(orders[0].quantity == 0);
    assert(orders[1].quantity == 3);

    // The accepted buy's unfilled remainder must be stored.
    assert(orders[2].id == 3);
    assert(orders[2].side == BUY);
    assert(orders[2].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(orders[2].price_cents == 1000);
    assert(orders[2].quantity == 2);

    assert(trade_count == 1);
    assert(next_trade_id == 2);
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 3);
    assert(trades[0].sell_order_id == 1);
    assert(trades[0].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(trades[0].price_cents == 1000);
    assert(trades[0].quantity == 2);
}

static void test_order_entry_scenario() {

    // Begin with empty sotrage and the first available ID.
    Order orders[100] = {0};
    int order_count = 0;
    int next_order_id = 1;

    // Share one execution history across this entry scenario.
    Trade trades[10] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    // Read price and quantity from standard input.
    // The terminal command will supply these from out text file
    InputResult result = add_order(
        BUY, orders, 100, &order_count, &next_order_id,
        trades, 10, &trade_count, &next_trade_id
    );  

    // Check every field of the sotred buy order.
    assert(result == INPUT_OK);
    assert(order_count == 1);
    assert(next_order_id == 2);

    // Check every field of the stored buy order.
    assert(orders[0].id == 1);
    assert(orders[0].side == BUY);
    assert(orders[0].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(orders[0].price_cents == 1000);
    assert(orders[0].quantity == 5);

    // Add another buy so no matching occuers between the orders.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id,
        trades, 10, &trade_count, &next_trade_id
    );

    // Each accepted order advances the count and next ID once.
    assert(result == INPUT_OK);
    assert(order_count == 2);
    assert(next_order_id == 3);

    // Check the second order's stored values.
    assert(orders[1].id == 2);
    assert(orders[1].side == BUY);
    assert(orders[1].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(orders[1].price_cents == 900);
    assert(orders[1].quantity == 3);

    // Adding the second order must preserve the first.
    assert(orders[0].id == 1);
    assert(orders[0].side == BUY);
    assert(orders[0].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(orders[0].price_cents == 1000);
    assert(orders[0].quantity == 5);

    // The sell price exceeds both buy prices, so no trade should occur.
    result = add_order(
        SELL, orders, 100, &order_count, &next_order_id,
        trades, 10, &trade_count, &next_trade_id
    );

    assert(result == INPUT_OK);
    assert(order_count == 3);
    assert(next_order_id == 4);

    // Check the stored sell order.
    assert(orders[2].id == 3);
    assert(orders[2].side == SELL);
    assert(orders[2].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(orders[2].price_cents == 1200);
    assert(orders[2].quantity == 4);

    // Neither existing buy should have traded.
    assert(orders[0].quantity == 5);
    assert(orders[1].quantity == 3);

    // Reject a zero price without changing storage or the next ID.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id,
        trades, 10, &trade_count, &next_trade_id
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
        BUY, orders, 100, &order_count, &next_order_id,
        trades, 10, &trade_count, &next_trade_id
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

    test_full_storage();

    // Reject a negative price without consuming an ID or storage.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id,
        trades, 10, &trade_count, &next_trade_id
    );

    assert(result == INPUT_INVALID);
    assert(order_count == 3);
    assert(next_order_id == 4);
    assert(orders[0].quantity == 5);
    assert(orders[1].quantity == 3);
    assert(orders[2].quantity == 4);
    assert(orders[3].id == 0);
    assert(orders[3].quantity == 0);

    // Reject a negative quantity after reading a valid price.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id,
        trades, 10, &trade_count, &next_trade_id
    );

    // Rejection must not consume storage or an ID.
    assert(result == INPUT_INVALID);
    assert(order_count == 3);
    assert(next_order_id == 4);

    // Existing quantities and the unused slot remain unchanged.
    assert(orders[0].quantity == 5);
    assert(orders[1].quantity == 3);
    assert(orders[2].quantity == 4);
    assert(orders[3].id == 0);
    assert(orders[3].quantity == 0);

    // Reject alphabetic, mixed, decimal and out-of-range prices.
    // Each call consumes one invalid line from the input file.
    for (int i = 0; i < 4; i++) {
        result = add_order(
            BUY, orders, 100, &order_count, &next_order_id,
            trades, 10, &trade_count, &next_trade_id
        );

        assert(result == INPUT_INVALID);
        assert(order_count == 3);
        assert(next_order_id == 4);

        // Rejected input must preserve existing orders.
        assert(orders[0].quantity == 5);
        assert(orders[1].quantity == 3);
        assert(orders[2].quantity == 4);

        // No rejected order should be stored.
        assert(orders[3].id == 0);
        assert(orders[3].quantity == 0);
    }

    // A valid order after rejected input must receive the next unused ID.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id,
        trades, 10, &trade_count, &next_trade_id
    );

    assert(result == INPUT_OK);
    assert(order_count == 4);
    assert(next_order_id == 5);

    // The price is below the existing sell, so no matching occurs.
    assert(orders[3].id == 4);
    assert(orders[3].side == BUY);
    assert(orders[3].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(orders[3].price_cents == 800);
    assert(orders[3].quantity == 2);

    assert(orders[0].quantity == 5);
    assert(orders[1].quantity == 3);
    assert(orders[2].quantity == 4);

    // Test valid boundaries separately from the existing order book.
    Order boundary_orders[2] = {0};
    int boundary_count = 0;
    int boundary_next_id = 1;

    // The smallest valid price and quantity are both 1.
    result = add_order(
        BUY, boundary_orders, 2, &boundary_count, &boundary_next_id,
        trades, 10, &trade_count, &next_trade_id
    );

    assert(result == INPUT_OK);
    assert(boundary_count == 1);
    assert(boundary_next_id == 2);
    assert(boundary_orders[0].id == 1);
    assert(boundary_orders[0].side == BUY);
    assert(boundary_orders[0].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(boundary_orders[0].price_cents == 1);
    assert(boundary_orders[0].quantity == 1);

    // The largest valid price and quantity are both INT_MAX.
    // Another buy avoids matching with the first order.
    result = add_order(
        BUY, boundary_orders, 2, &boundary_count, &boundary_next_id,
        trades, 10, &trade_count, &next_trade_id
    );

    assert(result == INPUT_OK);
    assert(boundary_count == 2);
    assert(boundary_next_id == 3);
    assert(boundary_orders[1].id == 2);
    assert(boundary_orders[1].side == BUY);
    assert(boundary_orders[1].instrument_id == DEFAULT_INSTRUMENT_ID);
    assert(boundary_orders[1].price_cents == INT_MAX);
    assert(boundary_orders[1].quantity == INT_MAX);

    // Adding the maximum-value order must preserve the first order.
    assert(boundary_orders[0].price_cents == 1);
    assert(boundary_orders[0].quantity == 1);

    test_entry_preserves_capacity_stop_remainder();

    // A valid price remains, but input ends before quantity is read.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id,
        trades, 10, &trade_count, &next_trade_id
    );

    // End of input must not add an order or consume an ID.
    assert(result == INPUT_END);
    assert(order_count == 4);
    assert(next_order_id == 5);

    // Existing quantities and the unused slot remain unchanged.
    assert(orders[0].quantity == 5);
    assert(orders[1].quantity == 3);
    assert(orders[2].quantity == 4);
    
    // EOF must preserve the newly accepted order.
    assert(orders[3].id == 4);
    assert(orders[3].quantity == 2);

    // The next unused slot must remain unchanged.
    assert(orders[4].id == 0);
    assert(orders[4].quantity == 0);

    // Input is now exhausted, so this call ends at the price prompt.
    result = add_order(
        BUY, orders, 100, &order_count, &next_order_id,
        trades, 10, &trade_count, &next_trade_id
    );

    assert(result == INPUT_END);
    assert(order_count == 4);
    assert(next_order_id == 5);

    assert(orders[3].id == 4);
    assert(orders[3].quantity == 2);
    assert(orders[4].id == 0);
    assert(orders[4].quantity == 0);

    // These fixtures never cross, so no executions should be recorded.
    assert(trade_count == 0);
    assert(next_trade_id == 1);
}

int main() {
    // Preserve the scripted input sequence across the scenario.
    test_order_entry_scenario();

    printf("Order-entry tests passed.\n");
    return 0;
}