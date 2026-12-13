#include <assert.h>
#include <stdio.h>

#include "trade.h"

static void test_record_sequential_trades() {
    Trade trades[2] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    // Record the first execution: buy 7 matches sell 5.
    int result = record_trade(
        trades, 2, &trade_count, &next_trade_id,
        7, 5, 1, 1300, 6
    );

    assert(result == 1);
    assert(trade_count == 1);
    assert(next_trade_id == 2);

    // Verify every field of the stored execution.
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 7);
    assert(trades[0].sell_order_id == 5);
    assert(trades[0].instrument_id == 1);
    assert(trades[0].price_cents == 1300);
    assert(trades[0].quantity == 6);

    // The second execution fills the final available slot.
    result = record_trade(
        trades, 2, &trade_count, &next_trade_id,
        7, 6, 1, 1400, 1
    );

    assert(result == 1);
    assert(trade_count == 2);
    assert(next_trade_id == 3);

    assert(trades[1].id == 2);
    assert(trades[1].buy_order_id == 7);
    assert(trades[1].sell_order_id == 6);
    assert(trades[1].instrument_id == 1);
    assert(trades[1].price_cents == 1400);
    assert(trades[1].quantity == 1);

    // Appending another trade must preserve the first record.
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 7);
    assert(trades[0].sell_order_id == 5);
    assert(trades[0].instrument_id == 1);
    assert(trades[0].price_cents == 1300);
    assert(trades[0].quantity == 6);
}

static void test_full_and_zero_capacity() {
    // Start with a full array containing one existing trade.
    Trade trades[1] = {
        {
            .id = 1,
            .buy_order_id = 7,
            .sell_order_id = 5,
            .instrument_id = 1,
            .price_cents = 1300,
            .quantity = 6
        }
    };

    int trade_count = 1;
    int next_trade_id = 2;

    int result = record_trade(
        trades, 1, &trade_count, &next_trade_id,
        8, 9, 1, 1400, 2
    );

    // Full storage must reject the new record.
    assert(result == 0);
    assert(trade_count == 1);
    assert(next_trade_id == 2);

    // Every field of the existing trade must remain unchanged.
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 7);
    assert(trades[0].sell_order_id == 5);
    assert(trades[0].instrument_id == 1);
    assert(trades[0].price_cents == 1300);
    assert(trades[0].quantity == 6);

    // Valid backing storage is provided, but no slots are available.
    Trade zero_capacity[1] = {0};
    int zero_count = 0;
    int zero_next_id = 1;

    result = record_trade(
        zero_capacity, 0, &zero_count, &zero_next_id,
        8, 9, 1, 1400, 2
    );

    assert(result == 0);
    assert(zero_count == 0);
    assert(zero_next_id == 1);

    // A zero-capacity call must not write to backing storage.
    assert(zero_capacity[0].id == 0);
    assert(zero_capacity[0].buy_order_id == 0);
    assert(zero_capacity[0].sell_order_id == 0);
    assert(zero_capacity[0].instrument_id == 0);
    assert(zero_capacity[0].price_cents == 0);
    assert(zero_capacity[0].quantity == 0);
}

static void test_display_preserves_history() {

    Trade trades[] = {
        { .id = 1, .buy_order_id = 3, .sell_order_id = 1,
          .instrument_id = 1, .price_cents = 1005, .quantity = 2 },

        { .id = 2, .buy_order_id = 3, .sell_order_id = 2,
          .instrument_id = 1, .price_cents = 1010, .quantity = 2 }  
    };

    Trade before[2];

    // Keep copies to verify that viewing changes no records.
    for (int i = 0; i < 2; i++) {
        before[i] = trades[i];
    }

    printf("\n=== Trade history check: empty ---\n");
    display_trade_history(trades, 0);

    printf("\n=== Trade history check: two records ---\n");
    display_trade_history(trades, 2);

    printf("\n=== Trade history check: repeated viewing ---\n");
    display_trade_history(trades, 2);

    // Every recorded field must remain unchanged.
    for (int i = 0; i < 2; i++) {
        assert(trades[i].id == before[i].id);
        assert(trades[i].buy_order_id == before[i].buy_order_id);
        assert(trades[i].sell_order_id == before[i].sell_order_id);
        assert(trades[i].instrument_id == before[i].instrument_id);
        assert(trades[i].price_cents == before[i].price_cents);
        assert(trades[i].quantity == before[i].quantity);
    }
}

int main() {
    
    test_record_sequential_trades();
    test_full_and_zero_capacity();
    test_display_preserves_history();

    printf("Trade recording tests passed.\n");
    return 0;
}