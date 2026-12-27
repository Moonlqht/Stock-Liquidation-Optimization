import csv
import statistics
import matplotlib.pyplot as plt

with open("markets.csv") as f:
    rows = list(csv.DictReader(f))

NAMES = ["TWAP", "VWAP", "Linear AC", "Optimized"]
BLUE, GRAY, INK, MUTED = "#2a78d6", "#d9d8d4", "#0b0b0b", "#52514e"

def column(name):
    return [float(r[name]) for r in rows]

sigma, move = column("sigma"), column("priceMove")
score = {n: [v / 1000 for v in column(n + " score")] for n in NAMES}
shortfall = {n: [v / 1000 for v in column(n + " shortfall")] for n in NAMES}

fig, axes = plt.subplots(2, 4, figsize=(15, 8.5), sharex="row", sharey="row")
for row, x, data in [(axes[0], sigma, score), (axes[1], move, shortfall)]:
    for ax, name in zip(row, NAMES):
        for other in NAMES:  # the other strategies, in gray, for comparison
            if other != name:
                ax.scatter(x, data[other], s=12, color=GRAY, linewidths=0)
        ax.scatter(x, data[name], s=26, color=BLUE, edgecolors="white", linewidths=0.6, zorder=3)
        ax.grid(color="#eeeeec", linewidth=0.8)
        ax.set_axisbelow(True)
        ax.spines[["top", "right"]].set_visible(False)
        ax.spines[["left", "bottom"]].set_color("#c3c2b7")
        ax.tick_params(colors=MUTED, length=0)

for ax, name in zip(axes[0], NAMES):
    ax.set_title(f"{name}\naverage score {statistics.mean(score[name]):.1f}", color=INK, fontsize=11)
    ax.set_xlabel("Daily volatility ($ per share)", color=MUTED)
for ax, name in zip(axes[1], NAMES):
    ax.axhline(0, color="#a3a29b", linewidth=1)
    ax.set_title(f"{name}\nspread (std dev) ${statistics.stdev(shortfall[name]):.0f}k", color=INK, fontsize=11)
    ax.set_xlabel("5-day price move ($ per share)", color=MUTED)
axes[0][0].set_ylabel("Planned score, thousands\n(cost + λ × variance; lower is better)", color=MUTED)
axes[1][0].set_ylabel("Realized shortfall, $ thousands\n(below 0 = beat the starting price)", color=MUTED)

fig.suptitle(f"Each strategy across {len(rows)} simulated markets", color=INK, fontsize=15, x=0.01, ha="left")
fig.text(0.01, 0.925, "One dot per market. Blue = the strategy named above the panel, gray = the other three.", color=MUTED)
fig.tight_layout(rect=(0, 0, 1, 0.92), h_pad=2.5)
fig.savefig("markets.png", dpi=150)
plt.show()