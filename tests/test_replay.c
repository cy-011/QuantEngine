#define _POSIX_C_SOURCE 200809L

#include <assert.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <stdlib.h>

#include "replay.h"

static void test_parse_limit_event(void) {
    ReplayEvent event = {0};
    char error[128] = {0};

    int result = parse_replay_event(
        "1,1,SELL,LIMIT,1000,2",
        1,
        &event,
        error,
        sizeof(error)
    );

    assert(result == 1);
    assert(error[0] == '\0');
    assert(event.event_id == 1);
    assert(event.instrument_id == INSTRUMENT_AAPL);
    assert(event.side == SELL);
    assert(event.order_type == ORDER_LIMIT);
    assert(event.price_cents == 1000);
    assert(event.quantity == 2);
}

static void test_parse_market_event(void) {
    ReplayEvent event = {0};
    char error[128] = {0};

    int result = parse_replay_event(
        "2,2,BUY,MARKET,0,5",
        2,
        &event,
        error,
        sizeof(error)
    );

    assert(result == 1);
    assert(error[0] == '\0');
    assert(event.event_id == 2);
    assert(event.instrument_id == INSTRUMENT_MSFT);
    assert(event.side == BUY);
    assert(event.order_type == ORDER_MARKET);
    assert(event.price_cents == 0);
    assert(event.quantity == 5);
}

static void test_invalid_rows_preserve_output(void) {
    const char *invalid_rows[] = {
        "",                              // Empty row.
        "1,1,BUY,LIMIT,1000",             // Missing field.
        "1,1,BUY,LIMIT,1000,2,extra",     // Extra field.
        "1,1,,LIMIT,1000,2",              // Empty side.
        "2,1,BUY,LIMIT,1000,2",           // Expected event ID is 1.
        "1,99,BUY,LIMIT,1000,2",          // Unsupported instrument.
        "1,1,buy,LIMIT,1000,2",           // Wrong case.
        "1,1,BUY,UNKNOWN,1000,2",         // Unsupported order type.
        "1,1,BUY,LIMIT,0,2",              // Limit price must be positive.
        "1,1,BUY,MARKET,1000,2",          // Market price must be zero.
        "1,1,BUY,LIMIT,1000,0",           // Quantity must be positive.
        "1,1,BUY,LIMIT,1000,-2",          // Negative quantity.
        "1,1,BUY,LIMIT,10.5,2",           // Decimal price.
        "1,1,BUY,LIMIT,1000,2147483648",  // Integer overflow.
        "1,1,BUY,LIMIT, 1000,2",          // Whitespace.
        "1,1,\"BUY\",LIMIT,1000,2",       // Quoted field.
        "1,1,BUY,LIMIT,1000,2\n"          // Line ending not removed.
    };

    size_t count = sizeof(invalid_rows) / sizeof(invalid_rows[0]);

    for (size_t i = 0; i < count; i++) {
        // Distinct values make accidental partial updates visible.
        ReplayEvent event = {
            .event_id = 77,
            .instrument_id = INSTRUMENT_GOOGL,
            .side = SELL,
            .order_type = ORDER_MARKET,
            .price_cents = 0,
            .quantity = 9
        };

        char error[128] = {0};

        int result = parse_replay_event(
            invalid_rows[i], 1, &event, error, sizeof(error)
        );

        assert(result == 0);
        assert(error[0] != '\0');

        // Every output field must retain its original value.
        assert(event.event_id == 77);
        assert(event.instrument_id == INSTRUMENT_GOOGL);
        assert(event.side == SELL);
        assert(event.order_type == ORDER_MARKET);
        assert(event.price_cents == 0);
        assert(event.quantity == 9);
    }
}

static void test_parse_numeric_boundaries(void) {
    ReplayEvent event = {0};
    char error[128] = {0};

    int result = parse_replay_event(
        "1,3,BUY,LIMIT,2147483647,2147483647",
        1, &event, error, sizeof(error)
    );

    assert(result == 1);
    assert(event.instrument_id == INSTRUMENT_GOOGL);
    assert(event.price_cents == INT_MAX);
    assert(event.quantity == INT_MAX);

    result = parse_replay_event(
        "2,1,SELL,LIMIT,1,1",
        2, &event, error, sizeof(error)
    );

    assert(result == 1);
    assert(event.price_cents == 1);
    assert(event.quantity == 1);
}

