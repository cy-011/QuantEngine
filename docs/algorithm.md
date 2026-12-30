# QuantEngine Algorithms

## Implementation Status

Phase 3 implementation and integration checks are complete.
Phase 3 is released as v0.3.0.

This document retains earlier algorithm designs to show development
progress. Later sections extend or replace earlier descriptions:

- Section 12 replaces the basic order display in Section 4.
- Section 15 extends matching with trade recording and capacity checks.
- Section 17 adds inactive-slot reclamation before limit entry.
- Section 18 adds instrument selection and isolation to entry,
  matching, collection, price queries and display.
- Section 19 adds market orders and their remainder handling.

Read the earlier designs together with these updates.
Where descriptions differ, the later section defines current behaviour.

Strict whole-line integer validation is implemented in read_int().
Standalone input-validation tests remain pending.
Display text and formatting are checked manually.

## 1. Command-Line Menu

### Objective

Repeat the menu until the user exits or input ends.

### Input

An integer menu choice:

1. Add limit buy order
2. Add limit sell order
3. View order book
4. Cancel order
5. View trade history
6. Add market buy order
7. Add market sell order
8. Exit

### Output

- Run the selected operation.
- Report invalid choices and return to the menu.
- Exit cleanly on choice 8 or end-of-input.

### Algorithm

1. Initialise order storage, trade history and ID counters.
2. Repeat while the choice is not 8:
   a. Display the menu.
   b. Read a whole-number choice from 1 to 8.
   c. Exit if input ends.
   d. Report invalid input and repeat.
   e. Run the selected operation:
      - 1 or 2: Select an instrument and call add_order.
      - 3: Select an instrument and display its order book.
      - 4: Read an order ID and call cancel_order.
      - 5: Display trade history.
      - 6 or 7: Select an instrument and call add_market_order.
      - 8: Exit.
   f. Exit cleanly if input ends at any operation's input prompt.
3. Return success from main.

### Test Cases

- All eight choices select the expected operation.
- Choices 0 and 9 are rejected.
- Invalid integer input returns to the menu.
- Invalid instrument selections reject the current action.
- Market entry requests quantity without requesting a price.
- Choice 8 exits.
- End-of-input exits cleanly at menu and operation prompts.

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

1. Reject the operation if order storage is full.
2. Create a temporary order and set its side.
3. Call read_int for price, allowing 1 through INT_MAX.
4. If INPUT_END is returned, return INPUT_END to the caller.
5. If INPUT_INVALID is returned:
   a. Display an invalid-price message.
   b. Return to the menu without assigning an ID.
6. Call read_int for quantity, allowing 1 through INT_MAX.
7. If INPUT_END is returned, return INPUT_END to the caller.
8. If INPUT_INVALID is returned:
   a. Display an invalid-quantity message.
   b. Return to the menu without assigning an ID.
9. Assign the next order ID.
10. Match against existing orders.
11. Store the incoming order with its remaining quantity.
12. Increase the stored order count and next order ID.
13. Display confirmation.

### Current Implementation Notes

- Both menu cases call the shared add_order function.
- add_order uses read_int for price and quantity.
- Matching happens before the incoming order is stored.
- Fully filled incoming orders are still stored.
- Stored order count includes filled orders.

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
- Reject mixed, decimal, blank and out-of-range input.
- Accept surrounding whitespace.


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


## 5. Strict Integer Input

### Objective
Read one complete integer safely within a permitted range.

### Input
- A prompt.
- Minimum and maximum permitted values.
- A pointer to the variable that receives the valid number.

### Output
- INPUT_OK: a valid number is stored.
- INPUT_INVALID: input is rejected; the output variable is unchanged.
- INPUT_END: input ended or could not be read.

### Algorithm
1. Display the prompt and flush standard output.
2. Read a line into a buffer using fgets.
3. If reading fails, return INPUT_END.
4. If the line exceeds the buffer:
   a. Discard its remaining characters.
   b. Return INPUT_INVALID.
5. Set errno to zero.
6. Convert the text to a long using strtol with base 10.
7. Reject input if no digits were converted.
8. Reject conversion overflow indicated by ERANGE.
9. Skip whitespace after the number.
10. Reject any remaining non-whitespace characters.
11. Reject numbers outside the permitted minimum and maximum.
12. Store the validated number through the output pointer.
13. Return INPUT_OK.

### Test Cases
- Accept valid integers.
- Accept surrounding whitespace.
- Reject alphabetic input such as abc.
- Reject mixed input such as 10abc.
- Reject decimals such as 10.5.
- Reject blank lines.
- Reject values outside the permitted range.
- Reject oversized numeric input.
- Reject a 150-digit line, then accept the next valid input.
- Exit cleanly when input ends at the menu, price or quantity prompt.

### Implementation Status
Implemented in engine/input.c and declared in include/input.h.

Used for menu choices and both buy/sell price and quantity input.

The manual checks performed passed.
Automated order-entry tests exercise selected validation cases.
Standalone read_int tests have not yet been added.


## 6. Shared Order Entry

### Objective 
Use one function to handle buy and sell order entry.

### Input
- Order side: BUY or SELL
- Existing order array.
- Storage capacity
- Pointers to the order count and next order ID.

### Output
- An accepted order is matched and stored.
- Counts and IDs are updated only after acceptance.
- Invalid input or full storage produces an error message.
- An input result tells main whether input ended.

### Algorithm
1. Check whether storage is full.
2. Create a temporary order with the supplied side.
3. Read and validate the price using read_int.
4. Return INPUT_END if input ends.
5. Return INPUT_INVALID if the price is invalid.
6. Read and validate the quantity using read_int.
7. Return INPUT_END if input ends.
8. Return INPUT_INVALID if the quantity is invalid.
9. Assign the next order ID.
10. Match against existing orders.
11. Store the order with its remainding quantity.
12. Increase the order count and next order ID.
13. Display confirmation for the supplied side.
14. Return INPUT_OK

