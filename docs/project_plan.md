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

Phases 1–3 are released as v0.1.0, v0.2.0 and v0.3.0.

Phase 4 implementation and verification are complete.
The v0.4.0 release includes Python event generation,
CSV validation and replay through the C matching engine.

All nine C suites and 25 Python tests pass.
The reviewed release checkpoint is ready for tagging.

Selective C++ integration is deferred to a separately scoped milestone.

See [Project Plan](docs/project_plan.md) for progress and next steps.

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

Expand the existing matching engine with automated verification,
recorded executions, reusable order storage, multiple instruments
and market orders.

All activity remains simulated and stored in memory.

### Existing Functionality

- [x] Automatically match compatible limit orders.
- [x] Skip same-side and inactive orders.
- [x] Select the best compatible price.
- [x] Preserve arrival priority at equal prices.
- [x] Execute at the resting order's price.
- [x] Support full fills, partial fills and multiple matches.
- [x] Update remaining quantities and print trade details.
- [x] Manually check incoming buy and sell scenarios.

### Agreed Requirements

#### Matching

- Preserve existing price-time matching behaviour.
- Match only orders belonging to the same instrument.
- Reduce both participating quantities by the executed quantity.
- Exclude filled and cancelled orders.
- Never execute a trade that cannot be recorded.

#### Trade Records

Store one record per execution containing:

- Unique trade ID.
- Buy order ID.
- Sell order ID.
- Instrument ID.
- Execution price in integer cents.
- Executed quantity.

Trade IDs start at 1 and increase once per recorded execution.
IDs are never reused during a program run.

Trade history remains unchanged when order records are removed.
Provide a CLI option to display trades in execution order.

#### Capacity Handling

- Check trade capacity before each execution.
- Record the execution before changing order quantities.
- If trade storage is full, stop before another execution.
- Preserve trades already completed.
- Retain a limit order's unfilled remainder as an active order.
- Cancel a market order's unfilled remainder.
- Clearly report when matching stops because trade storage is full.

Before accepting a limit order:

1. Reclaim inactive order slots.
2. Confirm space exists for its possible remainder.
3. Reject the order before matching if no slot is available.

Rejected orders must not consume an order ID.
Accepted market orders receive unique order IDs even though
they do not rest in the book.

#### Order Storage

- Remove zero-quantity order records when reclaiming storage.
- Preserve the relative arrival order of remaining orders.
- Preserve order IDs and all active order fields.
- Never use array indices as permanent order identifiers.
- Rebuild display indices after storage changes.

#### Multiple Instruments

- Begin with a small fixed list of named instruments.
- Assign each instrument a stable ID.
- Let users select an instrument during order entry.
- Reject unsupported instrument selections.
- Match only within the selected instrument.
- Display the requested instrument's order book.
- Calculate best bid, best ask and spread per instrument.
- Include instrument identity in trade history.

#### Market Orders

- Support market buys and market sells.
- Require an instrument and a positive quantity.
- Do not request a limit price.
- Match immediately against available opposite-side limit orders.
- Apply best-price priority followed by arrival priority.
- Execute at the resting limit order's price.
- Cancel any unfilled remainder.
- Never store a market order as resting liquidity.
- Report executed and unfilled quantities clearly.

### Working Process

For each milestone:

1. Define its objective, inputs, outputs and behaviour.
2. Document the algorithm and test cases before implementation.
3. Implement one manageable change.
4. Run relevant tests and existing regression suites.
5. Record actual results and limitations.
6. Commit and push the completed milestone.

Create new files only when their milestone begins.

### Milestone 1 — Test Existing Limit-Order Matching

- [x] Review matching_engine.c and its current assumptions.
- [x] Document matching test cases.
- [x] Create tests/test_matching.c with named test functions.
- [x] Test incoming buys and incoming sells.
- [x] Test incompatible prices and same-side exclusion.
- [x] Test empty storage and inactive-order exclusion.
- [x] Test full fills and partial fills.
- [x] Test best-price selection on both sides.
- [x] Test arrival priority at equal prices.
- [x] Test matching against multiple orders and price levels.
- [x] Verify remaining quantities and quantity conservation.
- [x] Confirm unrelated order fields remain unchanged.
- [x] Add matching tests to make test and make clean.
- [x] Ignore the compiled test executable.
- [x] Keep all existing tests passing.

### Milestone 2 — Record Executed Trades

