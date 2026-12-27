# Notation Reference

Quick lookup for every symbol used in the Almgren-Chriss derivation (see chat
history / [CONCEPTS.md](CONCEPTS.md) §4-5 for the full derivation). Continuous-time
symbols on the left match what's used in the math walkthrough; the discrete
equivalent actually used in the DP code is on the right where it differs.

| Symbol | Meaning | Discrete equivalent | Notes |
|---|---|---|---|
| `t` | A general point in time, `0 ≤ t ≤ T` | `t_k = kτ` | running variable |
| `T` | Terminal time — fixed end of the trading horizon | same | in the code, a whole number of **days** |
| `τ` | Length of one discrete time slice | `τ = 1/N` days | `timeStep` in the code |
| `N` | Number of time slices **per day** | — | the whole schedule has `N·T` slices |
| `X0` | Starting inventory (shares to liquidate) | `x_0` | fixed, given; called `S0` in `baselines.cpp` and `solver.cpp` (in `market.cpp`, `S0` is the starting *price*) |
| `x(t)` | Shares still held at time `t` | `x_k` = shares held at the start of slice `k` | the state variable; `x(0)=X0`, `x(T)=0` |
| `v(t)` | Trading (selling) rate — shares per unit time | `v_k` or `n_k` (shares traded in slice `k`) | `v(t) = -x'(t)`; discrete: `n_k = x_k - x_{k+1}` |
| `S(t)` | **Unaffected** price — pure random walk, no impact from your own trading | `S_k` | the "fundamental" price |
| `P(t)` | **Impacted** mid-price — `S(t)` plus your cumulative permanent impact | — | `dP = σdW - γv dt` |
| `W(t)` | Standard Brownian motion — pure noise, `W(0)=0`, `Var[W(t)]=t` | `ξ_k` (i.i.d. standard normal) | the source of all randomness |
| `dW(t)` | Infinitesimal increment of `W` over the next instant | `ξ_k√τ` | mean 0, **variance = `dt`** (not `t`) |
| `σ` | Volatility — scales noise into real price units | same | daily, in dollars. Price moves and risk use `σ_k = σ·√(V_k / average bin volume)`; temporary impact uses plain `σ` |
| `γ` | Permanent impact coefficient | same | price shift per share sold, **stays** forever; kept linear (nonlinear ⇒ arbitrage, Gatheral 2010) |
| `η` | Temporary impact coefficient | same (but see unit note below) | price penalty for trading *fast right now*; **doesn't** persist |
| `λ` | Risk-aversion knob (you choose this) | same | `λ=0` risk-neutral (VWAP with U-shaped volume, TWAP with flat volume); `λ→∞` dump fast |
| `κ` | "Urgency" parameter, `κ = √(λσ²/η)` | `cosh(κτ) = 1 + λσ²τ²/(2η̃)`, with `η̃ = η_linear - γτ/2` | governs curvature of the `sinh` trajectory; linear AC baseline only |
| `C` | Total execution cost (implementation shortfall) | same | a **random variable** |
| `J` | The objective: `J = E[C] + λ·Var[C]` | same | the thing you minimize by choosing a trajectory |
| `V_t` / `V_k` | Available market volume: rate at time `t` / total shares in bin `k` | `getVolumeInStep(k)` | the U-shaped curve (twist #1); denominator in the √-impact term |

## A few things worth remembering

- **`x(t)` is squared inside variance integrals/sums** (`∫x(t)²dt`, `Σx_k²`)
  because `Var[a·ε] = a²·Var[ε]` — scaling a random variable by a constant
  scales its variance by the constant *squared*. Nothing special about `x`
  specifically; it's just playing the role of "the constant."
- **`dW(t)` has variance `dt`, not `t`.** `W(t)` itself (the cumulative value)
  has variance `t`. `dW(t)` is one tiny increment, and increment variance only
  depends on the *width* of the step, not how far along the timeline you are.
- **`η` means different things in the two impact models.** In the square-root
  model it is a dimensionless multiplier: cost per share is `η·σ·√(n_k/V_k)`. The
  linear AC baseline needs a cost per unit of trading *rate* instead, so the code
  converts: `η_linear = η·σ·τ / √(slice · average bin volume)`, where `slice` is
  the TWAP trade size. That makes both models charge the same at that size.
- **Permanent impact (`γ`) drops out of the optimization** — it only
  contributes a fixed constant `(γ/2)X0²` to `E[C]` that doesn't depend on the
  trajectory, so it never appears in `J`.
