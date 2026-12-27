import csv
import matplotlib.pyplot as plt

with open("schedules.csv") as f:
    rows = list(csv.DictReader(f))

days = [int(r["step"]) / 13 for r in rows]  # 13 bins per day, matches N in main.cpp
fig, (held, traded) = plt.subplots(2, 1, figsize=(10, 8), sharex=True)
for name in ["TWAP", "VWAP", "Linear AC", "Optimized"]:
    x = [float(r[name]) for r in rows]
    held.plot(days, x, label=name)
    traded.step(days[:-1], [a - b for a, b in zip(x, x[1:])], where="post", label=name)

held.set_ylabel("Shares remaining")
traded.set_ylabel("Shares sold per bin")
traded.set_xlabel("Trading day")
held.legend()
fig.tight_layout()
fig.savefig("schedules.png", dpi=150)
plt.show()