### Test Cases
- Accept and display a buy order.
- Accept and display a sell order.
- Preserve sequential IDs accross both sides.
- Reject invalid price or quantity without changing count.
- Reject an order when storage is full.
- Exit cleanly when input ends.
- Preserve existing full and partial matching behaviour.

### Implementation Status
Implemented in engine/order.c and declared in include/order.h.

Both buy and sell menu cases call add_order().
Manual checks confirmed buy/sell entry, invalid input handling,
and clean end-of-input exits.

## 7. Cancel an Order by ID

### Objective
Cancel the remaining quantity of one order using its unique ID.

### Inputs
- Stored orders array.
- Number of stored orders.
- Order ID to cancel.

### Outputs
- Return 1 if cancellation succeeds.
- Return 0 if the order is missing or already inactive.
- Display the corresponding result message.

### Algorithm
1. Loop through the stored orders.
2. Compare each order's ID with the requested ID.
3. If the IDs match:
   a. If the remaining quantity is zero, report that the order
      is already inactive and return 0.
   b. Otherwise, set its remaining quantity to zero.
   c. Report successful cancellation and return 1.
4. If the loop ends without a match, report that the order
   was not found and return 0.

### Behaviour
- Other orders remain unchanged.
- Stored order count and next order ID remain unchanged.
- Completed trades remain unchanged.
- Matching and order book display skip zero-quantity orders.
- Zero quantity represents both filled and cancelled orders
  in the current implementation.

### CLI Input Handling
- Read the ID using read_int(), accepting 1 through INT_MAX.
- Reject invalid input without attempting cancellation.
- Exit cleanly if input ends at the cancellation prompt.

### Planned Algorithms

Document these before their implementation:

- Organised order book operations.
- Best bid, best ask and spread calculation.
- Trade record management.

## 8. Collect Active Order Indices

### Objective

Collect the array indices of active orders for one requested
side without changing the original orders.

### Inputs

- Original orders array in arrival order.
- Number of stored orders.
- Requested side: BUY or SELL.
- Output array for collected indices.
- Capacity of the output array.

### Outputs

- On success, return the number of collected indices.
- Return 0 if no active orders match the requested side.
- Return -1 if the output capacity is insufficient.
- Leave the output array unchanged when capacity is insufficient.
- Leave all original orders unchanged.

### Preconditions

- Order count and output capacity are non-negative.
- The requested side is BUY or SELL.
- Arrays provide valid storage for their stated sizes.
- The output array does not overlap the original orders.

### Algorithm

1. Set the required index count to zero.
2. Visit every stored order.
3. Count orders whose side matches the requested side
   and whose remaining quantity is greater than zero.
4. If the required count exceeds output capacity,
   return -1 without writing any indices.
5. Set the collected count to zero.
6. Visit every stored order again, in arrival order.
7. For each matching active order:
   a. Store its array index in the output array.
   b. Increase the collected count.
8. Return the collected count.

### Behaviour

- Call once for BUY and once for SELL to build separate lists.
- Store array positions, not order IDs.
- Exclude filled and cancelled orders.
- Preserve arrival order in the collected list.
- Do not sort or modify the original orders.
- Only output entries below the returned count are valid.

### Test Cases

- Empty order storage returns 0.
- No active orders on the requested side returns 0.
- Collect active buys from a mixed book.
- Collect active sells from a mixed book.
- Exclude zero-quantity orders.
- Preserve arrival order.
- Accept output capacity exactly equal to the required count.
- Insufficient capacity returns -1 without changing output.
- Zero capacity succeeds when no indices are needed.
- Zero capacity fails when active matching orders exist.
- Original order fields remain unchanged.

### Implementation Status

Implemented in engine/order_book.c and declared in
include/order_book.h.

Automated tests in tests/test_order_book.c pass through make test.
They cover active-side collection, inactive-order exclusion,
arrival order, exact and insufficient capacity, zero capacity,
empty storage, a missing side and original-order preservation.

Integrated into the organised order-book display used by menu option 3.

## 9. Sort Order Indices by Price-Time Priority

### Objective

Sort collected order indices by price while preserving
arrival priority for equal-price orders.

### Inputs

- Original orders array.
- Collected indices for one order side.
- Number of collected indices.
- Requested side: BUY or SELL.

### Outputs

- Indices sorted by descending price for BUY.
- Indices sorted by ascending price for SELL.
- Equal-price indices retain their original relative order.
- Original orders remain unchanged.

### Preconditions

- Indices refer to valid active orders of the requested side.
- Indices initially follow arrival order.
- Count is non-negative and fits the indices array.
- The requested side is BUY or SELL.

### Algorithm

1. Start at the second index in the list.
2. Save the current index as the key.
3. Compare its order price with preceding entries.
4. Shift a preceding entry right only when:
   a. BUY: its price is lower than the key price.
   b. SELL: its price is higher than the key price.
5. Stop when an entry has equal or better price priority,
   or the beginning of the list is reached.
6. Insert the key into the resulting position.
7. Repeat for every remaining index.

### Behaviour

- Sort only the indices array.
- Do not move or modify original orders.
- Do not shift entries with equal prices.
- Empty and single-entry lists require no changes.

### Test Cases

- Empty and single-entry lists.
- Buys sorted highest price first.
- Sells sorted lowest price first.
- Equal-price orders retain arrival priority on both sides.
- Already sorted and reverse-sorted lists.
- Original order fields remain unchanged.

