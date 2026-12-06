# QuantEngine Algorithms

## Implementation Status

This document describes the current implementation.

Basic CLI and order management belong to Phase 1.
Order book organisation belongs to Phase 2.
Trade matching belongs to Phase 3 and was implemented early.

The current input validation is basic.
Strict whole-line numeric validation is not yet implemented.


## 1. Command-Line Menu

### Objective

Allow users to choose an operation repeatedly until they exit
or the input stream ends.

### Input

An integer menu choice:

1. Add buy order
2. Add sell order
3. View order book
4. Exit

### Output

- The selected operation runs.
- Invalid choices produce an error message.
- Choice 4 ends the program.

### Algorithm

1. Initialise the menu choice to zero.
2. Repeat while the choice is not 4:
   a. Display the menu.
   b. Attempt to read an integer choice.
   c. If end of input is reached, leave the loop.
   d. If no integer was read:
      - Discard input through the next newline or end of input.
      - Display an invalid-input message.
      - Restart the menu loop.
   e. Select the operation using a switch statement:
      - 1: Run buy order entry.
      - 2: Run sell order entry.
      - 3: Display active orders.
      - 4: Display the exit message.
      - Otherwise: Display an invalid-choice message.
3. Return success from main.

### Test Cases

- Choices 1, 2 and 3 select their corresponding operations.
- Choice 4 exits.
- Choices 0 and 9 produce an invalid-choice message.
- Alphabetic input produces an error and returns to the menu.
- End of input exits cleanly.
- Mixed input such as 1abc requires stricter validation.
- Extremely large numbers require range validation.


## 2. Add a Buy or Sell Limit Order

### Objective

Accept an order, match it against existing orders and store
its remaining quantity.

### Input

- Side determined by the selected menu option.
- Limit price as a positive integer number of cents.
- Quantity as a positive integer.
- Existing orders and stored order count.
- Next available order ID.

### Output

- A rejected-order message if validation fails.
- A storage-full message if capacity is reached.
- A unique order ID for an accepted order.
- Trade messages if matching occurs.
- Updated existing quantities.
- The incoming order stored with its remaining quantity.
- Increased order count and next order ID.

### Algorithm

1. If the stored order count is at capacity:
   a. Display a storage-full message.
   b. Return to the menu.
2. Create a temporary order.
3. Set its side to BUY or SELL.
4. Attempt to read its price in cents.
5. If end of input is reached, exit the program.
6. If no integer was read or the price is non-positive:
   a. Discard the rest of the input line.
   b. Display an invalid-price message.
   c. Return to the menu without assigning an ID.
7. Attempt to read its quantity.
8. If end of input is reached, exit the program.
9. If no integer was read or the quantity is non-positive:
   a. Discard the rest of the input line.
   b. Display an invalid-quantity message.
   c. Return to the menu without assigning an ID.
10. Assign the next order ID.
11. Call the matching function against existing orders.
12. Store the incoming order with its remaining quantity.
13. Increase the stored order count.
14. Increase the next order ID.
15. Display the accepted order's ID.

### Current Implementation Notes

- Both order sides currently duplicate the entry logic.
- The uploaded main.c includes a redundant array assignment
  before matching in both entry cases.
- That first assignment should be removed in a separate cleanup.
- Matching searches only entries below order_count, so the
  redundant assignment currently falls outside its search.
- Even a fully filled incoming order is stored.
- Stored order count includes filled orders.
- Numeric prefixes may be accepted from malformed input.
- Integer overflow is not handled reliably.

### Test Cases

- Accept a buy at 1050 cents with quantity 10.
- Accept a sell at 1100 cents with quantity 5.
- Assign sequential IDs to accepted orders.
- Reject zero or negative price.
- Reject zero or negative quantity.
- Reject alphabetic price or quantity input.
- Confirm rejected orders do not consume IDs.
- Confirm existing orders are unchanged after rejection.
- Accept the final available storage slot.
- Reject another order after capacity is reached.
- Handle end of input at the price or quantity prompt.
- Reject mixed and out-of-range numeric input after
  stricter validation is implemented.


