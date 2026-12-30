# QuantEngine Development Log

## 6–7 December 2026 — Initial Implementation

### Current Phase

Phase 1 — CLI and Order Management.

Basic order book display and matching functionality from
Phases 2 and 3 were also implemented early.

### Objective

Establish the repository and build a working C program that
accepts simulated orders, displays them and performs basic
limit-order matching.

### Functionality Implemented

- Created the QuantEngine GitHub repository.
- Added the initial folders and documentation.
- Defined the Order structure and BUY/SELL enum.
- Created and displayed a fixed sample order.
- Replaced the sample with a repeating command-line menu.
- Added buy and sell order entry.
- Assigned unique order IDs within each program run.
- Stored orders in an array.
- Added basic input validation.
- Displayed active orders.
- Added an empty-book message.
- Implemented limit-order matching.
- Applied best-price selection and arrival priority.
- Supported full fills, partial fills and multiple matches.
- Printed trade details.
- Added and checked Makefile build commands.
- Added README, algorithm documentation and this log.

### Technical Concepts Applied

- Structs and enums.
- Arrays and array indexing.
- Loops and conditional statements.
- Switch statements and block scope.
- Pointers and updating data through function parameters.
- Header files and separate compilation.
- Integer cents for representing prices.
- Basic input handling with scanf and getchar.
- Git commits and pushing to GitHub.
- Makefile targets and dependencies.

### Problems Encountered

- An example GitHub URL was used before inserting the real URL.
- A local folder already existed when cloning was attempted.
- Files were initially created where folders were intended.
- Missing semicolons and misspelled identifiers caused errors.
- Missing or misplaced braces caused scope errors.
- Variables were declared more than once in a shared scope.
- Array indices were used outside their loop.
- Unsaved changes caused an older program version to run.
- Makefile was initially created inside docs.
- VS Code later showed crossed-out paths for open files.

### Solutions Implemented

- Used the actual GitHub repository URL.
- Preserved the existing folder before cloning again.
- Created the required folders and source files.
- Corrected syntax and identifier mistakes.
- Added separate braces around switch cases.
- Kept loop variables within their scope.
- Saved files before recompiling.
- Moved Makefile to the repository root.
- Reopened the project folder and checked Git status.
- Committed the development log and ignored .DS_Store.

### Tests Performed

Manual checks covered:

- Menu options and exit behaviour.
- Basic invalid menu input.
- Empty order display.
- Buy and sell order creation.
- Sequential order IDs.
- Rejection of zero and negative prices and quantities.
- Rejection of alphabetic price and quantity input.
- Rejected orders not consuming an ID.
- Display of multiple active orders.
- Partial and full fills.
- Incompatible prices producing no trade.
- Incoming buy and incoming sell matching.
- Best-price priority.
- Arrival priority at equal prices.
- Matching across multiple price levels.
- Same-side orders remaining unmatched.
- Empty display after all orders were filled.
- make clean, make and make run.

Automated tests have not yet been added.

### Outcome

The basic CLI and limit-order matching features passed the
manual checks performed.

The implementation is an early working prototype.
Phase 1 is not complete under the finalised roadmap because
cancellation and automated order management tests remain.

### Learning Notes

Topics practised include structs, enums, scope, arrays,
pointers, compilation and Git.

Add personal explanations here as understanding develops.

### Next Steps

- Review progress against the finalised roadmap.
- Strengthen numeric input validation.
- Extract reusable order management functions.
- Implement cancellation by order ID.
- Add automated order management tests.


## 7 December 2026 — Roadmap and Source Review

### Current Phase

Phase 1 — CLI and Order Management.

### Objective

Compare the existing implementation with the finalised
project criteria and identify the next incomplete work.

### Functionality Implemented

No new runtime functionality was added during the review.

The uploaded source and documentation were reviewed alongside
commit screenshots and previous manual test results.

### Technical Concepts Applied

- Source code review.
- Requirements tracking.
- Separating implemented features from planned features.
- Distinguishing manual checks from automated tests.

### Problems Encountered

- Earlier documentation grouped matching into Phase 1.
- The finalised roadmap assigns matching to Phase 3.
- Cancellation and automated tests remain incomplete.
- Each order entry case assigns new_order to the array twice.
- Numeric input handling can accept partial numeric input.
- Filled orders continue to consume storage.

### Solutions Identified

