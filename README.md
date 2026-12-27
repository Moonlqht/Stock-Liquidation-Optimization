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
  `S_{k+1} = S_k + σ_k √τ · ξ_k`. Volatility follows the volume U-shape:
  `σ_k = σ · √(V_k / average bin volume)`. So `σ` is in **dollars per day, not percent**
  (e.g. `σ = 2` means a ~$2 daily standard deviation, *not* 200%). Prices
  can in principle go negative; that's an accepted feature of the linear model,
  not a bug.
- **State:** shares remaining `x` at time step `k`.
- **Action:** shares to trade `n_k` in bin `k`.
- **Temporary cost** for trading `n_k` in bin `k`:
  `η · σ · (n_k / V_k)^{1/2} · n_k`, where `V_k` is the market volume (in shares)
  in that bin, taken from the U-shape. This term uses the daily `σ`, not `σ_k`.
- **Permanent impact:** linear, `γ · n_k`, moves the reference price for all
  future trades. Its total, `(γ/2)X²`, is the same for every schedule, so the
  solver and the comparison table leave it out.
- **Risk term:** `λ · Σ σ_k² · τ · x_k²`, where `x_k` is the shares held at the
  *start* of bin `k`, before that bin's sale. This slightly overstates risk: the
  simulator sells at the price before the bin's move, so only the shares left
  after the sale are actually exposed.
- **Bellman recursion:** minimize immediate cost + risk + value-to-go, with the
  terminal constraint that inventory reaches zero by `T`.

Full derivation and every symbol is explained in
[CONCEPTS.md](CONCEPTS.md).

---

## Status

- [x] DP solver for the extended model (C++)
- [x] Parametric synthetic market (U-shaped volume, arithmetic-BM mid-price)
- [x] Baselines: closed-form linear AC, TWAP, VWAP
- [ ] Sanity check: DP recovers linear AC when impact is linear + volume is flat
- [x] C++ engine writes results to CSV; thin Python/matplotlib layer for plots
- [x] Schedule-comparison plot (linear AC vs DP vs TWAP/VWAP)
- [x] Strategy comparison across 300 random markets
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
markets.cpp     runs every strategy in 300 random markets, writes markets.csv
plot_markets.py scatter plots of markets.csv, saved as markets.png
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

To compare the strategies across many random markets:

```bash
clang++ -std=c++17 -O2 markets.cpp -o markets && ./markets && .venv/bin/python plot_markets.py
```

---

## References

- Almgren, R. & Chriss, N. (2000). *Optimal Execution of Portfolio Transactions.*
- Almgren, R., Thum, C., Hauptmann, E., Li, H. (2005). *Direct Estimation of
  Equity Market Impact.* (the square-root law)
- Gatheral, J. (2010). *No-Dynamic-Arbitrage and Market Impact.*
- Bertsimas, D. & Lo, A. (1998). *Optimal Control of Execution Costs.*