### Implementation Status

Implemented in engine/order_book.c and declared in
include/order_book.h.

Automated tests pass through make test for buy and sell sorting,
equal-price arrival priority, empty and single-entry lists,
already sorted and reverse-sorted lists, and original-order
preservation.

Integrated into the organised order-book display used by menu option 3.

## 10. Query the Best Price

### Objective

Find the highest active buy price or lowest active sell price without modifying orders.

### Inputs

- Original orders array.
- Number of stored orders.
- Requested side: BUY or SELL.
- Pointer to receive the best price in cents.

### Outpuets

- Return 1 when an active order exists on the requested side.
- On success, write the best price through the output pointer.
- Return 0 when no active order exists on that side.
- Leave the output unchanged when returning 0.
- Leave all orignal orders unchanged.

### Preconditions

- Order count is non-negative.
- The orders array provides storage for the stated count.
- The requested side is BUY or SELLL.
- The output pointer refers to a writable integer separate from the original orders.

### Algorithm

1. Set a found flag to false.
2. Visit eery stored order.
3. Skip orders on the other side or with quantity at most zero.
4. If no candidate has been found:
   a. Save this order's price as the best price.
   b. Set the found flag to true.
5. Otherside, replace the saved price only when:
   a. BUY: the current price is higher.
   b. SELL: the current price is lower.
6. If no candidate was found, return 0 without changing output.
7. Write the saved price through the output pointer.
8. Return 1.

### Behaviour

- BUY queries return the best bid.
- BSELLUY queries return the best ask.
- Filled and cancelled orders are excluded.
- Scan current orders directly; sorting is not required.
- Equal prices product the same price result.
- Repeated queries reflect current remaining quantities.

### Test Cases

- Highest active buy price is returned.
- Lowest active sell price is returned.
- Zero-quantity orders are excluded.
- Empty storage returns 0 and preserves output.
- A missing side returns 0 and preserves output.
- An entirely inactive book returns 0.
- A single active order returns its price.
- Prices of 1 and INT_MAX are supported.
- Queries reflect an order becoming inactive.
- Original order fields remain unchanged.

### Implementation Status

Implemented in engine/order_book.c and declared in
include/order_book.h.

Automated tests in tests/test_order_book.c pass through make test.
Integrated into the organised order-book display used by menu option 3.

## 11. Query the Bid-Ask Spread

### Objective 

Calculate best ask minus best bid using active order prices.

### Inputs

- Original orders array.
- Number of stored orders.
- Pointer to receive te spread in cents.

### Outputs

- Return 1 and write the spread when both sides are available.
- Return 0 if either side is unavailable.
- Leave output unchanged when returning 0.
- Leave original orders unchanged.

### Preconditions

- Order count is non-negative.
- The orders arrays provides storage for the staes count.
- Active order prices are between 1 and INT_MAX.
- The output pointer refers to a writable integer separate from the original orders.

### Algorithm

1. Query the best BUY price using get_get_price.
2. If no best bid exists, return 0.
3. Query the best SELL price using get_get_price.
4. If no best ask exists, return 0.
5. Write best ask minus best bid through the output pointer.
6. Return 1.

### Behaviour

- Keep the result in integer cents.
- A positive spread means best ask exceeds best bid.
- Equal best prices produces zero.
- A crossed book produces a negative spread.
- Zero and negative results are valid calculated values, distinct from an unavailable spread.
- Normal CLI matching should consume compatible orders, buy directly constructed test books may be crossed.

### Test Cases

- Correct positive spread from unsorted active orders.
- Inactive orders do not affect the spread.
- Empty, buy-only, sell-only and inactive books return 0.
- Unavailable results leave output unchanged.
- Equal best prices produce zero.
- A crossed book produces a negative result.
- Boundary prices of 1 and INT_MAX.
- Queries reflect changes in remaining quantity.
- Original order fields remain unchanged.

### Implementation Status

Implemented in engine/order_book.c and declared in
include/order_book.h.

Automated tests in tests/test_order_book.c pass through make test.
Integrated into the organised order-book display used by menu option 3.

## 12. Display the Organised Order Book

### Objective 

Display active buys and sells in price-time order, followed by best bid, best ask and spread.

### Inputs

- Original orders array in arrival orders.
- Number of stored orders.
- Separate buy and sell index workspace arrays.
- Capacity of each workspace array.

### Outputs 

- BUY section: highest price first.
- SELL section: lowest price first.
- Each active order's ID, price and remaining quantity.
- Clear messages when either side is empty.
- Best bid, best ask and spread, or unavailable messages.
- A capacity error if either workspace is insufficient.
- Original orders remain unchanged.

### Preconditions 

- Order count and workspace capacity are non-negative.
- Array provide storage for their stated sizes.
- Workspace arrays are separated from each other and the orders.
- Active order prices and quantities are valid.

### ALgorithm

1. Collect active buy indices into buy workspace.
2. Collect active sell indices into sell workspace.
3. If either collection returns -1:
   a. Display a workspace-capacity error.
   b. Return without displaying a partial book.
4. Sort buy indices highest price first.
5. Sort sell indices lowest price first.
6. Display the order-book heading.
7. Display the BUY section.
   a. Show a no-active-sell message if empty.
   b. Otherwise display each referenced order.
8. Display the SELL section.
   a. Show a no-active-buy message if empty.
   b. Otherwise display each referenced order.
9. Query and display best bid, or mark it unavailble.
10. Query and display best ask, or mark it unavailble.
11. Query and display spread, or mark it unavailble.
12. Return to the caller. 

### Formatting

- Represent stored prices and spread as integer cents.
- Display monetary values with two decimal places.
- Display a negative spread with an explicit minus sign.
- Distinguish a zero spread from an unavailable spread.