- Use the finalised roadmap as the master plan.
- Record matching as early Phase 3 progress.
- Keep existing working code.
- Remove the redundant assignment before match_order.
- Improve numeric validation before adding more input flows.
- Complete the missing Phase 1 requirements progressively.

These code changes have been identified but are not yet
recorded as implemented.

### Tests Performed

This was a source and documentation review.
The reviewer did not rerun or compile the uploaded files.

Previous manual test results were considered separately.

### Outcome

The next work is clearly identified.

The uploaded matching implementation is consistent with the
price-time matching rules for the manually checked scenarios.
Automated testing and remaining requirements are still needed.

### Next Steps

1. Save the updated project plan and development log.
2. Align algorithm documentation with the required format.
3. Review README wording against the roadmap.
4. Commit and push the documentation changes.
5. Remove the redundant order assignments.
6. Strengthen numeric input validation.

## 7 December 2026 — Strict Integer Input Validation

### Current Phase
Phase 1 — CLI and Order Management.

### Objective
Read complete integers safely for menu choices,
prices and quantities.

### Functionality Implemented
- Added read_int() in engine/input.c.
- Added InputResult and the function declaration in include/input.h.
- Replaced scanf for menu, price and quantity input.
- Updated Makefile sources and header dependencies.

### Technical Concepts Applied
- fgets to read a line.
- strtol to convert text into a long integer.
- errno and ERANGE to detect conversion overflow.
- Pointers to return validated values.
- Enums to represent input results.
- Integer limits and whitespace handling.
- fflush to display prompts immediately.

### Problems Encountered
- Unsaved changes caused the previous input behaviour to run.
- A missing fgets call left the buffer uninitialised,
  causing valid choices to be rejected.

### Solutions Implemented
- Saved files before rebuilding.
- Added fgets before inspecting and converting the buffer.

### Tests Performed
- Valid menu choices, prices and quantities.
- Alphabetic, mixed, decimal and blank input.
- Zero, negative and out-of-range values.
- Surrounding whitespace.
- Oversized numeric input.
- A 150-digit line followed by valid input.
- End of input at menu, price and quantity prompts.
- Buy/sell matching after the input changes.

### Outcome
The manual checks performed passed.
Automated input tests have not yet been added.

### Next Steps

Extract reusable order management functions into engine/order.c,
then implement cancellation and automated order management tests.

## 7 December 2026 — Shared Order Entry Refactor

### Current Phase
Phase 1 — CLI and Order Management.

### Objective
Replace duplicated buy and sell entry code with one
reusable add_order function.

### Functionality Implemented
- Added add_order in engine/order.c.
- Declared the function in include/order.h.
- Updated both menu cases to call the shared function.
- Updated the Makefile to compile order.c.
- Updated project documentation.

### Technical Concepts Applied
- Function parameters and return values.
- Pointers to update the count and next order ID.
- Dereferencing pointers.
- Separating code into source and header files.

### Problems Encountered
- Copied break statements were invalid outside a switch.
- Returning 0 for end of input reported INPUT_OK,
  causing the menu to appear again.

### Solutions Implemented
- Returned INPUT_INVALID for rejected input.
- Returned INPUT_END when input ended.
- Kept return 0 in main for successful program termination.

### Tests Performed
- Buy and sell order entry with sequential IDs.
- Rejection of negative price and quantity.
- A sell order matched against an existing buy.
- Clean end-of-input exits at menu, price and quantity prompts.

### Outcome
The checks performed passed.
Buy and sell entry now share one implementation.
Automated order management tests remain planned.

### Next Steps
Implement cancellation by order ID, then add automated
order management tests.

## 8 December 2026 - Cancellation by Order ID

### Objective
Allow users to cancel an order's remaining quantity by ID.

### Functionality Implemented
- Added cancel_order() and its header declaration.
- Added cancellation as menu option 4; moved exit to option 5.
- Cancellation sets the selected order's remaining quantity to zero.
- Preserved stored records, other orders and sequential IDs.
- Handled missing IDs, inactive orders and invalid input.

### Tests Performed
Manual checks passed for:
- Cancelling one order without changing another.
- Repeated cancellation of an inactive order.
- Cancelling an unknown ID.
- Rejecting alphabetic, zero and negative ID input.
- Sequential IDs after cancellation.
- Empty active-book display after cancellation.
- Cancelled buy orders not matching an incoming sell order.

