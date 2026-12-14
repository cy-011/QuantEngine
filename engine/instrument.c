#include <stdio.h>

#include "instrument.h"

int is_valid_instrument(int instrument_id) {
    // Only the three defined instruments are supported.
    switch(instrument_id) {
        case INSTRUMENT_APPL:
        case INSTRUMENT_MSFT:
        case INSTRUMENT_GOOGL:
            return 1;
        
        default:
        return 0;
    }
}

const char *get_instrument_symbol(int instrument_id) {
    // Translate a store ID into its display symbol.
    switch(instrument_id) {
        case INSTRUMENT_APPL:
            return "APPL";

        case INSTRUMENT_MSFT:
            return "MSFT";

        case INSTRUMENT_GOOGL:
            return "GOOGL";

        default:
            return "UNKNOWN";
    }
}

const char *get_instrument_name(int instrument_id) {
    // Translate a stored ID into its readable name.
    switch(instrument_id) {
        case INSTRUMENT_APPL:
            return "Apple";

        case INSTRUMENT_MSFT:
            return "Microsoft";

        case INSTRUMENT_GOOGL:
            return "Alphabet";

        default:
            return "Unknown";
    }

}

InputResult select_instrument(int *instrument_id) {
    printf("\n=== Select Instrument ===\n");
    printf("1. APPL - Apple\n");
    printf("2. MSFT - Microsoft\n");
    printf("3. GOOGL - Alphabet\n");

    // Read into a temporary variable to preserve the caller's
    // selection if input is invalid or ends
    int selected;
    InputResult result = read_int(
        "Select an instrument: ",
        INSTRUMENT_APPL,
        INSTRUMENT_GOOGL,
        &selected
    );

    if (result != INPUT_OK) {
        if (result == INPUT_INVALID) {
            printf("Invalid instrument selection.\n");
        }
        return result;
    }

    // Check membership as well as the numeric input range.
    if (!is_valid_instrument(selected)) {
        printf("Invalid instrument selection.\n");
        return INPUT_INVALID;
    }

    *instrument_id = selected;
    return INPUT_OK;
}
