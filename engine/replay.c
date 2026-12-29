#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "replay.h"

// Accept decimal digits only, with no signs or whitespace.
// Preserve *value if the field is invalid.
static int parse_replay_integer(const char *text, int *value)
{
    if (text[0] == '\0')
    {
        return 0;
    }

    int parsed = 0;

    for (size_t i = 0; text[i] != '\0'; i++)
    {
        if (text[i] < '0' || text[i] > '9')
        {
            return 0;
        }

        int digit = text[i] - '0';

        // Check before multiplying or adding to avoid integer overflow.
        if (parsed > INT_MAX / 10 ||
            (parsed == INT_MAX / 10 && digit > INT_MAX % 10))
            {
                return 0;
            }

        parsed = parsed * 10 + digit;
    }

    // Update the caller's output only after the entire field is valid.
    *value = parsed;
    return 1;
}

// Split a writable row into six fields by replacing commas with '\0'.
// The caller supplies a working copy, so the original input stays unchanged.
static int split_replay_fields(char *row, char *fields[6])
{
    int field_count = 1;
    fields[0] = row;

    for (size_t i = 0; row[i] != '\0'; i++)
    {
        if (row[i] == ',')
        {
            // Six fields permit only 5 commas.
            if (field_count == 6)
            {
                return 0;
            }

            row[i] = '\0';
            fields[field_count] = &row[i + 1];
            field_count++;
        }
    }

    if (field_count != 6)
    {
        return 0;
    }

    // Reject empty fields, including leading or trailing empty fields.
    for (int i = 0; i < 6; i++)
    {
        if (fields[i][0] == '\0')
        {
            return 0;
        }
    }

    return 1;
}

// Write an error safely and return the parser's failure value.
static int replay_parse_error(
    char *error,
    size_t capacity,
    const char *message
) {
    if (error != NULL && capacity > 0)
    {
        snprintf(error, capacity, "%s", message);
    }

    return 0;
}

int parse_replay_event(
    const char *line,
    int expected_event_id,
    ReplayEvent *event,
    char *error,
    size_t error_capacity
) {
    size_t length = 0;

    while (length <= REPLAY_MAX_LINE_LENGTH && line[length] != '\0')
    {
        length++;
    }

    if (length == 0 || length > REPLAY_MAX_LINE_LENGTH)
    {
        return replay_parse_error(
            error, error_capacity, "Row is empty or exceeds 255 characters."
        );
    }

    char row[REPLAY_MAX_LINE_LENGTH + 1];
    memcpy(row, line, length + 1);

    char *fields[6];

    if (!split_replay_fields(row, fields))
    {
        return replay_parse_error(
            error, error_capacity, "Expected six non-empty CSV fields."
        );
    }

    // Build a temp event; leave the caller's event unchanged on failure.
    ReplayEvent parsed = {0};

    if (!parse_replay_integer(fields[0], &parsed.event_id) ||
        expected_event_id < 1 ||
        parsed.event_id != expected_event_id)
        {
            return replay_parse_error(
                error, error_capacity, "Invalid or out-of-sequence event ID."
            );
    }

    if (!parse_replay_integer(fields[1], &parsed.instrument_id) ||
        !is_valid_instrument(parsed.instrument_id))
        {
            return replay_parse_error(
                error, error_capacity, "Unsupported instrument ID."
            );
    }

    if (strcmp(fields[2], "BUY") == 0)
    {
        parsed.side = BUY;
    }
    else if (strcmp(fields[2], "SELL") == 0)
    {
        parsed.side = SELL;
    }
    else
    {
        return replay_parse_error(
            error, error_capacity, "Side must be BUY or SELL."
        );
    }

    if (strcmp(fields[3], "LIMIT") == 0)
    {
        parsed.order_type = ORDER_LIMIT;
    }
    else if (strcmp(fields[3], "MARKET") == 0)
    {
        parsed.order_type = ORDER_MARKET;
    }
    else
    {
        return replay_parse_error(
            error, error_capacity, "Order type must be LIMIT or MARKET."
        );
    }

    if (!parse_replay_integer(fields[4], &parsed.price_cents) ||
        (parsed.order_type == ORDER_LIMIT && parsed.price_cents == 0) ||
        (parsed.order_type == ORDER_MARKET && parsed.price_cents != 0))
        {
            return replay_parse_error(
                error, error_capacity, "Invalid price for the order type."
            );
    }

    if (!parse_replay_integer(fields[5], &parsed.quantity) ||
        parsed.quantity == 0)
        {
            return replay_parse_error(
                error, error_capacity, "Quantity must be a positive integer."
            );
    }

    // Publish the complete event only after every field passes validation.
    *event = parsed;

    if (error != NULL && error_capacity > 0)
    {
        error[0] = '\0';
    }

    return 1;
}

void free_replay_events(ReplayEventList *list) {
    // Release the allocated event array.
    // free(NULL) is safe for an empty list.
    free(list->events);

    // Reset ownership so the list can safely be reused.
    list->events = NULL;
    list->count = 0;
}

