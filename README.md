# binomial_pricer

A small C++ program that computes the fair (no-arbitrage) price of a **European call option in the binomial model** by backward induction. It has a menu-based interface for changing the model parameters, checks the no-arbitrage condition before pricing, and rejects invalid input. Written for the MTH790 *Programming in C++ for Finance* mini project (QMUL, 2026/27).

## The model in one paragraph

Over each of `N` periods the stock price is multiplied by either `1 + U` (up) or `1 + D` (down), and the bank account pays `R` per period. The model is arbitrage-free only if `D < R < U`; then `q = (R - D) / (U - D)` is the risk-neutral probability of an up-move. The call pays `max(S - K, 0)` at time `N`, and its price is obtained by stepping back through the tree with `H(n, i) = [q H(n+1, i+1) + (1 - q) H(n+1, i)] / (1 + R)`.

## Requirements

- CMake 3.20 or newer
- Clang with C++23 support, including the `<print>` header (the QMUL Jupyter Hub has everything needed)
- Optional, for the plots: Python 3 with matplotlib

## Building

From the project root (the folder containing `CMakeLists.txt`):

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug .   # configure (once, and after editing CMakeLists.txt)
cmake --build ./build                        # compile and link
```

This creates three programs in `build/`:

| Program | Purpose |
|---|---|
| `binomial_pricer` | the interactive pricer (the main program) |
| `run_tests` | automated checks against hand calculations, the reference values and limiting cases |
| `sweep` | prints the parameter sweeps used in the report as CSV |

The Debug build compiles with `-Wall`; it builds without warnings. For faster large-`N` runs you can use a separate Release build: `cmake -B build-release -DCMAKE_BUILD_TYPE=Release .` followed by `cmake --build ./build-release`.

## Using the pricer

```bash
build/binomial_pricer
```

The program starts with the default parameters and shows a menu:

```
Current parameters:
  [1] Current price      S0 :     100.0000
  [2] Strike price       K  :     100.0000
  [3] Up rate            U  :       0.0500
  [4] Down rate          D  :      -0.0500
  [5] Interest rate      R  :       0.0100
  [6] Number of periods  N  :      10
Actions:
  [7] Compute option price
  [8] Compare with explicit formula
  [9] Reset all parameters to defaults
  [0] Quit
Select an option:
```

Type a number and press Enter:

- **1 to 6** change a parameter. The program asks for the new value and keeps asking until it is valid.
- **7** prints the price and the risk-neutral probability.
- **8** prices the option both by backward induction and with the explicit formula and prints the difference (a built-in sanity check).
- **9** restores the defaults.
- **0** (or Ctrl-D, end of input) quits.

### Example session

```
Select an option: 7
Fair price of the European call: 11.8186 (risk-neutral probability q = 0.6000)
...
Select an option: 6
New number of periods N (1 to 10000): abc
  Invalid input "abc": please enter a whole number.
New number of periods N (1 to 10000): 50
...
Select an option: 7
Fair price of the European call: 40.1445 (risk-neutral probability q = 0.6000)
...
Select an option: 5
New interest rate R (> -1): 0.07
...
Select an option: 7
The model is not arbitrage-free: it requires D < R < U, but
D = -0.0500, R = 0.0700, U = 0.0500.
R >= U: selling the stock short and investing the proceeds in the bank
account is a risk-free profit, since the bank grows at least as fast as the stock.
Please change U, D or R. No price was computed.
```

### Admissible input

| Parameter | Constraint | Default |
|---|---|---|
| S0 (current price) | `> 0` | 100 |
| K (strike) | `>= 0` | 100 |
| U (up rate) | `> -1` | 0.05 |
| D (down rate) | `> -1` | -0.05 |
| R (interest rate) | `> -1` | 0.01 |
| N (periods) | whole number from 1 to 10000 | 10 |

Numbers may be written as `100`, `-0.05`, `.5` or `2.5e-3`. Anything else (`abc`, `12abc`, `1.2.3`, an empty line, a menu number that does not exist) is rejected with a message. The upper bound on `N` keeps the run time below about a second. The no-arbitrage condition `D < R < U` is **not** enforced when a single parameter is changed (it may be violated temporarily while you change `U`, `D` and `R` one at a time); it is checked when a price is requested.

## Running the tests

```bash
build/run_tests
```

Prints `PASS`/`FAIL` for every check and exits with code 0 only if all of them pass.

## Reproducing the experiments

```bash
build/sweep > analysis/sweep.csv
python3 analysis/plot_results.py
```

This writes `analysis/fig_sweeps.png` and `analysis/fig_convergence.png` and prints the key numbers quoted in the report.

## Project layout

```
binomial_pricer/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── include/
│   ├── binomial.hpp      model: no-arbitrage check, q, stock price, payoff, pricing
│   └── menu.hpp          user interface: input parsing, menu, printing
├── src/
│   ├── binomial.cpp
│   ├── menu.cpp
│   ├── main.cpp          entry point of the interactive pricer
│   ├── tests.cpp         entry point of run_tests
│   └── sweep.cpp         entry point of sweep
└── analysis/
    ├── plot_results.py
    ├── sweep.csv
    └── fig_*.png
```

All functions live in the namespace `pricer`. The model files do no input or output, so the same `binomial.cpp` is shared by all three programs.
