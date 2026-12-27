# Stock Liquidation Optimization

An **Almgren–Chriss optimal execution model** with two extensions beyond the
classic closed-form setup:

1. **Intraday U-shaped volume conditioning** — liquidity is time-varying across
   the trading day (high at the open and close, low midday). Impact is
   normalized by this profile, so the schedule endogenously tilts toward
   high-volume periods.
2. **Non-linear square-root temporary impact** — replaces the classic linear
   impact term with the empirically supported "square-root law." This breaks the
   analytic solution and is solved by **dynamic programming (DP)**.

The goal: liquidate a position of `X` shares over a fixed horizon `T` while
trading off **expected execution cost** against the **risk (variance)** of that
cost.

---

## The problem in one paragraph

Selling a large block moves the price against you. Sell fast and you pay heavy
market impact; sell slowly and you're exposed to price risk over the horizon.
Almgren–Chriss frames this as minimizing

```
E[cost] + λ · Var[cost]
```

where `λ ≥ 0` is your risk aversion. The output is an **execution schedule**:
how many shares to trade in each time bin.

---

## What's different here

| Feature              | Classic Almgren–Chriss | This project                          |
| -------------------- | ---------------------- | ------------------------------------- |
| Temporary impact     | Linear in trade rate   | **Square-root** in trade rate         |
| Permanent impact     | Linear                 | Linear (kept linear on purpose*)      |
| Intraday liquidity   | Constant               | **U-shaped** volume profile `V(t)`    |
| Solution method      | Closed form (sinh)     | **Dynamic programming** (backward)    |

\* Non-linear *permanent* impact admits price manipulation / dynamic arbitrage
(Gatheral, 2010), so the non-linearity lives only in the *temporary* term.

---

## Model sketch

- **Price process:** the unaffected mid follows **arithmetic Brownian motion**
  (AC convention — price moves are additive, not multiplicative):
  `S_{k+1} = S_k + σ_k √τ · ξ_k`. So `σ` is in **dollars per day, not percent**
  (e.g. `σ = 0.2` means a ~$0.20 daily standard deviation, *not* 20%). Prices
  can in principle go negative; that's an accepted feature of the linear model,
  not a bug.
- **State:** shares remaining `x` at time step `k`.
- **Action:** shares to trade `n_k` in bin `k`.
- **Temporary cost** for trading `n_k` over bin length `τ`:
  `η · σ_k · (v_k / V_k)^{1/2} · n_k`, where `v_k = n_k / τ` is the trade rate
  and `V_k` is the U-shaped volume available in bin `k`.
- **Permanent impact:** linear, `γ · n_k`, moves the reference price for all
  future trades.
- **Risk term:** `λ · σ² · Σ τ · x_k²` (variance of remaining holdings).
- **Bellman recursion:** minimize immediate cost + risk + value-to-go, with the
  terminal constraint that inventory reaches zero by `T`.

Full derivation and every symbol is explained in
[CONCEPTS.md](CONCEPTS.md).

---

## Planned deliverables

- [ ] DP solver for the extended model (C++)
- [ ] Parametric synthetic market (U-shaped volume, arithmetic-BM mid-price)
- [ ] Baselines: closed-form linear AC, TWAP, VWAP
- [ ] Sanity check: DP recovers linear AC when impact is linear + volume is flat
- [ ] C++ engine writes results to CSV; thin Python/matplotlib layer for plots
- [ ] Schedule-comparison plot (linear AC vs DP vs TWAP/VWAP)
- [ ] Cost/risk **efficient frontier** swept across `λ`

---

## Project layout

```
market.cpp      synthetic market: U-shaped volume, price path
impact.cpp      temporary (square-root) + permanent (linear) impact
baselines.cpp   TWAP, VWAP, closed-form linear Almgren-Chriss
solver.cpp      dynamic programming optimizer
main.cpp        parameters, comparison table, writes schedules.csv
plot.py         plots schedules.csv with matplotlib
```

---

## Getting started

Needs a C++17 compiler and Python with matplotlib.

Set up Python once:

```bash
python3 -m venv .venv && .venv/bin/python -m pip install matplotlib
```

Then build, run and plot:

```bash
clang++ -std=c++17 -O2 main.cpp -o sim && ./sim && .venv/bin/python plot.py
```

---

## References

- Almgren, R. & Chriss, N. (2000). *Optimal Execution of Portfolio Transactions.*
- Almgren, R., Thum, C., Hauptmann, E., Li, H. (2005). *Direct Estimation of
  Equity Market Impact.* (the square-root law)
- Gatheral, J. (2010). *No-Dynamic-Arbitrage and Market Impact.*
- Bertsimas, D. & Lo, A. (1998). *Optimal Control of Execution Costs.*
