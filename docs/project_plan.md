# QuantEngine Project Plan

## Project Objective

Build a simulation-only trading engine and progressively expand
it into a quantitative trading research platform.

All trading activity is simulated. The project will not execute
real-money trades or connect to brokerage accounts.

## Development Approach

- Use one QuantEngine repository throughout the project.
- Develop one manageable feature at a time.
- Define requirements and algorithms before implementation.
- Test normal, invalid and boundary cases.
- Update documentation and the development log.
- Commit and push each meaningful completed step.
- Prioritise correctness before performance optimisation.
- Keep university coursework and examinations the priority.

## Current Status

Phases 1 and 2 are complete, with release tags v0.1.0 and v0.2.0.

The engine supports order entry, cancellation, price-time matching,
organised order-book display, best bid, best ask and spread.

Phase 3 — Trade Matching Engine is next. Basic matching is already
implemented; the remaining Phase 3 requirements are listed below.

## Phase 1 — CLI and Order Management

Target: v0.1.0
Period: December 2026
Language: C

### Objective

Allow users to create, display and cancel simulated orders
through a command-line interface.

### Progress

- [x] Create the GitHub repository.
- [x] Define the Order structure and BUY/SELL enum.
- [x] Implement a repeating command-line menu.
- [x] Accept buy orders.
- [x] Accept sell orders.
- [x] Assign unique order IDs within a program run.
- [x] Store orders in memory using an array.
- [x] Display active orders.
- [x] Reject non-positive prices and quantities.
- [x] Handle basic non-numeric input and end of input.
- [x] Add a working Makefile.
- [x] Document build and run commands.
- [x] Reject mixed input such as 10abc and 10.5.
- [x] Reject numeric input outside the supported integer range.
- [x] Extract order management functions into engine/order.c.
- [x] Implement cancellation by order ID.
- [x] Add automated order management tests in tests/test_order.c.
- [x] Add automated order-entry tests in tests/test_order_entry.c.
- [x] Complete normal, invalid and boundary checks.
- [x] Update algorithms using the required documentation format.
- [x] Review README and development log against the final roadmap.
- [x] Complete the Phase 1 review.
- [2] Create tag v0.1.0.

## Phase 2 — Order Book

Target: v0.2.0
Period: December 2026 to January 2027
Language: C

### Objective

Organise active buy and sell orders by price-time priority,
display both sides clearly, and show best bid, best ask
and bid-ask spread.

### Existing Functionality

- [x] Store orders with side, price and remaining quantity.
- [x] Display active orders and hide filled or cancelled orders.
- [x] Display a message when no active orders remain.

The current array and display preserve arrival order.
The matching engine already selects orders by price-time priority.
Sorted order-book views and best-price queries remain to be added.

### Required Behaviour

- Include only orders with remaining quantity greater than zero.
- Display buys from highest price to lowest price.
- Display sells from lowest price to highest price.
- Preserve arrival priority when prices are equal.
- Show best bid: the highest active buy price.
- Show best ask: the lowest active sell price.
- Calculate spread as best ask minus best bid, in cents.
- Report unavailable prices when either side is empty.
- Preserve working order entry, cancellation and matching.

### Design Approach

Keep the original orders array in arrival order.

Build separate lists of active buy and sell array indices.
Sort these index lists for display and price queries.

Do not sort the original array in place. The current matching
engine relies on its arrival order to break equal-price ties.

Rebuild the index lists when needed so fills, new orders
and cancellations are reflected.

Define and check index-list capacity before writing entries.

### Files and Responsibilities

| File | Responsibility |
|---|---|
| include/order_book.h | Order-book types and function declarations |
| engine/order_book.c | Active-order collection, sorting, price queries and display |
| engine/main.c | Connect the CLI to order-book functions |
| tests/test_order_book.c | Automated order-book tests |
| Makefile | Compile new sources and run all test programs |
| .gitignore | Ignore the compiled order-book test executable |
| README.md | Update features, examples, file descriptions and diagram |
| docs/algorithm.md | Document inputs, outputs, algorithms and test cases |
| docs/dev_log.md | Record decisions, changes and verified results |
| docs/project_plan.md | Track Phase 2 progress |

Create files only when their implementation step begins.

### Step 1 — Requirements and Algorithms

- [x] Define function responsibilities, inputs and outputs.
- [x] Define index-list storage and capacity.
- [x] Define behaviour for insufficient output capacity.
- [x] Write the active-order collection algorithm.
- [x] Write buy and sell sorting algorithms.
- [x] Define equal-price arrival priority.
- [x] Define best bid, best ask and spread queries.
- [x] Define unavailable results when either side is missing.
- [x] Document algorithms before implementation.

### Step 2 — Collect Active Orders

- [x] Create include/order_book.h and engine/order_book.c.
- [x] Collect active buy indices separately from sell indices.
- [x] Exclude filled and cancelled orders.
- [x] Preserve the original orders array and quantities.
- [x] Respect output-array capacity.
- [x] Test empty, buy-only, sell-only and mixed books.
- [x] Test collection at capacity and insufficient capacity.

### Step 3 — Apply Price-Time Priority

- [x] Sort buy indices by descending price.
- [x] Sort sell indices by ascending price.
- [x] Preserve arrival order for equal prices.
- [x] Test one order and multiple unsorted orders.
- [x] Test equal-price ties on both sides.
- [x] Confirm original orders and quantities remain unchanged.