static void test_parse_row_length_boundary(void) {
    const char *suffix = "1,1,BUY,LIMIT,1000,2";
    char line[REPLAY_MAX_LINE_LENGTH + 2];

    // Leading zeros are valid decimal digits.
    // Pad the event ID so the complete row is exactly 255 characters.
    size_t padding = REPLAY_MAX_LINE_LENGTH - strlen(suffix);
    memset(line, '0', padding);
    strcpy(line + padding, suffix);

    assert(strlen(line) == REPLAY_MAX_LINE_LENGTH);

    ReplayEvent event = {0};
    char error[128] = {0};

    int result = parse_replay_event(
        line, 1, &event, error, sizeof(error)
    );

    assert(result == 1);
    assert(event.event_id == 1);
    assert(event.quantity == 2);

    // Add one more leading zero: the otherwise valid row is now too long.
    // memmove supports overlapping source and destination regions.
    memmove(line + 1, line, strlen(line) + 1);
    line[0] = '0';

    assert(strlen(line) == REPLAY_MAX_LINE_LENGTH + 1);

    result = parse_replay_event(
        line, 1, &event, error, sizeof(error)
    );

    assert(result == 0);
    assert(error[0] != '\0');

    // The failed parse must preserve the previous successful event.
    assert(event.event_id == 1);
    assert(event.instrument_id == INSTRUMENT_AAPL);
    assert(event.side == BUY);
    assert(event.order_type == ORDER_LIMIT);
    assert(event.price_cents == 1000);
    assert(event.quantity == 2);
}

static void test_load_valid_file(void) {
    ReplayEventList list = {0};
    char error[128] = {0};

    int result = load_replay_file(
        "tests/input/replay_valid.csv",
        &list,
        error,
        sizeof(error)
    );

    assert(result == 1);
    assert(error[0] == '\0');
    assert(list.events != NULL);
    assert(list.count == 2);

    // Check the first loaded event.
    assert(list.events[0].event_id == 1);
    assert(list.events[0].instrument_id == INSTRUMENT_AAPL);
    assert(list.events[0].side == SELL);
    assert(list.events[0].order_type == ORDER_LIMIT);
    assert(list.events[0].price_cents == 1000);
    assert(list.events[0].quantity == 2);

    // Check the second event and preserve file order.
    assert(list.events[1].event_id == 2);
    assert(list.events[1].instrument_id == INSTRUMENT_AAPL);
    assert(list.events[1].side == BUY);
    assert(list.events[1].order_type == ORDER_MARKET);
    assert(list.events[1].price_cents == 0);
    assert(list.events[1].quantity == 5);

    // Release ownership and reset the list.
    free_replay_events(&list);
    assert(list.events == NULL);
    assert(list.count == 0);

    // Cleaning up an already-empty list must also be safe.
    free_replay_events(&list);
    assert(list.events == NULL);
    assert(list.count == 0);
}

static void test_invalid_later_row_rejects_file(void) {
    ReplayEventList list = {0};
    char error[128] = {0};

    int result = load_replay_file(
        "tests/input/replay_invalid_later.csv",
        &list,
        error,
        sizeof(error)
    );

    assert(result == 0);

    // Do not publish even the valid first event.
    assert(list.events == NULL);
    assert(list.count == 0);

    // Report the physical file line and the invalid field.
    assert(strstr(error, "Line 3:") != NULL);
    assert(strstr(error, "Quantity") != NULL);

    // Failed loading leaves a safely empty list.
    free_replay_events(&list);
    assert(list.events == NULL);
    assert(list.count == 0);
}

