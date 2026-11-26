Risk Management System


Implement real-time risk management for multi-strategy trading.

Checks: Position limits, concentration risk, Greeks limits (options), notional limits, correlation risk, liquidity risk.

For each trade: check against current portfolio, return approved/rejected with violations, process in <10µs.

Handle: 100K+ positions, real-time updates, partial fills, market data delays.

# Design and Clarify
Initial consideration: what are the axes that we classify risk checks into?

## What are the aggregates grouped by?
Per-symbol: position limit
Per-underlying: greeks
Per-strategy:
Per-desk: everything

## How does aggregate change with a new value?
Linear: position, notional, greeks
By Ratio: portfolio proportion
Quadratic: correlation risk
Other: do case by case

## Coefficients from the market
We need data from market to calculate items like notional, greeks
If expensive to compute we must accept they can be slightly incorrect and try to cache


# Solve
Start single-threaded, in-process

Ensure we count both filled and open state

Snapshot price / greek data from another thread to not conflict with ongoing market data

Decide whether to have centralized risk process to handle multi-strategy costing shared memory IPC, or give each process a limit which will be conservative total

Handle restart and reconciliation
