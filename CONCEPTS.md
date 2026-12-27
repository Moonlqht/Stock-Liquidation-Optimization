# Concepts You Need to Build This Project

A self-contained learning path. Read top to bottom — each section builds on the
previous one. By the end you should be able to derive the model and write the
solver yourself.

The roadmap:

1. Market microstructure basics (why execution is hard)
2. Market impact: permanent vs. temporary, linear vs. square-root
3. Intraday volume & the U-shape
4. The Almgren–Chriss framework (mean–variance execution)
5. The closed-form solution (and why our twists break it)
6. Dynamic programming (the tool that replaces the closed form)
7. Putting it together: the DP formulation for *this* model
8. Baselines & evaluation (TWAP, VWAP, efficient frontier)
9. Numerical pitfalls
10. Math prerequisites checklist

---

## 1. Market microstructure basics

**Why can't you just sell everything at once?** The price you see (the *mid
price*) is only available for small size. A large sell order eats through the
limit order book, filling at progressively worse prices. This is **market
impact**.

Key vocabulary:

- **Mid price** `S_t` — the "fair" price, average of best bid and best ask.
- **Bid–ask spread** — the gap between the best buy and sell quotes; you cross
  it every time you trade with urgency.
- **Order book depth** — how many shares are resting near the top of book;
  thin books mean more impact per share.
- **Execution schedule / trajectory** — the plan for how much to trade in each
  time slice. This is what we're solving for.

**The core tension (the whole reason this field exists):**

- Trade **fast** → high market impact cost, but low exposure to price moves.
- Trade **slow** → low impact, but you're holding inventory longer and the price
  can drift against you (**timing / volatility risk**).

Optimal execution is the mathematically principled way to balance these two.

---

## 2. Market impact

Impact splits into two conceptually different pieces.

### Permanent impact
A lasting shift in the equilibrium price caused by the *information* your trade
reveals. If you sell, the market infers "someone wants out" and the price stays
lower even after you're done. It affects **all your subsequent trades**.

- Modeled as **linear** in the amount traded: `permanent = γ · n`.
- **Keep it linear.** Non-linear permanent impact allows "price manipulation" —
  round-trip strategies that make money for free — which is unphysical
  (Gatheral, 2010). This is why our square-root twist goes *only* on the
  temporary term.