static void test_load_line_endings(void) {
    const char *paths[] = {
        "tests/input/replay_crlf.csv",
        "tests/input/replay_no_final_newline.csv"
    };

    for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
        ReplayEventList list = {0};
        char error[128] = {0};

        int result = load_replay_file(
            paths[i], &list, error, sizeof(error)
        );

        assert(result == 1);
        assert(error[0] == '\0');
        assert(list.count == 2);

        // Both files must produce the same events in the same order.
        assert(list.events[0].event_id == 1);
        assert(list.events[0].side == SELL);
        assert(list.events[0].order_type == ORDER_LIMIT);
        assert(list.events[0].price_cents == 1000);
        assert(list.events[0].quantity == 2);

        assert(list.events[1].event_id == 2);
        assert(list.events[1].side == BUY);
        assert(list.events[1].order_type == ORDER_MARKET);
        assert(list.events[1].price_cents == 0);
        assert(list.events[1].quantity == 5);

        free_replay_events(&list);
        assert(list.events == NULL);
        assert(list.count == 0);
    }
}

static void test_invalid_file_structure(void) {
    const char *paths[] = {
        "tests/input/replay_empty.csv",
        "tests/input/replay_bad_header.csv",
        "tests/input/replay_header_only.csv",
        "tests/input/replay_blank_row.csv",
        "tests/input/replay_standalone_cr.csv",
        "tests/input/replay_null_byte.csv",
        "tests/input/replay_oversized_row.csv"
    };

    for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
        ReplayEventList list = {0};
        char error[128] = {0};

        int result = load_replay_file(
            paths[i], &list, error, sizeof(error)
        );

        // Every malformed file must fail without publishing events.
        assert(result == 0);
        assert(error[0] != '\0');
        assert(list.events == NULL);
        assert(list.count == 0);
    }
}

static void test_file_event_limit(void) {
    // mkstemp replaces XXXXXX with a unique name and creates the file.
    char path[] = "/tmp/quantengine_replay_XXXXXX";
    int descriptor = mkstemp(path);
    assert(descriptor != -1);

    // fdopen lets us write through a FILE pointer.
    FILE *file = fdopen(descriptor, "wb");
    assert(file != NULL);

    assert(fprintf(
        file,
        "event_id,instrument_id,side,order_type,price_cents,quantity\n"
    ) > 0);

    for (int id = 1; id <= REPLAY_MAX_EVENTS; id++) {
        assert(fprintf(file, "%d,1,BUY,LIMIT,1000,1\n", id) > 0);
    }

    assert(fclose(file) == 0);

    ReplayEventList list = {0};
    char error[128] = {0};

    // Exactly 10000 events must be accepted.
    int result = load_replay_file(
        path, &list, error, sizeof(error)
    );

    assert(result == 1);
    assert(list.count == REPLAY_MAX_EVENTS);
    assert(list.events[0].event_id == 1);
    assert(list.events[REPLAY_MAX_EVENTS - 1].event_id ==
           REPLAY_MAX_EVENTS);

    free_replay_events(&list);

    // Add one valid event beyond the allowed count.
    file = fopen(path, "ab");
    assert(file != NULL);
    assert(fprintf(
        file, "%d,1,BUY,LIMIT,1000,1\n", REPLAY_MAX_EVENTS + 1
    ) > 0);
    assert(fclose(file) == 0);

    result = load_replay_file(
        path, &list, error, sizeof(error)
    );

    // Reject the whole file without publishing the first 10000 events.
    assert(result == 0);
    assert(strstr(error, "Line 10002:") != NULL);
    assert(strstr(error, "10000") != NULL);
    assert(list.events == NULL);
    assert(list.count == 0);

    assert(remove(path) == 0);
}

static void test_load_preserves_existing_list(void) {
    ReplayEventList list = {0};
    char error[128] = {0};

    int result = load_replay_file(
        "tests/input/replay_valid.csv",
        &list, error, sizeof(error)
    );

    assert(result == 1);
    assert(list.count == 2);

    // Remember the allocation and event values before trying another load.
    ReplayEvent *original_events = list.events;
    ReplayEvent first = list.events[0];
    ReplayEvent second = list.events[1];

    result = load_replay_file(
        "tests/input/replay_valid.csv",
        &list, error, sizeof(error)
    );

    // Reject replacement without losing or modifying the existing allocation.
    assert(result == 0);
    assert(strstr(error, "must be empty") != NULL);
    assert(list.events == original_events);
    assert(list.count == 2);

    assert(list.events[0].event_id == first.event_id);
    assert(list.events[0].instrument_id == first.instrument_id);
    assert(list.events[0].side == first.side);
    assert(list.events[0].order_type == first.order_type);
    assert(list.events[0].price_cents == first.price_cents);
    assert(list.events[0].quantity == first.quantity);

    assert(list.events[1].event_id == second.event_id);
    assert(list.events[1].instrument_id == second.instrument_id);
    assert(list.events[1].side == second.side);
    assert(list.events[1].order_type == second.order_type);
    assert(list.events[1].price_cents == second.price_cents);
    assert(list.events[1].quantity == second.quantity);

    free_replay_events(&list);
    assert(list.events == NULL);
    assert(list.count == 0);
}