- [x] Define the Trade structure and recording interface.
- [x] Add include/trade.h and engine/trade.c.
- [x] Add instrument ID to orders, initially using one default instrument.
- [x] Retain existing single-instrument CLI behaviour for this milestone.
- [x] Add bounded in-memory trade storage.
- [x] Assign sequential trade IDs.
- [x] Record buy ID, sell ID, instrument, price and quantity.
- [x] Update matching interfaces and callers.
- [x] Check capacity before every execution.
- [x] Preserve completed trades when capacity is reached.
- [x] Expose matching completion or capacity-stop status to callers.
- [x] Preserve unfilled limit-order remainders.
- [x] Test trade contents, IDs and execution order.
- [x] Test zero trade capacity and capacity reached mid-match.
- [x] Verify quantities do not change for unrecorded executions.
- [x] Add a CLI trade-history view and empty-history message.
- [x] Update existing tests for the new interfaces.

### Milestone 3 — Reclaim Inactive Order Storage

- [x] Define the storage-compaction algorithm.
- [x] Remove filled and cancelled records while preserving arrival order.
- [x] Update stored order count.
- [x] Preserve active order IDs and fields.
- [x] Preserve trade history after compaction.
- [x] Reclaim storage before limit-order capacity checks.
- [x] Reject full-storage limit orders before matching.
- [x] Rebuild index views after storage changes.
- [x] Test empty, entirely inactive and mixed storage.
- [x] Test repeated add, cancel, fill and reclaim cycles.
- [x] Recheck equal-price matching priority after compaction.

### Milestone 4 — Support Multiple Instruments

- [x] Define the fixed instrument list and ID-to-name mapping.
- [x] Document instrument validation and selection.
- [x] Add CLI instrument selection for order entry and book display.
- [x] Filter matching by instrument.
- [x] Filter active-index collection and price queries by instrument.
- [x] Display instrument names in books and trade history.
- [x] Keep order and trade IDs unique across instruments.
- [x] Test cross-instrument orders never matching.
- [x] Test independent books and market summaries.
- [x] Test unsupported selections and input ending at new prompts.
- [x] Recheck single-instrument behaviour and existing tests.

### Milestone 5 — Support Market Orders

- [x] Define order types and market-order matching rules.
- [x] Add CLI market buy and market sell entry.
- [x] Assign IDs to accepted market orders.
- [x] Match without a limit-price restriction.
- [x] Apply instrument isolation and price-time priority.
- [x] Record every market-order execution.
- [x] Cancel unfilled remainders rather than storing them.
- [x] Report fills, unfilled quantity and capacity stops clearly.
- [x] Test empty liquidity and one-sided books.
- [x] Test full fills, partial fills and multiple price levels.
- [x] Test trade storage filling during a market order.
- [x] Confirm market orders never appear as resting orders.
- [x] Keep limit-order behaviour unchanged.

### Milestone 6 — Integration and Verification

- [x] Run all automated suites through make test.
- [x] Check order entry, cancellation and organised display.
- [x] Check per-instrument best bid, ask and spread.
- [x] Check trade history after fills, cancellation and compaction.
- [x] Verify limit and market order capacity behaviour.
- [x] Verify rejected input preserves relevant state.
- [x] Check clean exits at all new input prompts.
- [x] Run make clean, make and make test.
- [x] Complete manual CLI scenarios.
- [x] Record which checks are automated and which are visual.

### Milestone 7 — Documentation and Release

- [x] Update README features, commands, examples and file descriptions.
- [x] Update the simplified architecture overview.
- [x] Update algorithm documentation.
- [x] Update the development log and current limitations.
- [x] Review every Phase 3 requirement.
- [x] Commit and push the completed implementation.
- [x] Create and push annotated tag v0.3.0 after checks pass.
- [x] Record completion of the release tag.

### Completion Criteria

Phase 3 is complete when:

- Matching rules pass automated tests.
- Every execution has a unique ID and a stored trade record.
- Trade capacity is checked before execution.
- Inactive order storage can be reclaimed without losing priority.
- Instruments remain isolated during matching and queries.
- Market orders execute immediately and never rest in the book.
- CLI order books and trade history reflect the correct state.
- Existing Phase 1 and Phase 2 behaviour remains working.
- Documentation matches the implementation.
- Required checks pass and v0.3.0 is tagged.

### Scope

Database persistence, live market data, brokerage connections,
strategy execution and backtesting remain later-phase work.

Performance optimisation will follow measured needs.

## Phase 4A - Python Market Event Generation

### Objective