Automated cancellation tests passed using make test:
- Successful cancellation preserves the order's ID, side and price.
- Other orders remain unchanged.
- Repeated cancellation returns 0.
- An unknown ID returns 0 without changing quantities.
- An empty book returns 0 without changing stored orders.

### Outcome
The cancellation scenarios checked manually passed.
Automated cancellation tests pass.
Automated order-entry tests and the final Phase 1 review remain pending.

### Next Steps
Update algorithm documentation and README, then add automated
order management tests before the final Phase 1 review.

## 8 December 2026 — Automated Order-Entry Tests

### Objective
Test order entry using repeatable input and C assertions.

### Functionality Implemented
- Added tests/test_order_entry.c.
- Added tests/input/valid_buy.txt as scripted input.
- Updated make test to run cancellation and order-entry tests.
- Updated make clean and ignored the order-entry executable.

### Tests Performed
Automated checks passed for:
- Valid buy and sell orders.
- Sequential IDs and correct stored fields.
- Zero price and zero quantity rejection.
- Rejected orders preserving the count and next ID.
- Full storage preserving the existing order and counters.
- End of input at price and quantity prompts.
- Existing order quantities remaining unchanged.

Clean rebuild verification passed:
- make clean
- make
- make test

### Outcome
Both test programs passed after a clean rebuild.
The CLI also compiled without warnings.

### Next Steps
Review remaining Phase 1 requirements and test coverage
before creating the v0.1.0 release tag.

## 9 December 2026 — Phase 1 Review and Additional Tests

### Objective
Review Phase 1 and strengthen invalid-input and boundary coverage.

### Changes
- Added a valid order after rejected input to verify ID continuity.
- Added cancellation checks for an order with remaining quantity.
- Added negative price and quantity tests.
- Added alphabetic, mixed, decimal and out-of-range price tests.
- Added valid minimum and maximum price and quantity tests.
- Corrected outdated README and algorithm documentation.
- Removed a duplicate project-plan heading.

### Tests Performed
Both automated suites passed with make test.
Rejected input preserved the checked order state and counters.
The next accepted order received ID 4.
Boundary orders accepted values of 1 and INT_MAX.

### Outcome
The Phase 1 review passed.
A clean build, both automated test suites and final manual
CLI checks passed. No compiler warnings were reported.

### Next Steps
Commit and push the reviewed changes, then create v0.1.0.

## 10 December 2026 — Price-Time Sorting

### Objective
Sort active order indices without moving original orders.

### Changes
- Added sort_order_indices using stable insertion sort.
- Sort buys highest price first and sells lowest price first.
- Preserve arrival priority by leaving equal-price entries
  in their original relative order.

### Tests Performed
- Buy and sell sorting.
- Equal-price arrival priority on both sides.
- Empty and single-entry lists.
- Already sorted and reverse-sorted lists.
- Original-order field preservation.
- All three test suites passed through make test.

### Outcome
Collection and sorting are implemented and tested.
The CLI display has not yet been integrated.

### Next Steps
Define and implement best bid, best ask and spread queries.

## 11 December 2026 — Best Prices and Spread

### Objective
Query best bid, best ask and spread from active orders.

### Changes
- Added get_best_price for highest buy and lowest sell prices.
- Added get_spread using best ask minus best bid.
- Return availability separately from the calculated value.
- Preserve output when a result is unavailable.
- Aligned the sorting loop with its documented starting position.

### Tests Performed
- Best bid and ask from unsorted orders.
- Exclusion of inactive orders.
- Empty, one-sided and entirely inactive books.
- Single active orders and boundary prices.
- Positive, zero, negative and boundary spreads.
- Queries after remaining quantities change.
- Original-order preservation.
- All three test suites passed through make test.

### Outcome
Best-price and spread queries are implemented and tested.
CLI integration remains pending.

### Next Steps
Organise existing tests into named functions before CLI integration.

## 11 December 2026 — Test Organisation

### Objective
Improve test readability without changing tested behaviour.

### Changes
- Grouped cancellation checks into named functions.
- Separated order-book collection, sorting and price-query groups.
- Named the order-entry scenario and extracted its capacity test.
- Preserved existing comments, assertions and execution order.

### Verification
All three test suites passed through make test.

### Next Steps
Integrate the organised order book and price summaries into the CLI.

## 11 December 2026 — Order Book CLI Integration

### Objective
Connect organised order-book display and market summaries
to menu option 3.

### Changes
- Added display_order_book.
- Added separate buy and sell workspaces in main.
- Replaced the old display with a call to the new function.
- Updated CLI build sources and header dependencies.
- Fixed a copied buy-index reference in the sell display.

