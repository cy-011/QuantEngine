#ifndef REPLAY_H
#define REPLAY_H

#include <stddef.h>

#include "order.h"

// Maximum CSV row length
#define REPLAY_MAX_LINE_LENGTH 255

// Maximum number of events acceoted from one replay file.
#define REPLAY_MAX_EVENTS 10000

// Input event from CSV; engine order and trade IDs are assigned later.
typedef struct {
    int event_id;
    int instrument_id;
    OrderSide side;
    OrderType order_type;
    int price_cents;
    int quantity;
} ReplayEvent;

// Totals accumulated while submitting validated replay events.
typedef struct {
    int processed_events; // Events submitted to the engine
    int accepted_events;  // Events assigned an engine order ID.
    int rejected_events;  // Events rejected by submission.
    int recorded_trades;  // Executions created during this replay.
    int capacity_stops;   // Accepted orders stopped by trade capacity.
} ReplaySummary;

// Owns the dynamic allocated events from one validated file.
typedef struct {
    ReplayEvent *events;
    int count;
} ReplayEventList;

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

// Load and validate an entire file without submitting orders.
// The caller must supply an empty list: events == NULL and count == 0.
// Return 1 on success, or 0 with a descriptive error.
// Preserve the output list on failure.
int load_replay_file(
    const char *path,
    ReplayEventList *list,
    char *error,
    size_t error_capacity
);

// Release loaded events and reset the list to its empty state.
void free_replay_events(ReplayEventList *list);

// Submit validated events in file order and report each outcome.
// Return totals without modifiying or freeing the input event list.
ReplaySummary execute_replay(
    const ReplayEventList *list,
    Order orders[],
    int order_capacity,
    int *order_count,
    int *next_order_id,
    Trade trades[],
    int trade_capacity,
    int *trade_count,
    int *next_trade_id
);

#endif