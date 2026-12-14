#ifndef INSTRUMENT_H
#define INSTRUMENT_H

#include "input.h"

// Fixed instrument IDs used by orders, trades and CLI selection.
typedef enum {
    INSTRUMENT_AAPL = 1,
    INSTRUMENT_MSFT = 2,
    INSTRUMENT_GOOGL = 3
} InstrumentID;

// Return 1 for a supported instrument ID, otherside 0.
int is_valid_instrument(int instrument_id);

// Return the instrument symbol, or "UNKNOWN" for an supported ID.
const char *get_instrument_symbol(int instrument_id);

// Return the instrument name, or "Unknown" for an unsupported ID.
const char *get_instrument_name(int instrument_id);

// Display supported instruments and read one selection.
// Update *instrument_id only when input is valid.
InputResult select_instrument(int *instrument_id);
 
#endif