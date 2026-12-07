#ifndef INPUT_H
#define INPUT_H

typedef enum {
    INPUT_OK,
    INPUT_INVALID,
    INPUT_END
} InputResult;

// Read one inteter within the inclusive minimum/maximum range.
// Write to *value only when input is valid.
InputResult read_int(const char *prompt, int minimum, int maximum, int *value);

#endif