static void test_load_missing_file(void) {
    // Create a unique path, then remove the file so it no longer exists.
    char path[] = "/tmp/quantengine_missing_XXXXXX";
    int descriptor = mkstemp(path);
    assert(descriptor != -1);

    FILE *file = fdopen(descriptor, "wb");
    assert(file != NULL);
    assert(fclose(file) == 0);
    assert(remove(path) == 0);

    ReplayEventList list = {0};
    char error[128] = {0};

    int result = load_replay_file(
        path, &list, error, sizeof(error)
    );

    assert(result == 0);
    assert(strstr(error, "Could not open") != NULL);
    assert(list.events == NULL);
    assert(list.count == 0);
}

static void test_execute_valid_replay(void) {
    ReplayEventList list = {0};
    char error[128] = {0};

    assert(load_replay_file(
        "tests/input/replay_valid.csv",
        &list, error, sizeof(error)
    ) == 1);

    Order orders[2] = {0};
    int order_count = 0;
    int next_order_id = 1;

    Trade trades[2] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    ReplaySummary summary = execute_replay(
        &list,
        orders, 2, &order_count, &next_order_id,
        trades, 2, &trade_count, &next_trade_id
    );

    // Both events are accepted; together they produce one execution.
    assert(summary.processed_events == 2);
    assert(summary.accepted_events == 2);
    assert(summary.rejected_events == 0);
    assert(summary.recorded_trades == 1);
    assert(summary.capacity_stops == 0);

    assert(next_order_id == 3);
    assert(trade_count == 1);
    assert(next_trade_id == 2);

    // The market buy takes the available 2 units at the resting sell price.
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 2);
    assert(trades[0].sell_order_id == 1);
    assert(trades[0].instrument_id == INSTRUMENT_AAPL);
    assert(trades[0].price_cents == 1000);
    assert(trades[0].quantity == 2);

    // Only the filled limit-order record occupies storage.
    assert(order_count == 1);
    assert(orders[0].id == 1);
    assert(orders[0].order_type == ORDER_LIMIT);
    assert(orders[0].quantity == 0);

    // Executing events must not change their original requested quantities.
    assert(list.count == 2);
    assert(list.events[0].quantity == 2);
    assert(list.events[1].quantity == 5);
    assert(list.events[1].price_cents == 0);

    free_replay_events(&list);
}

static void test_replay_continues_after_capacity_rejection(void) {
    // Validated event values; only one resting-order slot is available.
    ReplayEvent events[] = {
        { .event_id = 1, .instrument_id = INSTRUMENT_AAPL,
          .side = SELL, .order_type = ORDER_LIMIT,
          .price_cents = 1000, .quantity = 2 },

        { .event_id = 2, .instrument_id = INSTRUMENT_AAPL,
          .side = BUY, .order_type = ORDER_LIMIT,
          .price_cents = 1000, .quantity = 2 },

        { .event_id = 3, .instrument_id = INSTRUMENT_AAPL,
          .side = BUY, .order_type = ORDER_MARKET,
          .price_cents = 0, .quantity = 2 },

        { .event_id = 4, .instrument_id = INSTRUMENT_AAPL,
          .side = BUY, .order_type = ORDER_LIMIT,
          .price_cents = 900, .quantity = 3 }
    };

    // This list borrows the local array; do not free it.
    ReplayEventList list = { .events = events, .count = 4 };

    Order orders[1] = {0};
    int order_count = 0;
    int next_order_id = 1;

    Trade trades[2] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    ReplaySummary summary = execute_replay(
        &list,
        orders, 1, &order_count, &next_order_id,
        trades, 2, &trade_count, &next_trade_id
    );

    assert(summary.processed_events == 4);
    assert(summary.accepted_events == 3);
    assert(summary.rejected_events == 1);
    assert(summary.recorded_trades == 1);
    assert(summary.capacity_stops == 0);

    // Event 2 was rejected, so event 3 receives order ID 2.
    assert(trade_count == 1);
    assert(trades[0].buy_order_id == 2);
    assert(trades[0].sell_order_id == 1);
    assert(trades[0].price_cents == 1000);
    assert(trades[0].quantity == 2);

    // Event 4 reclaims the filled slot and receives order ID 3.
    assert(order_count == 1);
    assert(next_order_id == 4);
    assert(orders[0].id == 3);
    assert(orders[0].side == BUY);
    assert(orders[0].order_type == ORDER_LIMIT);
    assert(orders[0].price_cents == 900);
    assert(orders[0].quantity == 3);
}

