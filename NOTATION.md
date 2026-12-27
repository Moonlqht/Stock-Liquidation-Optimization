# Notation Reference

Quick lookup for every symbol used in the Almgren-Chriss derivation (see chat
history / [CONCEPTS.md](CONCEPTS.md) §4-5 for the full derivation). Continuous-time
symbols on the left match what's used in the math walkthrough; the discrete
equivalent actually used in the DP code is on the right where it differs.

| Symbol | Meaning | Discrete equivalent | Notes |
|---|---|---|---|
| `t` | A general point in time, `0 ≤ t ≤ T` | `t_k = kτ` | running variable |
| `T` | Terminal time — fixed end of the trading horizon | `t_N` | e.g. market close |
| `τ` | Length of one discrete time slice | `τ = T/N` | — |
| `N` | Number of time slices | — | grid resolution in time |
| `X0` | Starting inventory (shares to liquidate) | `x_0` | fixed, given |
| `x(t)` | Shares still held at time `t` | `x_k` | the state variable; `x(0)=X0`, `x(T)=0` |
| `v(t)` | Trading (selling) rate — shares per unit time | `v_k` or `n_k` (shares traded in slice `k`) | `v(t) = -x'(t)`; discrete: `n_k = x_{k-1}-x_k` |
| `S(t)` | **Unaffected** price — pure random walk, no impact from your own trading | `S_k` | the "fundamental" price |
| `P(t)` | **Impacted** mid-price — `S(t)` plus your cumulative permanent impact | — | `dP = σdW - γv dt` |
| `W(t)` | Standard Brownian motion — pure noise, `W(0)=0`, `Var[W(t)]=t` | `ξ_k` (i.i.d. standard normal) | the source of all randomness |
| `dW(t)` | Infinitesimal increment of `W` over the next instant | `ξ_k√τ` | mean 0, **variance = `dt`** (not `t`) |
| `σ` | Volatility — scales noise into real price units | same | bigger `σ` ⇒ bigger typical price swings |
| `γ` | Permanent impact coefficient | same | price shift per share sold, **stays** forever; kept linear (nonlinear ⇒ arbitrage, Gatheral 2010) |
| `η` | Temporary impact coefficient | same (but see unit note below) | price penalty for trading *fast right now*; **doesn't** persist |
| `λ` | Risk-aversion knob (you choose this) | same | `λ=0` risk-neutral (TWAP-like); `λ→∞` dump fast |
| `κ` | "Urgency" parameter, `κ = √(λσ²/η)` | same | governs curvature of the `sinh` trajectory |
| `C` | Total execution cost (implementation shortfall) | same | a **random variable** |
| `J` | The objective: `J = E[C] + λ·Var[C]` | same | the thing you minimize by choosing a trajectory |
| `V_t` / `V_k` | Available market volume at time `t` / in bin `k` | same | the U-shaped curve (twist #1); denominator in the √-impact term |

## A few things worth remembering

- **`x(t)` is squared inside variance integrals/sums** (`∫x(t)²dt`, `Σx_k²`)
  because `Var[a·ε] = a²·Var[ε]` — scaling a random variable by a constant
  scales its variance by the constant *squared*. Nothing special about `x`
  specifically; it's just playing the role of "the constant."
- **`dW(t)` has variance `dt`, not `t`.** `W(t)` itself (the cumulative value)
  has variance `t`. `dW(t)` is one tiny increment, and increment variance only
  depends on the *width* of the step, not how far along the timeline you are.
- **`η` means slightly different things in continuous vs. discrete time**
  (continuous `η` is cost-per-unit-*rate*; discrete `η` is cost-per-share-*traded-
  this-period*). They differ by a factor of `τ`: `η_discrete ≈ η_continuous / τ`.
  Since the DP is built directly in discrete time, calibrate `η` there and don't
  worry about reconciling the two.
- **Permanent impact (`γ`) drops out of the optimization** — it only
  contributes a fixed constant `(γ/2)X0²` to `E[C]` that doesn't depend on the
  trajectory, so it never appears in `J`.