### Verification
- Empty, entirely inactive, buy-only and sell-only displays.
- Sorted mixed-book display with equal-price arrival priority.
- Correct best bid, best ask and spread.
- Display updates after cancellation.
- Full and partial fills with correct remaining quantities.
- Clean build and all three automated test suites passed.
- Visual checks of $0.00 and -$0.05 spread formatting.
- Insufficient workspace reports an error without a partial book.
- Automated assertions confirm display preserves original orders.

### Next Steps
Update README and complete the Phase 2 review.

## 11 December 2026 — Final Phase 2 Review

### Objective
Review the organised order book against Phase 2 requirements.

### Verification
- Collection, sorting, price queries and display were reviewed.
- All three automated test suites passed.
- Clean CLI and test builds passed.
- Manual checks covered empty, inactive, one-sided and mixed books.
- Cancellation and fills updated the display and market summary.
- Incoming buys and sells preserved matching price-time priority.
- Zero and negative spread formatting was checked visually.
- Insufficient display workspace produced an error without a partial book.
- README and algorithm documentation were updated.

### Outcome
The Phase 2 review passed.
Display text and formatting checks remain visual;
automated assertions verify order preservation.

### Next Steps
Commit and push the reviewed changes, then create v0.2.0.

## 12 December 2026 — Existing Matching Tests

### Objective
Establish a tested baseline before extending the matching engine.

### Changes
- Added tests/test_matching.c with named test functions.
- Integrated matching tests into make test and make clean.
- Ignored the compiled matching-test executable.

### Verification
- Empty storage, same-side and inactive-order exclusion.
- Incompatible prices and exact-price compatibility.
- Full and partial fills for incoming buys and sells.
- Best-price and equal-price arrival priority.
- Multiple matches across orders and price levels.
- Quantity conservation and preserved order fields.
- Execution prices and multi-trade sequence checked visually.
- Clean build and all four test suites passed.

### Outcome
Existing limit-order matching has an automated regression baseline.
No matching algorithm changes were made.

### Next Steps
Design trade records, trade IDs and trade-capacity handling.

## 12 December 2026 — Standalone Trade Recorder

### Objective
Store execution records before integrating recording into matching.

### Changes
- Added Trade and record_trade.
- Added bounded array storage with sequential trade IDs.
- Preserve storage and counters when capacity is exhausted.
- Added named recorder tests and Makefile integration.

### Verification
- Correct fields and sequential IDs across two records.
- Earlier records preserved when appending.
- Final available slot accepted.
- Full and zero-capacity calls rejected without state changes.
- All five suites passed through make test.

### Next Steps
Add a default instrument ID to orders and integrate trade
recording and capacity-stop handling into the matcher.

## 12 December 2026 — Default Instrument Preparation

### Objective
Prepare orders and test fixtures for trade-recording integration.

### Changes
- Added instrument_id to Order.
- Added DEFAULT_INSTRUMENT_ID with value 1.
- Assign the default instrument during order entry.
- Updated explicit order fixtures and preservation assertions.
- Documented matching integration in algorithm section 15.

### Verification
All five test suites passed through make test.

### Outcome
Orders now carry an instrument ID.
Matching behaviour and the single-instrument CLI remain unchanged.
Trade recording is not yet connected to matching.

### Next Steps
Update the matching interface and callers to pass trade storage,
record executions and report trade-capacity stops.

## 13 December 2026 — Matching and Trade Recording Integration

### Objective
Record each execution before applying quantity changes.

### Changes
- Passed trade storage from main through add_order to the matcher.
- Added normal-completion and trade-capacity result values.
- Record executions before reducing order quantities.
- Exclude orders belonging to different instruments.
- Preserve accepted limit-order remainders after capacity stops.
- Updated callers, build dependencies and regression tests.

### Verification
- Execution fields, prices, IDs and multi-trade sequence.
- Zero trade capacity and capacity reached mid-match.
- Normal completion when the final slot fills an order.
- Normal completion without a match despite full trade storage.
- Different instruments remain unmatched.
- Entry stores the unfilled remainder after a capacity stop.
- All five test suites passed.

### Next Steps
Document, implement and verify the CLI trade-history view.

## 13 December 2026 - CLI Trade History

### Objective
Display recorded executions eithout modifying history.