### Test Cases

- Empty and entirely inactive books.
- Buy-only and sell-only books.
- Unsorted orders on both sides.
- Equal-price orders retain arrival priority.
- Correct IDs, prices and remaining quantities.
- Best prices and spread match the active book.
- Display reflects new orders, fills and cancellations.
- Insufficient workspace produces a capacity error.
- Original order fields and storage order remain unchanged.

### Implementation Status

Implemented in engine/order_book.c and called by menu option 3.

Manual CLI checks passed for empty, inactive, one-sided and
mixed books, price-time ordering, market summaries,
cancellation, full fills and partial fills.

Visual checks confirmed zero and negative spread formatting
and a capacity error without a partial book.

Automated assertions confirmed original-order preservation.
All three test suites passed through make test.


## 13. Verify Existing Limit-Order Matching

### Ojbective

Automatically verify existing matching behaviour before 
introducing trade recording and other Phase 3 changes,

### Inputs

- An incoming limit order.
- Exisiting orders in arrival orders.
- Number of existing orders.

### Expected Behaviour

- Incoming buys select the lowest compatible sell price.
- Incoming sells select the lowest compatible buy price.
- Equal prices preserve existing arrival priority.
- Same-side and zero-quantity orders are skipped.
- Incompatible prices leave quantities unchanged.
- Each execution reudces both sides by the same quantity.
- Matching stops when the incoming order is filled or no compatible active order remains.
- IDs, sides and limit prices remain unchanged.

### Test Cases

- Empty existing order storage.
- Same-side orders only.
- Inactive opposite-side orders.
- Incompatible buy and sell prices.
- Exact-price compatibility.
- Full fill with equal quantities.
- Incoming order smaller than the resting order.
- Incoming order larger than the available resting quantity.
- Best-price selection for incoming buys and sells.
- Equal-price arrival priority for both incoming sides.
- Matching across multiple orders and price levels.
- Unrelated orders remain unchanged.
- Total resting quantity reduction equals incoming quantity reduction.

### Test Approach

1. Construct sample orders directly.
2. Keep the incoming order separate from existing storage.
3. Call match_order outside assert expressions.
4. Assert expected remaining quantities.
5. Check preserved order fields and unrelated orders.
6. Organise cases into named static test functions.

Execution prices are currently printed rather than returned.
Automated trade-price assertions will be added when stored
trade records become available.

### Implementation Status

Implemented in tests/test_matching.c using named test functions.

Automated assertions cover both incoming sides, empty storage,
same-side and inactive-order exclusion, incompatible prices,
exact-price full and partial fills, best-price priority,
equal-price arrival priority, multiple matches, quantity
conservation and preservation of unrelated order fields.

Execution prices and multi-trade sequence were checked visually.
Automated trade-record assertions will follow in Milestone 2.

All four test suites pass. The matching algorithm is unchanged.

## 14. Record an Executed Trade

### Objective

Append one execution to bounded trade storage and assign
a unique trade ID.

### Inputs

- Trade storage array and its capacity.
- Pointer to the stored trade count.
- Pointer to the next trade ID.
- Buy order ID and sell order ID.
- Instrument ID.
- Execution price in cents.
- Executed quantity.

### Outputs

- Return 1 when the record is stored.
- Increase trade count and next trade ID once on success.
- Return 0 when storage is full.
- On failure, leave storage, count and next ID unchanged.

### Preconditions

- Count is between zero and capacity.
- Storage provides the stated capacity.
- Counter pointers are valid and separate from trade storage.
- Order IDs, instrument ID, price and quantity are positive.
- The next trade ID is positive and can be incremented
  without integer overflow.

### Algorithm

1. Check whether trade count has reached capacity.
2. If full, return 0 without changing state.
3. Construct a trade using the next trade ID and supplied fields.
4. Store it at the current trade count.
5. Increase trade count by one.
6. Increase the next trade ID by one.
7. Return 1.

### Behaviour

- Append records in execution order.
- Do not overwrite earlier records.
- Store values rather than pointers to order records.
- Do not modify order quantities.
- The matcher must successfully record a trade before
  applying that execution's quantity changes.
- Recording does not print trade history.

### Test Cases

- Store the first trade with correct fields.
- Append multiple trades with sequential IDs.
- Preserve earlier records.
- Accept the final available slot.
- Reject full storage without changing state.
- Reject zero-capacity storage without writing output.

### Implementation Status

Implemented in engine/trade.c and declared in include/trade.h.

Tests in tests/test_trade.c verify record contents, sequential
IDs, earlier-record preservation, the final available slot,
full storage and zero-capacity rejection.

All five test suites pass through make test.
Matching integration remains pending.

## 15. Match Orders with Trade Recording

### Objective

Match compatible limit orders while recording every execution
before changing order quantities.

### Inputs

- Pointer to the incoming order.
- Existing orders in arrival order and their count.
- Trade storage array and capacity.
- Pointers to the trade count and next trade ID.

Each order includes an instrument ID. Initially, the CLI
assigns one default instrument.

### Outputs

- MATCH_COMPLETE when matching ends normally.
- MATCH_TRADE_CAPACITY when a compatible execution cannot
  be recorded because trade storage is full.
- Stored trade records for completed executions.
- Updated quantities for recorded executions only.
- Updated trade count and next trade ID.

### Result Meaning

MATCH_COMPLETE means either:
- The incoming order is fully filled.
- No compatible active order remains.

It does not guarantee a full fill.
The caller checks the incoming remaining quantity.

MATCH_TRADE_CAPACITY means:
- A compatible order was found.
- The next execution could not be recorded.
- That execution changed neither order quantity.
- Earlier completed executions remain valid.