### Step 4 — Best Prices and Spread

- [x] Return the best bid when active buys exist.
- [x] Return the best ask when active sells exist.
- [x] Represent unavailable prices explicitly.
- [x] Calculate spread only when both sides exist.
- [x] Keep prices and spread in integer cents.
- [x] Test empty, one-sided and two-sided books.
- [x] Confirm queries reflect fills and cancellations.

### Step 5 — CLI Integration

- [x] Replace the existing book display with organised output.
- [x] Display separate BUY and SELL sections.
- [x] Display best bid, best ask and spread when available.
- [x] Display clear messages for missing sides.
- [x] Format prices consistently as dollars and cents.
- [x] Display each order's ID and remaining quantity.
- [x] Check output after order entry, fills and cancellation.

### Step 6 — Verification

- [x] Add automated tests in tests/test_order_book.c.
- [x] Include order-book tests in make test.
- [x] Keep cancellation and order-entry tests passing.
- [x] Verify partial fills retain the correct remaining quantity.
- [x] Verify filled and cancelled orders are excluded.
- [x] Recheck matching price-time priority after integration.
- [x] Recheck full fills, partial fills and multiple matches.
- [x] Run make clean, make and make test.
- [x] Complete manual CLI checks.
- [x] Record actual results and remaining limitations.

### Step 7 — Documentation and Release

- [x] Update README features, usage and examples.
- [x] Update file descriptions and the architecture diagram.
- [x] Update algorithm documentation.
- [x] Update the development log.
- [x] Review every Phase 2 requirement and checklist item.
- [x] Commit and push the completed implementation.
- [x] Create and push annotated tag v0.2.0 after checks pass.
- [x] Record completion of the release tag.

### Working Process

For each meaningful step:

1. Define the objective and requirements.
2. Explain inputs, outputs and data structures.
3. Write the algorithm or pseudocode.
4. Implement one manageable change.
5. Compile and test relevant normal, invalid and boundary cases.
6. Update documentation.
7. Commit and push the completed milestone.

### Completion Criteria

Phase 2 is complete when:

- Active buy and sell views follow price-time priority.
- Best bid, best ask and spread are correct.
- Empty and one-sided books are handled clearly.
- Quantities reflect fills and cancellations.
- Original storage order is preserved.
- Existing order-management and matching behaviour still works.
- Required automated and manual checks pass.
- Documentation matches the implementation.
- The completed version is tagged v0.2.0.

### Scope

Trade records, trade IDs, market orders, multiple instruments
and reclaiming stored order slots remain Phase 3 work.

Standalone input-validation tests remain tracked separately;
existing validation behaviour must continue to work.

## Phase 3 — Trade Matching Engine

Target: v0.3.0
Period: December 2026 to January 2027
Language: C

### Objective

Execute compatible simulated orders using price-time priority.

### Progress

- [x] Create matching_engine.c and matching_engine.h.
- [x] Automatically match compatible limit orders.
- [x] Skip orders on the same side.
- [x] Select the best compatible price.
- [x] Preserve arrival priority at equal prices.
- [x] Execute trades at the existing order's price.
- [x] Support full fills.
- [x] Support partial fills.
- [x] Match against multiple existing orders.
- [x] Update remaining quantities.
- [x] Print trade details.
- [x] Manually check the implemented matching scenarios.
- [ ] Assign unique trade IDs.
- [ ] Store transaction records.
- [ ] Add engine/trade.c and include/trade.h.
- [ ] Manage filled orders and reclaim storage appropriately.
- [ ] Support market orders.
- [ ] Support multiple financial instruments.
- [ ] Add automated tests in tests/test_matching.c.
- [ ] Update documentation and create tag v0.3.0.

## Remaining Roadmap

The finalised master roadmap defines the detailed requirements
for these later phases.

| Phase | Target | Main deliverable | Status |
|---|---|---|---|
| 4 | v0.4.0 | Market simulation and selective C++ integration | Planned |
| 5 | v0.5.0 | Database integration | Planned |
| 6 | v1.0.0 | Strategies, backtesting and functional simulator | Planned |
| 7 | v2.0.0 | Quantitative analytics, ML and basic dashboard | Planned |
| 8 | v3.0.0 | Big data, advanced dashboard and measured optimisation | Planned |
| 9 | v4.0.0 | Final portfolio release | Planned |

### Target Dates

- April 2027: Fully functional simulator.
- August 2027: Internship-ready research platform.
- May 2028: Final flagship portfolio release.

Dates are flexible around university commitments.

## Current Limitations

- Orders are lost when the program exits.
- Storage is limited to 100 accepted orders per run.
- Filled and cancelled orders still occupy array slots.
- Filled and cancelled orders have no separate explicit status.
- Trades are printed but not stored.
- Automated cancellation and order-entry tests are implemented;
  comprehensive input-validation and matching tests remain pending.
- The engine currently handles one implicit instrument.
- Only limit orders are supported.

## Next Steps

Complete these in sequence:

1. Review Phase 1 requirements against the current implementation.
2. Review remaining normal, invalid and boundary test coverage.
3. Resolve any issues identified during review.
4. Confirm README, algorithms and development log are current.
5. Create tag v0.1.0 when all Phase 1 requirements pass.

For every meaningful feature:
define objective, requirements, input, output and algorithm;
implement; test; document; commit; push.