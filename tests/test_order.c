#include <assert.h>
#include <stdio.h>

#include "order.h"
#include "matching_engine.h"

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

static void test_compact_mixed_orders() {

    // Include inactive orders before, between and after active orders.
    Order orders[] = {
        {.id = 1, .side = BUY, .instrument_id = 1,
         . price_cents = 900, .quantity = 0},

         {.id = 2, .side = BUY, .instrument_id = 1,
         . price_cents = 1000, .quantity = 5},

         {.id = 3, .side = SELL, .instrument_id = 1,
         . price_cents = 1200, .quantity = 0},

         {.id = 4, .side = SELL, .instrument_id = 2,
         . price_cents = 1300, .quantity = 3},

         {.id = 5, .side = BUY, .instrument_id = 1,
         . price_cents = 800, .quantity = 0},
    };

    int order_count = compact_orders(orders, 5);

    // Only the two active orders remain in logical storage.
    assert(order_count == 2);

    // The first active order keeps all its fields.
    assert(orders[0].id == 2);
    assert(orders[0].side == BUY);
    assert(orders[0].instrument_id == 1);
    assert(orders[0].price_cents == 1000);
    assert(orders[0].quantity == 5);

    // The second active order keep its fields and arrival position.
    assert(orders[1].id == 4);
    assert(orders[1].side == SELL);
    assert(orders[1].instrument_id == 2);
    assert(orders[1].price_cents == 1300);
    assert(orders[1].quantity == 3);

    // Repeating compaction with the updated count changes nothing.
    assert(compact_orders(orders, order_count) == 2);
    assert(orders[0].id == 2);
    assert(orders[1].id == 4);
}

static void test_compact_empty_and_inactive() {
    Order orders[] = {
        {.id = 1, .side = BUY, .instrument_id = 1,
         . price_cents = 1000, .quantity = 0},

         {.id = 2, .side = SELL, .instrument_id = 1,
         . price_cents = 1200, .quantity = 0},
    };

    // Logical count of zero means no entries should be processed.
    assert(compact_orders(orders, 0) == 0);
    assert(orders[0].id == 1);
    assert(orders[1].id == 2);

    // No active orders remain when every quantity is zero.
    assert(compact_orders(orders, 2) == 0);
}

static void test_compact_all_active() {

    // Equal-price orders must keep their original arrival order.
    Order orders[] = {
        {.id = 8, .side = BUY, .instrument_id = 1,
         .price_cents = 1000, .quantity = 5},

         {.id = 3, .side = BUY, .instrument_id = 1,
         .price_cents = 1000, .quantity = 2},
    };

    Order original[] = {orders[0], orders[1]};

    assert(compact_orders(orders, 2) == 2);

    // Every field and the original array order must be preserved.
    for (int i = 0; i < 2; i++) {
        assert(orders[i].id == original[i].id);
        assert(orders[i].side == original[i].side);
        assert(orders[i].instrument_id == original[i].instrument_id);
        assert(orders[i].price_cents == original[i].price_cents);
        assert(orders[i].quantity == original[i].quantity);
    }
}

static void test_matching_priority_after_compaction(void) {
    // Check both incoming buys and incoming sells.
    for (int side = BUY; side <= SELL; side++) {
        OrderSide opposite = side == BUY ? SELL : BUY;

        Order orders[] = {
            {.id = 1, .side = opposite,
             .instrument_id = DEFAULT_INSTRUMENT_ID,
             .price_cents = 1000, .quantity = 0},

            {.id = 8, .side = opposite,
             .instrument_id = DEFAULT_INSTRUMENT_ID,
             .price_cents = 1000, .quantity = 2},

            {.id = 4, .side = opposite,
             .instrument_id = DEFAULT_INSTRUMENT_ID,
             .price_cents = 1000, .quantity = 0},

            {.id = 3, .side = opposite,
             .instrument_id = DEFAULT_INSTRUMENT_ID,
             .price_cents = 1000, .quantity = 3}
        };

        // ID 8 arrived before ID 3, regardless of their numeric IDs.
        int order_count = compact_orders(orders, 4);
        assert(order_count == 2);
        assert(orders[0].id == 8);
        assert(orders[1].id == 3);

        Order incoming = {
            .id = 9,
            .side = (OrderSide)side,
            .instrument_id = DEFAULT_INSTRUMENT_ID,
            .price_cents = 1000,
            .quantity = 3
        };

        Trade trades[2] = {0};
        int trade_count = 0;
        int next_trade_id = 1;

        MatchResult result = match_order(
            &incoming, orders, order_count,
            trades, 2, &trade_count, &next_trade_id
        );

        // Fill ID 8 first, then take one unit from ID 3.
        assert(result == MATCH_COMPLETE);
        assert(incoming.quantity == 0);
        assert(orders[0].quantity == 0);
        assert(orders[1].quantity == 2);
        assert(trade_count == 2);
        assert(next_trade_id == 3);
        assert(trades[0].quantity == 2);
        assert(trades[1].quantity == 1);

        // Trade records must reference the original order IDs.
        if (side == BUY) {
            assert(trades[0].buy_order_id == 9);
            assert(trades[0].sell_order_id == 8);
            assert(trades[1].buy_order_id == 9);
            assert(trades[1].sell_order_id == 3);
        } else {
            assert(trades[0].sell_order_id == 9);
            assert(trades[0].buy_order_id == 8);
            assert(trades[1].sell_order_id == 9);
            assert(trades[1].buy_order_id == 3);
        }
    }
}

int main() {
    test_cancel_active_inactive_and_missing();
    test_cancel_remaining_quantity();
    test_compact_mixed_orders();
    test_compact_empty_and_inactive();
    test_compact_all_active();
    test_matching_priority_after_compaction();

    printf("All cancellation and compaction tests passed.\n");
    return 0;
}