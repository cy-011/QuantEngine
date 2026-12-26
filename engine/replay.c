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