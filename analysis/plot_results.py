"""Plot the parameter sweeps produced by the `sweep` program.

Usage (from the project root, after building with CMake):
    build/sweep > analysis/sweep.csv
    python3 analysis/plot_results.py
Creates analysis/fig_sweeps.png and analysis/fig_convergence.png and prints
a few key numbers used in the report.
"""

import csv
import math
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

HERE = os.path.dirname(os.path.abspath(__file__))
BLUE, ORANGE, GREY = "#2a78d6", "#eb6834", "#8a8984"

plt.rcParams.update({
    "font.size": 9,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "axes.grid": True,
    "grid.color": "#e4e3df",
    "grid.linewidth": 0.6,
    "axes.edgecolor": "#8a8984",
    "lines.linewidth": 1.8,
    "legend.frameon": False,
})


def load(path):
    data = {}
    with open(path) as f:
        for row in csv.DictReader(f):
            data.setdefault(row["experiment"], []).append(
                (float(row["x"]), float(row["price"]), float(row["q"]), float(row["extra"])))
    return data


def column(rows, j):
    return [r[j] for r in rows]


def black_scholes_call(s, k, sigma, r, t):
    n = lambda x: 0.5 * (1.0 + math.erf(x / math.sqrt(2.0)))
    d1 = (math.log(s / k) + (r + 0.5 * sigma ** 2) * t) / (sigma * math.sqrt(t))
    d2 = d1 - sigma * math.sqrt(t)
    return s * n(d1) - k * math.exp(-r * t) * n(d2)


data = load(os.path.join(HERE, "sweep.csv"))

# ---- Figure 1: four one-parameter sweeps around the default parameters ----
fig, axes = plt.subplots(2, 2, figsize=(7.2, 5.0))

ax = axes[0, 0]
rows = data["strike"]
ax.plot(column(rows, 0), column(rows, 1), color=BLUE, label="call price")
ax.plot(column(rows, 0), column(rows, 3), color=GREY, linestyle="--", linewidth=1.2,
        label=r"lower bound $\max(S_0-K/(1+R)^N,0)$")
ax.set_xlabel("strike $K$")
ax.set_ylabel("price $H(0,0)$")
ax.set_title("(a) Strike", loc="left")
ax.legend(fontsize=7.5)

ax = axes[0, 1]
rows = data["rate"]
ax.plot(column(rows, 0), column(rows, 1), color=BLUE)
ax.axvline(-0.05, color=GREY, linewidth=0.8, linestyle=":")
ax.axvline(0.05, color=GREY, linewidth=0.8, linestyle=":")
ax.set_xlabel("interest rate per period $R$  ($D=-0.05 < R < U=0.05$)")
ax.set_ylabel("price $H(0,0)$")
ax.set_title("(b) Interest rate", loc="left")

ax = axes[1, 0]
rows = data["spread"]
ax.plot(column(rows, 0), column(rows, 1), color=BLUE)
ax.set_xlabel("spread $U-D$  (symmetric tree $U=-D$)")
ax.set_ylabel("price $H(0,0)$")
ax.set_title("(c) Spread (volatility)", loc="left")

ax = axes[1, 1]
rows = data["periods"]
ax.plot(column(rows, 0), column(rows, 1), color=BLUE, label="$R=0.01$")
ax.plot(column(rows, 0), column(rows, 3), color=ORANGE, label="$R=0$")
ax.axhline(100, color=GREY, linewidth=0.8, linestyle=":")
ax.set_xlabel("number of periods $N$ (per-period $U, D, R$ fixed)")
ax.set_ylabel("price $H(0,0)$")
ax.set_title("(d) Number of periods", loc="left")
ax.legend(fontsize=7.5)

fig.tight_layout()
fig.savefig(os.path.join(HERE, "fig_sweeps.png"), dpi=200)

# ---- Figure 2: convergence for a fixed one-year maturity ----
rows = data["scaled"]
bs = black_scholes_call(100.0, 100.0, 0.2, 0.05, 1.0)
fig, ax = plt.subplots(figsize=(7.2, 2.4))
odd = [r for r in rows if int(r[0]) % 2 == 1]
even = [r for r in rows if int(r[0]) % 2 == 0]
ax.plot(column(odd, 0), column(odd, 1), color=BLUE, linewidth=1.4, label="binomial, odd $N$")
ax.plot(column(even, 0), column(even, 1), color=GREY, linewidth=1.4, label="binomial, even $N$")
ax.axhline(bs, color=ORANGE, linewidth=1.2, linestyle="--", label=f"Black-Scholes {bs:.4f}")
ax.set_ylim(10.2, 10.7)
ax.set_xlabel(r"number of periods $N$ for maturity $T=1$ ($\Delta t = 1/N$)")
ax.set_ylabel("price $H(0,0)$")
ax.legend(fontsize=7.5, loc="upper right")
fig.tight_layout()
fig.savefig(os.path.join(HERE, "fig_convergence.png"), dpi=200)

# ---- Key numbers for the report ----
def at(rows, x):
    return min(rows, key=lambda r: abs(r[0] - x))

print(f"Black-Scholes: {bs:.4f}")
for n in (10, 50, 100, 499, 500):
    r = at(data["scaled"], n)
    print(f"scaled N={n}: {r[1]:.4f} (err {r[1]-bs:+.4f}), explicit diff {r[1]-r[3]:.2e}")
for n in (1, 10, 50, 100, 300):
    r = at(data["periods"], n)
    print(f"periods N={n}: R=0.01 {r[1]:.4f}, R=0 {r[3]:.4f}")
for x in (-0.0495, -0.04, 0.0, 0.01, 0.04, 0.0495):
    r = at(data["rate"], x)
    print(f"rate R={r[0]:.4f}: price {r[1]:.4f}, q {r[2]:.4f}")
for x in (0.04, 0.1, 0.2, 0.4, 0.6):
    r = at(data["spread"], x)
    print(f"spread {r[0]:.3f}: price {r[1]:.4f}, q {r[2]:.4f}")
for x in (0, 50, 80, 100, 120, 150):
    r = at(data["strike"], x)
    print(f"strike K={r[0]:.0f}: price {r[1]:.4f}, lower {r[3]:.4f}")