### Changes
- Added display_trade_history.
- Added history as menu option 5 and moved Exit to option 6,
- Updated menu validation and messages.

### Verification
- Empty and populated history.
- Correct execution order, iDs, prices and quantities.
- Repeated viewing and cancellation preserve history.
- Automated assertions verify every trade field remains unchanged,
- Invalid menu choices and clean exit.
- All five test suites passed.
- Display text and formatting checked visually.

### Outcome
Phase 3 Milestone 2 is complete.

### Next Steps
Reclaim inactive order slots while preserving arrival priority.

## 13 December 202 - Reclaim Inactive Order Storage

### Objective

Reuse filled and cancelled order slots while preserving active
orders, arrival priority and trade history.

### Changes

- Added compact_orders() to pack active orders together.
- Integrated compaction before the order-entry capacity check.
- Preserved active order fields and original IDs.
- Kept order IDs increasing when storage slots are reused.
- Updated storage limitations in the documentation.

### Verification

- All automated suites passed through make test.
- Tested empty, inactive, active and mixed storage.
- Verified field preservation and repeated compaction.
- Verified slot reuse and unchanged trade history.
- Verified equal-price matching priority after compaction.
- Tested repeated add, cancel, fill and reclaim cycles.
- Manually checked cancellation followed by new order entry.

### Next Steps

Begin Phase 3 Milestone 4L multiple instruments.

## 14 December 2026 — Multiple Instruments

### Objective

Support multiple instruments while keeping matching,
order books and market summaries separate.

### Changes

- Defined AAPL, MSFT and GOOGL instrument IDs and names.
- Added instrument validation and symbol/name lookups.
- Added CLI instrument selection for order entry and book display.
- Filtered active-order collection and price queries by instrument.
- Added instrument labels to order books and trade history.
- Kept order and trade IDs unique across instruments.

### Verification

- All six automated test suites passed through make test.
- Tested instrument mappings and unsupported IDs.
- Tested invalid-instrument rejection before state changes.
- Verified collection and price-query isolation.
- Confirmed matching rejects cross-instrument trades.
- Manually checked separate books, market summaries and trade history.
- Checked invalid selections and clean exits at instrument prompts.

### Next Steps

Begin Phase 3 Milestone 5: market orders.

## 15 December 2026 - Market Orders

### Objective

Execute market orders immediately against available limit orders
without storing unfilled remainders.

### Changes

- added limit and market order types.
- Updated matching to ignore incoming market-order price restrictions.
- Preserve instrument isolation and price-time priority.
- Added market-order entry quantity validation.
- Reported requestedm filled and cancelled quantites.
- Added CLI market buy and sell options; exit is now option 8,
- Addex a seventh automated suite for market-order entry.

### Verification

- All seven automated suites passed through make test.
- Tested market buys and sells across multiple prices.
- Tested partial fills, no liquidity and instrument isolation.
- Tested equal-price priority and trade-capacity stops.
- Verified market entry with full resting-order storage.
- Verified invalid quantities and end-of-input handling.
- Manually checks fills, cancelled remainders and trade history.
- Confirmed mrket orders never appear in the resting book.
- Existing limit-order tests continued to pass.

### Next Steps

Complete Phase 3 Milesonte 6: integration and verification.
Then review documentation and preapre the v0.3.0 release.

## 15 December 2026 — Phase 3 Integration Verification

### Automated Checks

- Clean build and all seven test suites passed.
- Capacity tests verified limit rejection, slot reclamation,
  market entry with full order storage and safe trade-capacity stops.
- Assertions checked quantities, IDs, trade records and state preservation.

### Manual CLI Checks

- Combined limit entry, market execution, cancellation and compaction.
- Checked instrument-specific books and market summaries.
- Confirmed trade history survived cancellation and compaction.
- Confirmed rejected market quantity did not consume an order ID.
- Checked clean exits at market instrument and quantity prompts.
- Reviewed displayed messages and formatting visually.

### Next Steps

Complete the Phase 3 documentation and release review.

## 15 December 2026 — Phase 3 Release Review

### Review

- Reviewed Phase 3 requirements against implementation and tests.
- Updated README usage, examples, matching rules and test descriptions.
- Updated the architecture overview and program flow diagram.
- Clarified historical and current algorithm descriptions.
- Updated project status, limitations and remaining release steps.

### Verification

- Final source build passed without compiler warnings.
- All seven automated suites passed.
- Manual integration and clean-exit checks passed.
- Git whitespace checks passed.