### Preconditions

- Orders contain valid sides, positive prices and instrument IDs,
  and non-negative remaining quantities.
- Counts and capacities describe valid array storage.
- Trade count is between zero and trade capacity.
- Counter pointers are valid.
- The incoming order is separate from existing-order storage.
- Next trade ID can be incremented without integer overflow.

### Algorithm

1. While incoming quantity is greater than zero:
   a. Find the best compatible active opposite-side order.
   b. Exclude orders belonging to a different instrument.
   c. Preserve arrival priority at equal prices.
   d. If no compatible order exists, return MATCH_COMPLETE.
   e. Set execution quantity to the smaller remaining quantity.
   f. Use the resting order's price as execution price.
   g. Determine buy and sell order IDs from their sides.
   h. Call record_trade with the execution details.
   i. If recording fails, return MATCH_TRADE_CAPACITY
      without applying this execution.
   j. Reduce incoming and resting quantities by the recorded quantity.
   k. Print the completed trade.
2. Return MATCH_COMPLETE.

### Caller Responsibilities

- main owns the trade array, trade count and next trade ID.
- add_order passes trade storage and counters to match_order.
- add_order reports a trade-capacity stop to the user.
- An accepted limit order retains its unfilled remainder.
- Existing order-capacity checks happen before matching.
- Trade history is retained when order records are later removed.

### Capacity Behaviour

- A full trade array does not itself imply a capacity stop.
- Return MATCH_TRADE_CAPACITY only when another compatible
  execution is needed but cannot be recorded.
- If the incoming order fills in the last available trade slot,
  return MATCH_COMPLETE.
- If no compatible orders exist, return MATCH_COMPLETE
  even when trade storage is full.

### Test Cases

- Record correct buy and sell IDs for both incoming sides.
- Record resting execution price, instrument and quantity.
- Assign sequential trade IDs across multiple matches.
- Preserve recorded execution order.
- Stop before execution when trade capacity is zero or full.
- Preserve earlier executions when capacity fills mid-match.
- Preserve quantities for an execution that cannot be recorded.
- Return MATCH_COMPLETE when the final available slot fills
  the incoming order.
- Return MATCH_COMPLETE when no match exists despite full trade storage.
- Leave a partially filled limit order's remainder available.
- Exclude orders belonging to another instrument.
- Keep existing matching regression checks passing.

### Implementation Status

Implemented in the matcher and connected through add_order
to trade storage owned by main.

Automated tests verify recorded execution fields and sequence,
capacity stops, preservation of completed trades, unchanged
quantities for blocked executions, instrument isolation and
storage of an accepted limit order's unfilled remainder.

All five test suites pass.
CLI trade-history display remains pending.

## 16. Display Trade History

### Objective 

Display recorded executions in their original execution order 
without modifying trae history.

### Inputs

- Trade storag array.
- Number of recorded trades

### Outputs

- An empty-history message when no trades are recorded.
- Otherside, display each trade's:
   - Trade ID.
   - Buy order ID.
   - Sell order ID.
   - Instrument ID.
   - Execution prcie formattee as dollars and cents.
   - Executed quantity.

### Preconditions

- Trade count is non-negative.
- The array contains valid records for the stated count.
- Recorded prices and quantites are positive.

### Algorithm

1. Display the trade-history heading.
2. If trade count is zero:
   a. Display "No trades recorded."
   b. Return to the caller
3. Visit records from index 0 through trade count minus 1.
4. Display each record's ID, execution price, and quantity.
5. Return to the caller.

### Behaviour

- Preserve excution order; do not sort records.
- Display copied execution details, not current order quantities.
- Do not change trade recor or counter.
- History remains availble after orders are filled or cancelled.
- Show numeric instrument ID until instrument names are introduced.
- Menu option 5 displays history.
- Move Exit to option 6 and accept menu choices from 1 to 6.
- History remains in memory only and is lost when program exits.

### Test Cases

- Empty history displays the empty-history message.
- A single trade displays every field correctly.
- Multiple trades appear in execution order.
- Prices such as 1005 cents display as $10.05.
- Repeated viewing leaves records unchanged.
- Cancellation does not alter previously recorded trades.
- Menu option 5 returns to the menu after display.
- Menu option 6 exits.
- Invalid menu choices are rejected.

### Implementation Status

Implemented in engine/trade.c and connected to menu option 5.
Empty and populated history, formatting, repeated viewing and
cancellation preservation were checked manually.
Automated assertions verify record preservation.

## 17. Reclaim Inactive Order Storage

### Objective 

Remove zero-quantity records from the logical order array
while preserving active orders and their arrival priority.

### Inputs

- Orders array in arrival order.
- Current stored order count.

### Outputs

- Active orders packed into the beginning of the same array.
- Return the number of active orders remaining.
- Preserve every active order field and relative arrival order.
- Leave order-ID counters and trade history unchanged.

### Preconditions

- Order count is non-negative and describes valid array storage.
- Remaining quantities are non-negative.
- No saved array index is treated as a permanent order identifier

### Algorithm

1. Set write_index to zero.
2. Visit each stored record using read_index.
3. Skip records whose remaining quantity is zero.
4. For each active record:
   a. If read_index differs from write_index, copy the complete
      order to orders[write_index].
   b. Increase write_index.
5. Return write_index as the new logical order count.

### Behaviour

- Do not sort active orders.
- Do not assign new order IDs or reuse old IDs.
- Do not modify trade history.
- Entries beyond the returned count are outside logical storage
  and must not be read as current orders.
- Clearing unused entries is not required.
- Rebuild collected index views after compaction.
- Repeated compaction produces the same active-order sequence.

### Integration