Generate repeatable simulated order events in python for later
replay through the C matching engine.

### Scope

- Use Python's standard library.
- Support AAPL, MSFT and GOOGL.
- Generate limit buys, limit sells, market buys and market sells.
- Configure event count and random seed.
- Keep prices and quantities within documented positive bounds.
- Store prcies as integer cents.
- Use zero as the unused price field for market events.
- Export events to CSV in generation order.
- Generate the same event from the same configuration and seed
  within the supported Python version.
- Keep event generation seperate from matching.

### Configuration

| Setting | Default | Allowed values |
|---|---:|---|
| Event count | 100 | Integer from 1 to 10000 |
| Random seed | 42 | Integer from 0 to 2147483647 |
| Minimum limit price | 900 | Integer from 1 to 2147483647 |
| Maximum limit price | 1100 | At least the minimum price; at most 2147483647 |
| Minimum quantity | 1 | Integer from 1 to 2147483647 |
| Maximum quantity | 10 | At least the minimum quantity; at most 2147483647 |

Prices use integer cents. These initial price bounds apply to
all instruments and represent synthetic test values.

The output CSV path must be supplied explicitly.

### Generation Rules

- Use a dedicated random-number generator initialized with the seed.
- Select each supported instrument with equal probability.
- Select BUY or SELL with equal probability.
- Generate LIMIT events with 80% probability and MARKET events
  with 20% probability.
- Select limit prices and quantities from inclusive integer ranges.
- Assign zero to market-event price fields.
- Number events sequentially from 1.
- Generate events without consulting the order book.

The configured event count does not guarantee that every instrument
or order type appears, or that any trades will occur.

### Validation Rules

- Validate all configuration before creating or changing an output file.
- Reject values outside the documented ranges.
- Reject minimum values greater than their corresponding maximum.
- Reject an output path that already exists to prevent accidental replacement.
- Report file-writing failures clearly.
- Generated events must fit the C engine's existing signed 32-bit
  integer input range.

### Capacity Expectations

The simulator may generate more events than the engine can accept.

The current engine has 100 resting-order slots and 1000 trade slots.
Phase 4B must report capacity rejections and stops explicitly.
Phase 4A does not increase these capacities.

### Event Format

CSV column:

event_id,instrument_id,side,order_type,price_cents,quantity

- event_id starts at 1 and increases in file order.
- Event IDs identify simulator events, not engine orders or trades.
- instrument_id uses the engine's existing instrument IDs.
- side is BUY or SELL.
- order_type is LIMIT or MARKET.
- LIMIT prices and all quantities must be positive.
- MARKET price_cents must be zero.

### Milestones

- [x] Define configuration defaults and validation rules.
- [x] Document the event-generation algorithm.
- [x] Implement generation and CSV export.
- [x] Test event validity, repeatability and invalid configuration.
- [x] Add a small example and usage instructions.
- [x] Review, commit and push the simulator checkpoint.

### Completion Criteria

A documented Python command produces a valid, repeatable CSV
event file, with automated tests passing.

### Next Stage

Phase 4B will add a machine-readable replay interface to the C
engine and connect the generated events to it.

Cancellation events, realistic market modelling and selective
C++ integration will be scoped separately.

## Phase 4B - Replay Events Through the C Engine

### Objective

Read generated CSV events and submit them to the C matching engine
without interactive input.

### Interface

- Keep the existing interactive CLI.
- Add a replay mode: .quantengine --replay events.csv
- Start each replay with empty order storage and trade history.
- Process validated events in file order.
- Use the existing matching rules, instruments and capacities.

### Input Format

Require this exact header:

event_id,instrument_id,side,order_type,price_cents,quantity

- Accept files containing 1 to 10000 events.
- Require event IDs to start at 1 and increase consecutively.
- Accept instrument IDs 1, 2 and 3.
- Accept uppercase BUY or SELL.
- Accept uppercase LIMIT or MARKET.
- Require positive limit prices and quantities within the
  supported signed 32-bit integer range.
- Require market price fields to be zero.
- Accept LF and CRLF line endings.
- Accept a final row without a newline.
- Reject blank rows, missing or extra fields and invalid values.

This initial reader supports the generator's simple CSV format.
Quotes fields, embeded commas and ebedded newlines are unsupported
and must be rejected clearly.

### Validation and Failure Behaviour
- Read and validate the complete file before executing any events.
- Reject an invalid file without submitting any orders.
- Report the line number and reason for invalid input.
- Reject files exceeding the event limit.
- Report file-access and read failures clearly.

