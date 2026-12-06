# Development Log

## Phase 1: Order Book and Matching Engine

### Implemented
- Defined the Order structure and BUY/SELL enum.
- Added a repeating command-line menu.
- Added buy and sell order entry with basic validation.
- Stored orders in an array with unique IDs.
- Implemented price priority and arrival priority.
- Handled full and partial fills.
- Displayed trades and remaining orders.
- Added a Makefile and project documentation.

### Problems Resolved
- Fixed missing and misplaced braces around switch cases.
- Added separate case scopes to avoid variable redefinitions.
- Moved array index usage inside its for loop.
- Corrected misspelled identifiers.

### Validation
- Checked full and partial fills.
- Checked incompatible prices and same-side orders.
- Checked incoming buys and sells.
- Checked price priority and arrival priority.
- Checked matching across multiple price levels.

### What I Learned
- Using structs and enums to represent orders.
- Passing pointers so functions can update orders.
- Understanding variable scope and array indexing.
- Compiling multiple C files with a Makefile.

### Next Improvements
- Strengthen numeric input validation.
- Reuse storage occupied by filled orders.