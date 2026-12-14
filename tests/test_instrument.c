#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "instrument.h"

static void test_supported_instruments() {
    // Each supported ID must map to the correct symbol and name.
    assert(is_valid_instrument(INSTRUMENT_APPL) == 1);
    assert(strcmp(get_instrument_symbol(INSTRUMENT_APPL), "APPL") == 0);
    assert(strcmp(get_instrument_name(INSTRUMENT_APPL), "Apple") == 0);

    assert(is_valid_instrument(INSTRUMENT_MSFT) == 1);
    assert(strcmp(get_instrument_symbol(INSTRUMENT_MSFT), "MSFT") == 0);
    assert(strcmp(get_instrument_name(INSTRUMENT_MSFT), "Microsoft") == 0);

    assert(is_valid_instrument(INSTRUMENT_GOOGL) == 1);
    assert(strcmp(get_instrument_symbol(INSTRUMENT_GOOGL), "GOOGL") == 0);
    assert(strcmp(get_instrument_name(INSTRUMENT_GOOGL), "Alphabet") == 0);
}

static void test_unsupported_instruments() {
    int invalid_ids[] = {INT_MIN, -1, 0, 4, INT_MAX};
    int count = sizeof(invalid_ids) / sizeof(invalid_ids[0]);

    // Unsupported IDs must return the documented fallback values.
    for (int i = 0; i < count; i++) {
        int id = invalid_ids[i];

        assert(is_valid_instrument(id) == 0);
        assert(strcmp(get_instrument_symbol(id), "UNKNOWN") == 0);
        assert(strcmp(get_instrument_name(id), "Unknown") == 0);
    }
}

int main() {
    test_supported_instruments();
    test_unsupported_instruments();

    printf("Instrument tests passed.\n");
    return 0;
}