### Shared Order Submission

- Seperate order submission from interactive input.
- Accept validated side, type, instrument, price and quantity.
- Use the same submission logic for CLI and replay orders.
- Return structured results for acceptance and capacity outcomes.
- Preserve existing limit-order and market-order behaviour.
- Keep the existing automated suites passing.

### IDs and Capacity

- Event IDs identify input rows.
- The engine assigns order IDs only to accepted orders.
- Trade IDs identify recorded executions.
- Reclaim inactive slots before limit-order capacity checks.
- Reject limit orders before matching if active storage is full.
- Allow market orders without a free resting-order slot.
- Preserve completed trades when trade storage fills.
- Retain limit remainders and cancel market remainders.
- Continue to later valid events after capacity rejection or stops.
- Do not silently discard events or increase storage capacities.

### Results

- Report each event ID and its acceptance or rejection.
- Report assigned order IDs for accepted events.
- Report filled, resting and cancelled quantities as applicable.
- Identify capacity rejections and matching stops.
- Print totals for processed, accepted and rejected events,
  recorded trades and capacity stops.

Exit codes:

- 0: Replay completed without capacity rejections or stops.
- 1: Input, file-access or validation failure.
- 2: Replay completed with capacity rejections or stops.

### Milestones

- [x] Document shared submission inputs, outputs and algorithms.
- [x] Implement and test submission without interactive input.
- [x] Adapt the existing CLI to shared submission.
- [x] Implement and test CSV parsing and complete-file validation.
- [x] Add replay mode and result reporting.
- [x] Test known scenarios with exact expected trades.
- [x] Test invalid files cause no executions.
- [x] Test capacities, IDs, instrument isolation and repeatability.
- [x] Replay a Python-generated file through the C engine.
- [x] Update documentation and record verification results.
- [x] Review, commit and push the integration checkpoint.

### Completion Criteria

A generated CSV can be replayed through the C engine with
repeatable results, clear failures and tested capacity behaviour.
The interactive CLI and existing tests continue to work.

## Phase 4 — v0.4.0 Release Scope

### Included

- Phase 4A: seeded Python event generation, configuration validation,
  CSV export and command-line options.
- Phase 4B: complete-file CSV validation, shared order submission,
  replay execution, per-event reports and summary totals.
- Explicit exit codes for success, invalid input and capacity outcomes.
- Automated Python-to-C integration and regression tests.
- Existing interactive CLI preserved.

### Deferred

Selective C++ integration will be designed as a separate future
milestone when a specific component benefits from it.
It is not required for v0.4.0.

### Release Checks

- [ ] Complete the final clean build and all tests.
- [ ] Update release status and documentation.
- [ ] Commit and push the reviewed release checkpoint.
- [ ] Create and push the annotated v0.4.0 tag.
- [ ] Verify the remote tag points to the reviewed commit.

## Remaining Roadmap

The finalised master roadmap defines the detailed requirements
for these later phases.

| Phase | Target | Main deliverable | Status |
|---|---|---|---|
| 4 | v0.4.0 | Market simulation and Python–C integration | Release preparation |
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

- Orders and trades are not persisted when the program exits.
- Order storage has 100 slots. Filled and cancelled records are
  reclaimed before each new order's capacity check.
- New limit orders are rejected if all 100 slots remain active.
- Filled and cancelled orders have no separate explicit status.
- Trade history is stored in memory and lost when the program exits.
- Trade storage is limited to 1000 executions per run.
- Only limit and market orders are supported.
- Market orders cancel any quantity that cannot execute immediately.
- Instruments are limited to a fixed list: AAPL, MSFT and GOOGL.
- All instrument prices use simulated USD values.
- Exhausted trade storage prevents further executions.
- Standalone input-validation tests remain pending.
- Display text and formatting are checked visually.
- No performance benchmarks have been measured.

## Next Steps

Phase 4A event generation and Phase 4B replay integration are implemented.

Complete the final documentation and integration checkpoint.
Then review the remaining Phase 4 scope and release criteria.

Selective C++ integration remains unscoped.
Do not create v0.4.0 until the Phase 4 release scope is agreed.

## Development Workflow

For each meaningful milestone:

1. Define requirements, inputs and outputs.
2. Document the algorithm and test cases.
3. Implement one manageable change.
4. Compile and run relevant checks.
5. Record actual results and remaining limitations.
6. Review changes, commit and push.