static void test_replay_trade_capacity_stops(void) {
    ReplayEvent events[] = {
        { .event_id = 1, .instrument_id = INSTRUMENT_AAPL,
          .side = SELL, .order_type = ORDER_LIMIT,
          .price_cents = 1000, .quantity = 2 },

        { .event_id = 2, .instrument_id = INSTRUMENT_AAPL,
          .side = SELL, .order_type = ORDER_LIMIT,
          .price_cents = 1000, .quantity = 3 },

        { .event_id = 3, .instrument_id = INSTRUMENT_AAPL,
          .side = BUY, .order_type = ORDER_MARKET,
          .price_cents = 0, .quantity = 5 },

        { .event_id = 4, .instrument_id = INSTRUMENT_AAPL,
          .side = BUY, .order_type = ORDER_LIMIT,
          .price_cents = 1000, .quantity = 1 }
    };

    // Borrow the local event array; no free_replay_events() call is needed.
    ReplayEventList list = { .events = events, .count = 4 };

    Order orders[3] = {0};
    int order_count = 0;
    int next_order_id = 1;

    // Only one execution can be recorded.
    Trade trades[1] = {0};
    int trade_count = 0;
    int next_trade_id = 1;

    ReplaySummary summary = execute_replay(
        &list,
        orders, 3, &order_count, &next_order_id,
        trades, 1, &trade_count, &next_trade_id
    );

    assert(summary.processed_events == 4);
    assert(summary.accepted_events == 4);
    assert(summary.rejected_events == 0);
    assert(summary.recorded_trades == 1);
    assert(summary.capacity_stops == 2);

    // Event 3 records its first execution before storage fills.
    assert(trade_count == 1);
    assert(next_trade_id == 2);
    assert(trades[0].id == 1);
    assert(trades[0].buy_order_id == 3);
    assert(trades[0].sell_order_id == 1);
    assert(trades[0].instrument_id == INSTRUMENT_AAPL);
    assert(trades[0].price_cents == 1000);
    assert(trades[0].quantity == 2);

    // Event 4 still runs, reclaims the filled record and stores its remainder.
    assert(order_count == 2);
    assert(next_order_id == 5);
    assert(orders[0].id == 2);
    assert(orders[0].side == SELL);
    assert(orders[0].quantity == 3);
    assert(orders[1].id == 4);
    assert(orders[1].side == BUY);
    assert(orders[1].order_type == ORDER_LIMIT);
    assert(orders[1].quantity == 1);
}

int main(void) {
    test_parse_limit_event();
    test_parse_market_event();
    test_invalid_rows_preserve_output();
    test_parse_numeric_boundaries();
    test_parse_row_length_boundary();
    test_load_valid_file();
    test_invalid_later_row_rejects_file();
    test_load_line_endings();
    test_invalid_file_structure();
    test_file_event_limit();
    test_load_preserves_existing_list();
    test_load_missing_file();
    test_execute_valid_replay();
    test_replay_continues_after_capacity_rejection();
    test_replay_trade_capacity_stops();

    printf("Replay parser tests passed.\n");
    return 0;
}