### Release Status

The reviewed implementation is ready for the release commit.
The annotated v0.3.0 tag and remote verification remain pending.

## 15 December 2026 — v0.3.0 Released

- Created and pushed the annotated v0.3.0 tag.
- Verified the tag points to the reviewed release commit.
- Confirmed the remote tag and clean working tree.
- Phase 3 is complete.
- Next: Phase 4 requirements and design.

## Session 1 — Python Market Event Simulator

### Objective

Generate repeatable synthetic order events for later replay
through the C matching engine.

### Changes

- Added configuration validation and seeded event generation.
- Supported AAPL, MSFT and GOOGL, with limit and market events.
- Added CSV export that refuses to overwrite existing files.
- Added command-line options and readable error messages.
- Connected Python tests to the Makefile.
- Documented simulator usage and the CSV format.

### Verification

- All 18 Python tests passed.
- Existing seven C suites passed through make test.
- Checked CLI generation, invalid settings, missing output
  and overwrite protection manually.
- Confirmed repeated generation with the same seed.
- CSV contents and existing-file preservation are tested automatically.

### Next Steps

Define Phase 4B: replay generated events through the C engine.

## Session 2 - Shared Order Submission

### Changes

- Added structured order-submission results.
- Implemented submission without keyboard input.
- Connected limit and market CLI entry to share submisison.
- Added submission tests to make test.

### Verification

- All eight C suites and 18 Python tests passed.
- Git whitespace checks passed.
- Manual CLI matching, remainder and history checks passed.

### Next Steps

Design and implement CSV parsing and complete-file validation.

## Session 3 — Replay Row Parser Verification

### Changes

- Added valid and invalid CSV-row tests.
- Tested output preservation and numeric boundaries.
- Tested acceptance of 255-character rows and rejection of longer rows.
- Connected replay tests to make test and make clean.
- Corrected the CSV delimiter check.
- Split long Makefile rules across multiple lines.

### Verification

- Replay parser tests passed without compiler warnings.
- All nine C suites and 18 Python tests passed through make test.
- Git whitespace checks passed.

### Next Steps

Design complete-file loading and validation before order execution.

## Session 4 — Complete Replay File Loading

### Changes

- Implemented bounded line reading and complete-file validation.
- Published event storage only after successful validation.
- Added file fixtures and loader boundary tests.
- Tested cleanup and preservation of existing allocations.

### Verification

- All nine C suites and 18 Python tests passed.
- Replay tests passed with address and undefined-behaviour sanitizers.
- Tested LF, CRLF, missing final newline and malformed files.
- Verified the 10000-event limit and missing-file handling.

### Next Steps

Implement replay execution and result reporting using submit_order().

## Session 5 — Replay Execution and Integration Tests

### Changes

- Implemented ordered replay execution and summary reporting.
- Added --replay mode while preserving the interactive CLI.
- Added C tests for execution and capacity continuation.
- Added six Python replay CLI tests.
- Connected replay CLI tests to make test.
- Updated README usage and project-file descriptions.

### Verification

- All nine C suites and 24 Python tests passed.
- Verified exact trades, invalid-file rejection and exit codes.
- Tested order-storage rejection and trade-capacity stops.
- Confirmed repeatability and Python-generated CSV replay.
- Interactive startup and exit remained working.
- Git whitespace checks passed.

### Next Steps

Add the explicit multi-instrument replay test.
Finish the remaining documentation and Phase 4B review.

## Session 6 — Replay Instrument Isolation and Final Review

### Changes

- Added an explicit multi-instrument replay CLI test.
- Updated test counts, project status and build instructions.
- Reviewed Phase 4B completion evidence.

### Verification

- All nine C suites and 25 Python tests passed.
- MSFT market orders could not execute against AAPL liquidity.
- AAPL orders ignored cheaper MSFT liquidity.
- Existing replay and simulator checks continued to pass.

### Next Steps

Commit and push the Phase 4B integration checkpoint.
Review the remaining Phase 4 scope before planning its release.

## Session 7 — v0.4.0 Release Preparation

### Scope

- Release market simulation and Python–C replay integration as v0.4.0.
- Defer selective C++ integration to a separately scoped milestone.

### Verification

- Final clean build passed.
- All nine C suites and 25 Python tests passed.
- Git whitespace checks passed.

### Release Status

Created and pushed annotated tag v0.4.0.
Verified it points to reviewed release commit e18554f.
Phase 4 is complete.