// Read one line, removing LF or CRLF.
// Accept a final line withouta newline.
// The caller supplies a buffer of REPLAY_MAX_LINE_LENGTH + 1 bytes.
static int read_replay_line(
    FILE *file,
    char *line,
    char *error,
    size_t error_capacity
) {
    size_t length = 0;

    for (;;) {
        // fgetc returns int so it can represent every byte and EOF.
        int character = fgetc(file);

        if (character == EOF) {
            if (ferror(file)) {
                replay_parse_error(
                    error, error_capacity, "Could not read input file."
                );
                return -1;
            }

            if (length == 0) {
                return 0;
            }

            // Preserve a final line that has no newline.
            break;
        }

        if (character == '\n') {
            break;
        }

        if (character == '\r') {
            // A carriage return is valid only as part of CRLF.
            int next = fgetc(file);

            if (next != '\n') {
                replay_parse_error(
                    error, error_capacity,
                    ferror(file)
                        ? "Could not read input file."
                        : "Standalone carrige return is not supported."
                );
                return -1;
            }

            break;
        }

        // Embedded null bytes would hide content from string parsing.
        if (character == '\0') {
            replay_parse_error(
                error, error_capacity, "Null bytes are not supported."
            );
            return -1;
        }

        if (length == REPLAY_MAX_LINE_LENGTH) {
            replay_parse_error(
                error, error_capacity, "Line exceeds 255 characters."
            );
            return -1;
        }

        line[length] = (char)character;
        length++;
    }

    line[length] = '\0';
    return 1;
}

int load_replay_file(
    const char *path,
    ReplayEventList *list,
    char *error,
    size_t error_capacity
) {
    // Require an empty destination so existing allocations are not lost.
    if (list->events != NULL || list->count != 0) {
        return replay_parse_error(
            error, error_capacity, "Output event list must be empty."
        );
    }

    // Binary mode lets out reader handle LF and CRLF explicitly.
    FILE *file = fopen(path, "rb");

    if (file == NULL) {
        return replay_parse_error(
            error, error_capacity, "Could not open input file."
        );
    }

    ReplayEvent *events = NULL;
    int count = 0;
    int line_number = 1;

    char line[REPLAY_MAX_LINE_LENGTH + 1];
    char detail[128] = {0};

    int line_result = read_replay_line(
        file, line, detail, sizeof(detail)
    );

    if (line_result != 1) {
        if (line_result == 0) {
            replay_parse_error(
                error, error_capacity, "Line 1: missing CSV header."
            );
        } else if (error != NULL && error_capacity > 0) {
            snprintf(error, error_capacity, "Line 1: %s", detail);
        }

        goto cleanup;
    }

    const char *header =
        "event_id,instrument_id,side,order_type,price_cents,quantity";

    if (strcmp(line, header) != 0) {
        replay_parse_error(
            error, error_capacity, "Line 1: invalid CSV header."
        );
        goto cleanup;
    }

    events = malloc(REPLAY_MAX_EVENTS * sizeof(*events));

    if (events == NULL) {
        replay_parse_error(
            error, error_capacity, "Could not allocate event storage."
        );
        goto cleanup;
    }

    for (;;) {
        line_number++;

        line_result = read_replay_line(
            file, line, detail, sizeof(detail)
        );

        if (line_result == 0) {
            break;
        }

        if (line_result == -1) {
            if (error != NULL && error_capacity > 0) {
                snprintf(
                    error, error_capacity,
                    "Line %d: %s", line_number, detail
                );
            }
            goto cleanup;
        }

        if (count == REPLAY_MAX_EVENTS) {
            if (error != NULL && error_capacity > 0) {
                snprintf(
                    error, error_capacity,
                    "Line %d: file exceeds 10000 events.", line_number
                );
            }
            goto cleanup;
        }

        if (!parse_replay_event(
                line, count + 1, &events[count],
                detail, sizeof(detail))) {
            if (error != NULL && error_capacity > 0) {
                snprintf(
                    error, error_capacity,
                    "Line %d: %s", line_number, detail
                );
            }
            goto cleanup;
        }

        count ++;
    }

    if (count == 0) {
        replay_parse_error(
            error, error_capacity, "File contains no event."
        );
        goto cleanup;
    }

    // Close successfully before transferring ownership to the caller.
    int close_result = fclose(file);
    file = NULL;

    if (close_result != 0) {
        replay_parse_error(
            error, error_capacity, "Could not close input file."
        );
        goto cleanup;
    }

    list->events = events;
    list->count = count;

    if (error != NULL && error_capacity > 0) {
        error[0] = '\0';
    }

    return 1;

cleanup:
    // Every failure releases temporary resources without publishing the list.
    if (file != NULL) {
        fclose(file);
    }

    free(events);
    return 0;
}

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
) {
    ReplaySummary summary = {0};
    int starting_trade_count = *trade_count;

    for (int i = 0; i < list->count; i++) {
        const ReplayEvent *event = &list->events[i];

        SubmitResult result = submit_order(
            event->side,
            event->order_type,
            event->instrument_id,
            event->price_cents,
            event->quantity,
            orders, order_capacity, order_count, next_order_id,
            trades, trade_capacity, trade_count, next_trade_id
        );

        summary.processed_events++;

        if (result.status != SUBMIT_ACCEPTED) {
            summary.rejected_events++;

            printf(
                "Event %d rejected: %s\n",
                event->event_id,
                result.status == SUBMIT_ORDER_CAPACITY
                    ? "order storage is full."
                    : "invalid order values."
            );

            // A rejected event must not prevent later events from running.
            continue;
        }

        summary.accepted_events++;

        if (result.trade_capacity_stop) {
            summary.capacity_stops++;
        }

        printf(
            "Event %d accepted | Order ID: %d"
            " | Filled: %d | Resting: %d | cancelled: %d"
            " | Trade capacity stop: %s\n",
            event->event_id,
            result.order_id,
            result.filled_quantity,
            result.resting_quantity,
            result.cancelled_quantity,
            result.trade_capacity_stop ? "yes" : "no"
        );
    }

    // Count only executions created by this call.
    summary.recorded_trades = *trade_count - starting_trade_count;

    return summary;
}