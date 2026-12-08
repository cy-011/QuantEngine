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

Phase 1 is in progress.

Some basic Phase 2 and Phase 3 functionality was implemented
early. Keep this working code while completing the missing
Phase 1 foundations.

Completed checkboxes refer to implemented functionality.
Manual checks and automated tests are tracked separately.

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
- [ ] Complete normal, invalid and boundary checks.
- [ ] Update algorithms using the required documentation format.
- [ ] Review README and development log against the final roadmap.
- [ ] Complete the Phase 1 review and create tag v0.1.0.

## Phase 2 — Order Book

Target: v0.2.0
Period: December 2026 to January 2027
Language: C

### Objective

Organise active buy and sell orders and expose market prices.

### Progress

- [x] Store orders with side, price and remaining quantity.
- [x] Display active orders and hide filled orders.
- [x] Display a message when no active orders remain.
- [ ] Implement order book functions in engine/order_book.c.
- [ ] Add include/order_book.h.
- [ ] Organise buy and sell orders separately.
- [ ] Order buys by highest price first.
- [ ] Order sells by lowest price first.
- [ ] Preserve arrival priority at equal prices.
- [ ] Display best bid and best ask.
- [ ] Calculate and display the bid-ask spread.
- [ ] Test remaining quantity management.
- [ ] Add automated tests in tests/test_order_book.c.
- [ ] Update documentation and create tag v0.2.0.

### Implementation Note

The current matching function selects orders using price-time
priority, but the stored array and display remain in arrival
order. A fully organised order book is not yet implemented.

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