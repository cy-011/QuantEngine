#ifndef REPLAY_H
#define REPLAY_H

#include <stddef.h>

#include "order.h"

// Maximum CSV row length
#define REPLAY_MAX_LINE_LENGTH 255

// Input event from CSV; engine order and trade IDs are assigned later.
typedef struct {
    int event_id;
    int instrument_id;
    OrderSide side;
    OrderType order_type;
    int price_cents;
    int quantity;
} ReplayEvent;

// Parse one data row whose line ending has already been removed.
// Return 1 on success, or 0 with an error message on failure.
// Preserve *event on failure. the input line is never modified.
int parse_replay_event(
    const char *line,
    int expected_event_id,
    ReplayEvent *event,
    char *error,
    size_t error_capacity
);

#endif