## 3. Match an Incoming Limit Order

### Objective

Execute compatible orders using price priority followed
by arrival priority.

### Input

- A pointer to the incoming order.
- The existing order array in arrival order.
- The number of existing stored orders.

### Output

- Reduced incoming quantity.
- Reduced quantities on matched existing orders.
- Printed trade price, quantity and participating order IDs.
- Unchanged quantities when no compatible order exists.

### Algorithm

1. Repeat while the incoming quantity is positive:
   a. Set the best matching index to -1.
   b. Visit each existing order in arrival order.
   c. Skip orders with no remaining quantity.
   d. Skip orders on the incoming order's side.
   e. Check price compatibility:
      - For an incoming buy, skip sells priced above its limit.
      - For an incoming sell, skip buys priced below its limit.
   f. Select the first compatible order as the initial candidate.
   g. Replace the candidate only when a better price is found:
      - Lower sell price for an incoming buy.
      - Higher buy price for an incoming sell.
   h. At equal prices, keep the earlier candidate.
   i. After the search, stop if no candidate was found.
   j. Set trade quantity to the smaller remaining quantity.
   k. Set trade price to the existing order's price.
   l. Subtract trade quantity from both orders.
   m. Print the trade details.
2. Return when the incoming order is filled or no compatible
   order remains.

### Assumptions

- Prices and quantities passed to the function are valid.
- Existing orders remain in arrival order.
- The incoming order is separate from the searched entries.
- All orders refer to one implicit instrument.
- All orders are limit orders.

### Test Cases

- Full fill: equal compatible quantities leave both at zero.
- Partial fill: the larger order retains the difference.
- No match: buy limit below sell limit leaves both unchanged.
- Incoming buy trades at the existing sell price.
- Incoming sell trades at the existing buy price.
- Incoming buy selects the lowest compatible sell.
- Incoming sell selects the highest compatible buy.
- Equal prices select the earliest order.
- One incoming order matches several existing orders.
- A remainder stays active when compatible liquidity runs out.
- Filled orders are skipped.
- Same-side orders are skipped.
- An empty existing array produces no trade.

### Manual Check Status

Manual matching checks were completed for full and partial
fills, incompatible prices, incoming buys and sells,
best-price priority, arrival priority, multiple price levels
and same-side orders.

Automated matching tests have not yet been added.


## 4. Display Active Orders

### Objective

Display orders that still have quantity available to trade.

### Input

- The stored order array.
- The stored order count.

### Output

For each active order:

- Order ID.
- BUY or SELL.
- Limit price formatted as dollars and cents.
- Remaining quantity.

If no orders are active, display an empty-book message.

### Algorithm

1. If the stored order count is zero:
   a. Display the empty-book message.
   b. Return to the menu.
2. Display the order book heading.
3. Set the active order count to zero.
4. Visit each stored order:
   a. Skip orders with zero quantity.
   b. Increase the active order count.
   c. Display the ID and side.
   d. Calculate whole dollars as price_cents / 100.
   e. Calculate remaining cents as price_cents % 100.
   f. Display the price using two digits for cents.
   g. Display the remaining quantity.
5. If the active count is zero, display a no-active-orders message.

### Test Cases

- Display an empty book before any orders are added.
- Display a buy order.
- Display a sell order.
- Display several active orders.
- Format 1050 cents as $10.50.
- Format 11 cents as $0.11.
- Hide fully filled orders.
- Display the remainder of a partially filled order.
- Display the no-active-orders message when all orders are filled.

### Current Limitation

Orders appear in arrival order.
Separate sorted buy and sell displays are planned for Phase 2.


## Planned Algorithms

Document these before their implementation:

- Strict numeric input parsing.
- Order cancellation by ID.
- Organised order book operations.
- Best bid, best ask and spread calculation.
- Trade record management.