#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#include "input.h"


InputResult read_int(const char *prompt, int minimum, int maximum, int *value) {

    char buffer [128];
    char *end;

    // Print the prompt, such as "Enter quantity: ".
    printf("%s", prompt);

    // Display the prompt immediately before waiting for input.
    // This is useful becasue the prompt has no newline.
    fflush(stdout);

    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return INPUT_END;
    }

    if (strchr(buffer, '\n') == NULL) {
        int ch = getchar();

        if (ch != '\n' && ch != EOF) {
            // Discard the rest of an oversized line.
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }

            return INPUT_INVALID;
        }
    }

    // Convert using base 10 and check for numeric overflow.
    // Clear any previous error so we can detect overflow from strtol.
    errno = 0;

    // Convert buffer's text to a long integer using base 10.
    // end points to where conversion stopped.
    // If the number is outside long's range, errno becomes ERANGE.
    long number = strtol(buffer, &end, 10);

    // No digits were read, or the number exceeded long's range.
    if (end == buffer || errno == ERANGE) {
        return INPUT_INVALID;
    }

    // Allow spaces and other whitespace after the number.
    while (isspace((unsigned char)*end)) {
        end++;
    }

    // Reject remaining characters, such as abc or .5.
    if (*end != '\0') {
        return INPUT_INVALID;
    }

    // Check the caller's allowed range before converting to int.
    if (number < minimum || number > maximum) {
        return INPUT_INVALID;
    }

    // Update the caller\s variable only after every check passes.
    *value = (int)number;

    return INPUT_OK;
}