- add_order reclaims inactive storage before checking capacity.
- Store the returned count through the order_count pointer.
- If active storage remains full, reject before matching.
- Compaction may occur even if subsequent input is rejected
  or ends; active orders and ID counters remain unchanged.
- Display already rebuild index views on each invocation.

### Test Cases

- Empty storage returns zero without accessing records.
- Entirely inactive storage returns zero.
- Entirely active storage remains unchanged.
- Mixed storage retains only active records.
- Leading, middle and trailing inactive records.
- Every active field is preserved, including instrument ID.
- Equal-price orders retain arrival order.
- Repeated compaction is safe.
- Reclaimed slots accept later orders without reusing IDs.
- Trade history remains unchanged.
- Equal-price matching priority remains correct after compaction.

### Implementation Status

Implemented in compact_orders() and integrated into add_order()
before the storage-capacity check.

Automated tests cover empty, inactive, active and mixed storage,
field preservation, repeated compaction, slot reuse, unchanged
trade history and equal-price matching priority.

A manual CLI check confirmed that a cancelled order disappears
and a later order receives a new ID with the correct book summary.

Automated integration tests also verify repeated add, cancel,
fill and reclaim cycles while preserving order IDs and trade history.

## 18. Multiple Instrument Selection and Isolation

### Objective 

Support a fixed list of instruments while keeping their orders,
matching and market summaries separate

### Suported Instruments

| ID | Symbol | Name |
|---|---|---|
| 1 | APPL | Apple |
| 2 | MSFT | Microsoft |
| 3 | GOOGL | Alphabet |

App prices represented simulated USD values stored as integer cents.
Existing default-instrument order use ID 1: APPL.

### Inputs

- Selected instrument ID.
- Order side, price, and quantity.
- Existing orders and trade history.

### Outputs

- Orders and trades containing the selected instrument ID.
- An order book and market summary for the selected instrument.
- Instrument symbols displayed in order books and trade history.

### Selection and Validation

1. Show the supported instruments when adding an order or viewing a book.
2. Read the selection using the existing integer-input function.
3. Accept only supported instrument IDs.
4. Reject invalid input without creating an order or consuming an ID.
5. If input ends at the instrument prompt, exits cleanly.
6. Pass a valid selection to the relevant order or display function.

### Matching and Display Rules

- Match orders only when their instrument ID are equal.
- Apple best-price and arrival priority within each instrument.
- Collect and sort only the selected instrument's active orders.
- Calculate best bid, best ask and spread for that instrument only.
- Report unavailable prices when that instrument has no relevant orders.
- Keep trade history in execution order across all instruments.

### IDs and Storage

- Use one order-ID counter across all instruments.
- Use one trade-ID counter across all instruments.
- Cancel orders using their globally unique order ID.
- Share the existing order and trade storage capacities.
- Preserve instrument IDs during storage compaction.

### Test Cases

- Every supported ID maps to the correct symbol and name.
- Unsupported IDs are rejected.
- Compatible prices on different instruments never match.
- Each instrument has an independent book and market summary.
- Order and trade IDs remain unique across instruments.
- Invalid selections and end-of-input preserve relevant state.
- Existing single-instrument tests continue to pass.

### Implementation Status

Implemented instrument definitions, validation, symbol/name lookups
and CLI selection for order entry and book display.

Matching, active-order collection, best-price queries and spread
calculations keep instruments separate. Order-book headings and
trade history display instrument symbols.

Automated tests cover instrument mappings, unsupported IDs,
order-entry validation, collection filtering and price-query isolation.
Existing matching tests verify cross-instrument orders do not trade.

Manual CLI checks confirmed separate books and market summaries,
trade-history symbols, unique IDs across instruments, invalid
selection handling and clean exit at the order-entry instrument prompt.

## 19. Market Order

### Objective

Execute an incoming market order against the best available
limit orders for the selected instrument.

Cancel any unfilled remainder instead of storing it in the book.

### Order Types

- LIMIT: match only at prices compatible with the limit price.
- MARKET: match without a limit-price restriction.
- Existing restting orders remain limit orders.
- Market orders never become resting orders.

### Inputs

- Buy or sell side.
- Supported instrument ID.
- Positive quantity.
- Existing orders, trade storage and ID counters.
- No price is requested for a market order.

### Outputs

- Recorded executions at existing orders' prices.
- Updated remaining quantites on matched limit orders.
- A report of filled quantity and cancelled remainder.
- A capacity-stop message if trade storage blocks an execution,
- A unique order ID for each accepted market order.

### Matching Rules

- Match only active orders for the same instrument and opposite side.
- Incoming market buys select the lowest available sell price.
- Incoming market sells select the highest avaiable buy price.
- Equal prices use arrival priority.
- Trade quantity is the smaller remaining quantity.
- Execution price is the existing limit order's price.
- Record each trade before changing either order's quantity.

### Entry Algorithm

1. Validate the order side and instrument.
2. Read a positive quantity using existing integer-input function.
3. If input is invalid or ends, return without consuming an order ID.
4. Assign the next unused order ID.
5. Set the incoming order type to MARKET.
6. Set its unused price field to zero.
7. Match against compatible resting limit orders.
8. Calculate filled quantity from the requested and remaining quantities.
9. Report any trade-capacity stop.
10. Report filled quantity and cancel any remaining quantity.
11. Advance the order-ID counter once for the accepted order.
12. Do not append the market order to order storage.

### Capacity Rules

- A market order does not requir a free resting-order slot.
- It can execute even when all order-storage slots are occupied.
- Trade capacity must be checked before every execution.
- If trade storage fills, preserve completed executions.
- Cancel the remaining market quantity when matching stops.
- If no liquidity exists, accept the order and cancel its full quantity.
- If trade storage blocks all execution, accept the order and
  cancel its full quantity.