### Temporary impact
The transient cost of *demanding liquidity right now* — walking the book,
paying the spread. It depends on how aggressively you trade in that instant and
**recovers** afterward (doesn't affect future prices).

- Classic Almgren–Chriss: **linear** in the trade rate, `temporary = η · v`.
- **Our twist — the square-root law:**

  ```
  temporary cost per share ≈ η · σ · (v / V)^{1/2}
  ```

  where `v` is the trade rate (shares per unit time), `V` is the market's
  volume rate in the same units, and `σ` is volatility. Empirically, impact grows like the **square
  root** of participation rate, not linearly — this is one of the most robust
  stylized facts in market microstructure (Almgren et al., 2005).

**Why √ matters:** the *per-share* cost is concave in size, so it grows more
slowly than linear. The *total* cost of a trade goes as `n^{3/2}`, which is still
convex (splitting trades up still helps) but no longer quadratic. That changes the
optimal schedule's shape and **destroys the sinh closed form**, so we use DP.

### The elegant link to twist #1
Notice `V` in the denominator. That's the **available volume** — and it's
time-varying (the U-shape). So the two twists aren't independent: the U-shaped
volume profile is literally the normalizer inside the square-root impact. Trade
when `V` is large (open/close) and each share is cheaper.

---

## 3. Intraday volume and the U-shape

Trading volume is **not** uniform across the day. Plot volume vs. time-of-day
and you get a **U**: a spike at the open (overnight news, portfolio
rebalancing), a lull midday (lunch), and a surge into the close (index funds,
end-of-day marks).

Consequences for us:

- Available liquidity `V_t` is high at the ends, low in the middle.
- Because impact ∝ `(v / V_t)^{1/2}`, trading the *same* number of shares costs
  **less** when `V_t` is high.
- A good optimizer will therefore **front- and back-load** the schedule toward
  the humps — which is exactly what **VWAP** strategies do by hand. Our model
  should reproduce this *endogenously*.

**How to model it:** a simple deterministic parametric curve. `market.cpp` uses a
quadratic with its low point at 12:30, normalized to integrate to the day's total
volume. You don't need real data to start — synthetic is enough to show the
effect.

**Volatility too:** intraday **volatility** also has a smile (higher at
open/close). The code ties it to volume: `σ_k = σ · √(V_k / average bin volume)`.
Price moves and the risk term use `σ_k`; temporary impact uses the daily `σ`.

---

## 4. The Almgren–Chriss framework

This is the heart of the project. Read it carefully.

**Setup.** You hold `X` shares and must liquidate to 0 over `T` days, each split
into `N` time bins of length `τ = 1/N` days. That makes `K = N·T` bins, numbered
`k = 0, …, K−1`. Let:

- `x_k` = shares still held at the start of bin `k` (so `x_0 = X`, `x_K = 0`).
- `n_k = x_k - x_{k+1}` = shares sold in bin `k` (the decision variable).
- `v_k = n_k / τ` = trade rate in bin `k`.

**Price dynamics.** The mid price follows a random walk plus permanent impact:

```
S_{k+1} = S_k + σ_k · √τ · ξ_k − (permanent impact of n_k)
```

where `ξ_k` are i.i.d. standard normals (this is where the *risk* comes from).

**Execution cost (implementation shortfall).** The difference between the value
you *would* have gotten selling instantly at `S_0` and what you *actually*
realize. It has two random-vs-deterministic parts:

- **Expected cost** `E[cost]` — driven by impact (deterministic given the
  schedule).
- **Variance of cost** `Var[cost]` — driven by volatility acting on the shares
  you're *still holding*: `Var = Σ_k σ_k² · τ · x_k²`. Hold more, longer → more
  risk. (The code uses `x_k`, the shares held *before* bin `k`'s sale. See
  Section 7.)

**The objective.**

```
minimize   E[cost] + λ · Var[cost]
over        schedules (n_0, …, n_{K−1})
```

- `λ = 0`: risk-neutral. Minimize only expected cost → trade in
  proportion to volume (VWAP). With flat volume, that is TWAP.
- `λ → ∞`: risk-averse. Dump fast to kill variance, accepting high impact.
- Sweeping `λ` traces the **efficient frontier** (Section 8).

**Why this specific form is beautiful for DP:** the variance term
`Σ σ_k² τ x_k²` is a **sum over time of a function of the current state**. It's
*additive* and *separable*. That separability is exactly what makes dynamic
programming applicable (Section 6).

---

## 5. The closed-form solution (and why we lose it)

With **linear** impact and **constant** parameters, minimizing
`E[cost] + λ Var` is a quadratic problem. Its solution is the famous
**hyperbolic sine trajectory**:

```
x_k = X · sinh(κ (T − t_k)) / sinh(κ T)
```

where `κ` (the "urgency") depends on `λ`, `σ`, and the impact coefficients.
Higher `λ` → higher `κ` → more front-loaded (convex) selling.

**This closed form is implemented as a baseline** (`baselines.cpp`) — both because
it's a useful benchmark and because it's the sanity check (not built yet): when you flatten the volume
profile and switch impact back to linear, your DP solver *must* reproduce this
curve.

**Why our twists break it:**

- Square-root impact → the per-step cost is no longer quadratic in `n_k`, so the
  problem isn't a nice quadratic program with a matrix solution.
- U-shaped `V_t` → coefficients are time-varying, breaking the constant-
  coefficient algebra behind the sinh formula.

No closed form ⇒ we discretize and optimize numerically ⇒ **dynamic
programming.**

---

## 6. Dynamic programming (the replacement tool)

DP solves sequential decision problems by working **backward** from the end.

**Core idea — the value function.** Define

```
V(x, k) = the minimum remaining cost-plus-risk, given you hold x shares
          at the start of bin k and will trade optimally thereafter.
```

**Bellman equation.** The optimal choice in bin `k` balances the cost *now*
against the best you can do *later*:

```
V(x, k) = min over n  [ immediate_cost(x, n, k)
                        + risk_term(x, k)
                        + V(x − n, k+1) ]
```

**Boundary / terminal condition.** You must end flat:

```
V(0, K) = 0      (done, no shares left, no cost)
V(x, K) = +∞     for x ≠ 0   (illegal to finish holding shares)
```

**Algorithm (backward induction):**

1. Discretize inventory into a grid `x ∈ {0, Δ, 2Δ, …, X}`.
2. Initialize the terminal column `V(·, K)` with the boundary condition.
3. For `k = K−1` down to `0`, and for each inventory node `x`, try every feasible
   trade `n` (from 0 up to `x`), compute immediate cost + risk + `V(x−n, k+1)`,
   and store the **minimum** and the **argmin** (the optimal trade).
4. Read off the optimal schedule by starting at `(X, 0)` and following the stored
   argmins forward.

**Complexity:** `O(K · |grid| · |actions|)`. With one state dimension (shares
remaining) this is cheap — no curse of dimensionality. That's the payoff of the
separable objective from Section 4.

**Concepts to be comfortable with:** recursion, memoization, the principle of
optimality ("an optimal policy's tail is optimal for the subproblem"), and
grid/state-space discretization.

---

## 7. The DP formulation for THIS model

Putting Sections 2–6 together. In bin `k` with `n` shares traded,
`V_k` shares of market volume in the bin (from the U-shape), daily volatility `σ`,
and bin volatility `σ_k`:

**Immediate (temporary) cost:**
```
temp_cost(n, k) = η · σ · (n / V_k)^{1/2} · n          # square-root law
```

**Permanent impact** (lowers the price for all remaining shares, and on average
half of it hits the shares being sold now):
```
perm_cost(n, x) = γ · n · (x − n/2)
```
Summed over any complete schedule this is always `(γ/2)X²`. It can't change which
schedule is best, so the solver leaves it out. The simulated proceeds include it.

**Risk term** for holding `x` shares across bin `k`:
```
risk(x, k) = λ · σ_k² · τ · x²  =  λ · σ² · (V_k / daily volume) · x²
```
The code uses the shares held at the *start* of the bin. That slightly overstates
risk: the simulator sells at the price before the bin's move, so only the `x − n`
shares left afterward are exposed. Using `risk(x − n, k)` would be more exact.

**Bellman recursion:**
```
V(x, k) = risk(x, k) + min_{0 ≤ n ≤ x} [ temp_cost(n, k) + V(x − n, k+1) ]
```

with `V(0, K) = 0`, `V(x≠0, K) = +∞`.

**What to expect from the output:** compared to linear AC, the square-root term
reshapes how aggressively you front-load; the U-shaped `V_k` pulls trades toward
the open/close humps. Both effects should be visible in the schedule plot.

---

## 8. Baselines and evaluation

You need something to compare against, or "optimal" is meaningless.

- **TWAP** (Time-Weighted Average Price): trade the *same* amount every bin,
  `n_k = X/(N·T)`. The dumb-but-robust baseline.
- **VWAP** (Volume-Weighted Average Price): trade *proportional to volume*,
  `n_k ∝ V_k`. This is the hand-crafted version of what your model should learn.
  At `λ = 0` it is exactly what the model prefers.
- **Closed-form linear AC** (Section 5): the sinh curve. Your correctness anchor.

**The efficient frontier (not built yet).** For each risk-aversion `λ`,
solve the DP, then compute the realized `E[cost]` and `√Var[cost]`. Plot expected
cost (y) vs. risk (x). Every point is a strategy; the curve is the set of
*undominated* strategies. TWAP should sit *above* your frontier (worse),
proving optimization buys you something. VWAP should sit on it, at the `λ = 0` end.

**Key sanity check (not built yet):** set impact linear + volume flat → your DP frontier must lie
on top of the closed-form AC frontier. If it doesn't, there's a bug.

---

## 9. Numerical pitfalls (read before coding)

- **Off-grid inventory.** The optimal trade rarely lands `x − n` exactly on a
  grid node. Either restrict actions to grid-aligned trades, or interpolate
  `V(·, k+1)`. `solver.cpp` does the first: it uses 2,000 equal lots (50 shares
  each for a 100,000-share position) and only trades whole lots, so no
  interpolation is needed. The price is schedules rounded to the nearest lot.
- **Grid resolution.** Too coarse → blocky schedules and biased costs; too fine →
  slow. Start coarse, refine, check the answer stabilizes.
- **Terminal constraint.** Make finishing with `x ≠ 0` genuinely infeasible
  (`+∞` or a huge penalty), or the optimizer will "cheat" by holding shares.
- **Units.** Keep `τ`, trade sizes, and volume consistent. The `n/V_k` ratio
  (shares over shares) must be dimensionless. Most impact bugs are unit bugs.
- **Calibrating the √ coefficient.** Hard without trade data. Use literature
  values (~0.5–1 × σ scale) and treat it as a parameter you *sweep*, not one you
  claim to have fit.

---

## 10. Math prerequisites checklist

You'll be comfortable if you know these; brush up on any that feel shaky.

- **Probability:** expectation, variance, i.i.d. random variables, random walks.
- **Stochastic processes (light):** arithmetic Brownian motion as a price model —
  enough to know why `Var ∝ σ² · time · holdings²`.
- **Optimization:** what an objective + constraints is; convex vs. non-convex;
  why a quadratic objective has a closed form and an `n^{3/2}` one may not.
- **Dynamic programming:** value functions, the Bellman equation, backward
  induction, the principle of optimality.
- **Numerical methods:** discretization and grids.
- **Programming:** C++ vectors and classes, nested loops for the DP, matplotlib
  for the plots.

---

## Build order and status

1. `market.cpp` — synthetic U-shaped volume + a price-path generator (`<random>`). **Done.**
2. `impact.cpp` — temporary (√) and permanent (linear) cost functions. **Done.**
3. `baselines.cpp` — closed-form AC (sinh), TWAP, VWAP. **Done.**
4. `solver.cpp` — backward induction with √-impact and U-volume. **Done**, except
   the check that it reproduces linear AC on the easy case.
5. `main.cpp` + `plot.py` — one market, one `λ`: comparison table,
   `schedules.csv`, and the schedule plot. **Done.**
6. `markets.cpp` + `plot_markets.py` — every strategy in 300 random markets:
   `markets.csv` and the scatter plots. **Done.**
7. Sweep `λ` and plot the efficient frontier. **Not built yet.**

The compute is C++; Python only reads the CSVs and plots.

Until the sanity check in step 4 exists, the solver's correctness is unproven: if
a DP can't recover the closed form on the easy case, don't trust it on the hard one.
