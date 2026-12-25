#include <assert.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>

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

int main(void) {
    test_parse_limit_event();
    test_parse_market_event();
    test_invalid_rows_preserve_output();
    test_parse_numeric_boundaries();
    test_parse_row_length_boundary();

    printf("Replay parser tests passed.\n");
    return 0;
}