### Preservation Rules

- Keep order IDs unique across order types and instruments.
- Keep trade IDs unique across all executions.
- Preserve unrelated instruments and same-side orders.
- Keep existing limit-order matching and remainder behaviour unchanged.
- Never use a market order's zero price as an execution price.
- Filled resting records remain reclaimable through existing compaction.

### Test Cases

- Empty book and no opposite-side liquidity.
- Full fill and partial fill.
- Matching across multiple price levels.
- Equal-price arrival priority.
- Instrument isolation.
- Full order storage with available matching liquidity.
- Zero trade capacity and capacity reached during matching.
- Existing trade records preserved.
- Invalid quantity and end-of-input.
- Accepted market orders consume one order ID.
- Rejected input consumes no order ID.
- Market orders never appear in the resting book.
- Existing limit-order tests continue to pass.

### Implementation Status

Implemented ORDER_LIMT and ORDER_MARKET types, market-order
matching, separate market-order entry and CLI options.

Market orders match immediately at resting limit prices.
They never enter order storage; unfilled quantities are reported
and cancelled. Accepted market orders consume one order ID.

Automated tests cover market buys and sells, multiple price levels,
partial fillsm no eligible liquidity, instrument isolation,
equal-price priority and trade-capacity stops.

Entry tests verify execution with full order storage, cancelled
remainders, invalid quantities and end-of-input handling.

Manual CLI checks confirm full and partial fills, trade history,
instrument isolation, unavailable market summaries, invalid input
and clean exit at the market quantity prompt.

Existing limit-order tests continue to pass.

## 20. Generate Simulated Market Events

### Objective

Generate a repeatable sequence of valid simulated order events
and export them to CSV.

### Inputs

- Event count and random seed.
- Minimum and maximum prices in integer cents.
- Minimum and maximum quantities.
- Output CSV path.

### Outputs

A CSV file with these column:

event_id,instruent_id,side,order_type,price_cents,quantity

### Algorithm

1. Validate all configuration values before writing a file.
2. Create a dedicated random-number generator using the seed.
3. Create an empty event list.
4. For each event ID from 1 through the event count:
   a. Select a supported instrument.
   b. Select BUY or SELL.
   c. Select LIMIT with 80% probability, otherwise MARKET
   d. For LIMIT, generate a price within the inclusive price bounds.
   e. For MARKET, set the unused price field to zero.
   f. Generate quantity within the inclusive quantity bounds.
   g. Add the complete event to the list.
5. Open the output path for exclusion creation.
6. Write the CSV header and events in generation order.
7. Close the file and report the number of events written.
8. Report validation or file-writing errors clearly.

### Preservation Rules

- Do not overwrite an existing output file.
- Invalid configuration must not create an output file.
- Do not modify the global random-number generator,
- Preserve generated event order during export.
- DO not assign engine order IDs or trade IDs.

### Test Cases

- Correct event count and sequential event IDs.
- Supported instruments, sides and order types.
- Limit prices and quantities within inclusive bounds.
- Market price fields equal zero.
- Same configuration and seed produce identical events.
- Equal minimum and maximum bounds work.
- Invalid configuration is rejected.
- CSV headers and values match the generated events.
- Existing output files remain unchanged.

### Implementation Status

Implemented configuration validation, seeded event generation,
CSV export and command-line options.

All 18 Python tests pass, covering valid and invalid settings,
event values, repeatability, global random-state preservation,
CSV contents, overwrite protection and CLI behaviour.

make test runs the seven C suites and the Python simulator tests.
CSV replay through the C engine remains Phase 4B work.

## 21. Submit an Order Without Interactive Input

### Objective

Submit an order using supplied values so the CLI and CSV replay
can share validation, matchingand storage logic.

### Inputs

- Order side, type and instrument ID.
- Price in integer cents and requested quantity.
- Order storage, capacity, count and next order ID.
- Trade storage, capacity, count and next trade ID.

### Output

A SubmitResult containing:

- Acceptance or rejection status.
- Assigned order ID, or zero when rejected,.
- Requested, filled, resting and cancelled quantites.
- Whether trade capacity blocked an execution.

### Algorithm

1. Initialise the result fields to zero and status to SUBMIT_INVALID.
2. Validate side, type, instrument, quantity and price:
   - Side must be BUY or SELL.
   - Type must be ORDER_LIMIT or ORDER_MARKET.
   - Instrument must be supported.
   - Quantity msut be positive.
   - LIMIT price must be positive.
   - MARKET price must be zero.
3. If validation fails, return without changing engine state.
4. Store the valid requested quantity in the result.
5. For a limit order:
   a. Compact inactive order records.
   b. If order storage is full, return SUBMIT_ORDER_CAPACITY.
      Do not match or consume an order ID.
6. Construct the incoming order using the next available order ID.
7. Call the existing matcher.
8. Calculate filled quantity from requested minus remaining quantity.
9. Record whether matching stopped because trade storage was full.
10. For a limit order, append the order with its remaining quantity
    and update the storage order count.
11. For a market order, report the remaining quantity as cancelled
    do not append the order.
12. Advance the order-ID counter once.
13. Return SUBMIT_ACCEPTED and the assigned order ID.

### Preservation Rules

- Invalid input changes no orders, trades or counters.
- Full active order storage rejects limit orders before matching.
- Compaction may remove inactive records during a capacity check.
- Market submission does not require a free order-storage slot.
- Record executions before changing quantities.
- Preserve completed trades after a capacity stop.
- Accepted quantities satisfy:
  requested = filled + resting + cancelled.
- Rejected orders have assigned order ID zero.
- The function does not read keyboard input.
- Existing matcher trade messages remain for now; callers handle
  acceptance, rejection and quantity-summary messages.

### Implementation Status

Implemented submit_order() and structured submission results.
Both interactive entry functions now use shared submission.

Tests cover resting limit orders, partial fills, market remainder
cancellation, invalid-state preservation, slot reclamation and
trade-capacity stops.

All eight C suites and 18 Python tests pass.
A manual CLI check confirmed matching, market cancellation,
empty-book display, trade history and clean exit.

## 22. Parse One Replay Event

### Objective

Convert one CSV data row into a validated event without
submitting an order or changing engine state.

### Inputs

- A null-terminated CSV data row with its line ending removed.
- The expected sequential event ID.
- An output event structure.
- An error-message buffer and its capacity.

### Outputs

- Return success and write the validated event.
- On failure, provide a descriptive error and preserve the output event.

### Validation Rules

- Require exactly six non-empty fields:
  event_id,instrument_id,side,order_type,price_cents,quantity
- Accept decimal digits only in numeric fields.
- Reject signs, whitespace, quotes and embedded newlines.
- Require numeric values within 0 to 2147483647.
- Require the expected event ID and a supported instrument.
- Accept only uppercase BUY or SELL and LIMIT or MARKET.
- Require positive quantity.
- Require positive LIMIT price and zero MARKET price.
- Limit row content to 255 characters, excluding the line ending.
- The file reader validates the header separately.

### Algorithm

1. Reject an empty or oversized row.
2. Copy the row into a bounded working buffer.
3. Split into exactly six fields, preserving empty fields.
4. Validate numeric syntax, ranges and order values.
5. Build a temporary event.
6. Copy it to the output only after all checks pass.
7. Return success or a descriptive failure.

### Preservation Rules

- Do not read keyboard input or submit orders.
- Do not assign engine order IDs or trade IDs.
- Invalid rows must not partially update the output event.

### Implementation Status

Implemented and tested single-row parsing.

Tests cover valid limit and market events, invalid fields,
output preservation, numeric boundaries and the row-length limit.

The parser tests are included in make test.
Complete-file loading and replay execution remain pending.

## 23. Load and Validate a Complete Replay File

### Objective

Load all CSV events into memory and validate the complete file
before allowing order execution.

### Inputs

- Input CSV path.
- Output event collection.
- Error-message buffer and its capacity.

### Outputs

- Success with an allocated array of validated events and its count.
- Failure with a descriptive error, including the line number
  when applicable.
- Preserve the caller's output collection on failure.

### Validation Rules

- Require the exact documented CSV header.
- Require between 1 and 10000 events.
- Accept LF and CRLF line endings.
- Accept a final row without a newline.
- Reject standalone carriage returns and oversized lines.
- Validate each data row using parse_replay_event().
- Require consecutive event IDs starting at 1.
- Reject blank data rows.
- Detect file-open and read failures.

### Algorithm

1. Open the input file.
2. Read and validate the header.
3. Allocate temporary storage for up to 10000 events.
4. Read each data row:
   a. Check the line length and remove its line ending.
   b. Reject additional rows after the event limit.
   c. Parse using the next expected event ID.
   d. Store the validated event in temporary storage.
5. Check for read failures.
6. Reject a file containing no events.
7. Close the file.
8. On success, publish the event array and count.
9. On failure, close the file and free temporary storage.

### Ownership and Preservation

- Loading must not submit orders or modify engine state.
- Publish the output collection only after complete validation.
- The caller must free a successfully loaded event array.
- Failed loading must not leak allocated memory.
- Error messages must fit the supplied buffer.

### Implementation Status

Implemented complete-file loading with temporary event storage.
Events are published only after the whole file passes validation.

Tests cover valid files, invalid later rows, header errors,
empty files, line endings, null bytes, oversized rows,
the 10000-event limit, ownership protection and missing files.

All nine C suites and 18 Python tests pass.
Replay tests also passed with AddressSanitizer and
UndefinedBehaviorSanitizer enabled, with no reported errors.

Replay execution remains pending.

## 24. Execute Validated Replay Events

### Objective

Submit a fully validated event list in file order and report
individual outcomes and replay totals.

### Inputs

- Validated event list.
- Order and trade storage, capacities, counts and ID counters.

### Output

A ReplaySummary containing processed, accepted and rejected events,
recorded trades and trade-capacity stops.

### Algorithm

1. Initialise all summary counters to zero.
2. Remember the starting trade count.
3. For each event in file order:
   a. Call submit_order() with the event's values.
   b. Increment processed_events.
   c. Count the event as accepted or rejected.
   d. Count trade_capacity_stop when reported.
   e. Report the event ID, assigned order ID and quantity outcome.
   f. Continue after capacity rejection or matching stops.
4. Set recorded_trades to final trade count minus starting trade count.
5. Return the summary.

### Rules

- Only execute lists that passed complete-file validation.
- Preserve event order.
- Keep event IDs separate from order and trade IDs.
- Do not modify or free the input event list.
- Use existing submission behaviour for storage and matching.
- processed_events equals accepted_events plus rejected_events.

### Implementation Status

Implemented replay execution, per-event reporting and summary totals.
Added the --replay command-line mode while preserving interactive mode.

C tests cover successful execution, continued processing after
order-storage rejection and trade-capacity stops.

Manual CLI checks confirmed successful replay with exit code 0,
invalid-file rejection with no executions and exit code 1,
and normal interactive startup.

Seven automated replay CLI tests now verify successful execution,
invalid-file rejection, both capacity exit-code paths,
repeatability, Python-generated input and instrument isolation.

The complete test command runs nine C suites and 25 Python tests.