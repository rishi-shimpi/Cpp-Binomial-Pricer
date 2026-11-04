// Automated checks for the binomial model (no user interface involved).
// Build with CMake and run:  build/run_tests
// The program prints one line per check and returns 0 only if all pass.

#include "binomial.hpp"

#include <cmath>
#include <print>
#include <string>
#include <vector>

/**
 * Compare two numbers up to an absolute tolerance, print the outcome,
 * and count failures.
 *
 * @param description What is being checked (printed in the output).
 * @param actual The value computed by the program.
 * @param expected The value it should have.
 * @param tolerance The largest acceptable absolute difference.
 * @param failures Running count of failed checks, incremented on failure.
 */
void checkClose(const std::string &description, double actual, double expected,
                double tolerance, int &failures)
{
    bool ok = std::abs(actual - expected) <= tolerance;
    std::println("[{}] {:<58} got {:>12.6f}, expected {:>12.6f}",
                 ok ? "PASS" : "FAIL", description, actual, expected);
    if (!ok)
    {
        ++failures;
    }
}

/**
 * Print the outcome of a true/false check and count failures.
 *
 * @param description What is being checked (printed in the output).
 * @param condition The result of the check.
 * @param failures Running count of failed checks, incremented on failure.
 */
void checkTrue(const std::string &description, bool condition, int &failures)
{
    std::println("[{}] {}", condition ? "PASS" : "FAIL", description);
    if (!condition)
    {
        ++failures;
    }
}

int main()
{
    int failures = 0;

    // Default parameters from the project sheet
    const double s0 = 100.0;
    const double k = 100.0;
    const double u = 0.05;
    const double d = -0.05;
    const double r = 0.01;

    std::println("--- No-arbitrage condition and risk-neutral probability ---");
    checkTrue("D < R < U is arbitrage-free", pricer::isArbitrageFree(u, d, r), failures);
    checkTrue("R = U is not arbitrage-free", !pricer::isArbitrageFree(u, d, u), failures);
    checkTrue("R = D is not arbitrage-free", !pricer::isArbitrageFree(u, d, d), failures);
    checkTrue("R > U is not arbitrage-free", !pricer::isArbitrageFree(u, d, 0.06), failures);
    checkTrue("U < D is not arbitrage-free", !pricer::isArbitrageFree(-0.05, 0.05, 0.0), failures);
    checkClose("q for default parameters", pricer::riskNeutralProbability(u, d, r), 0.6, 1e-12, failures);
    {
        // q must make the expected return equal to the risk-free rate
        double q = pricer::riskNeutralProbability(u, d, r);
        checkClose("q(1+U) + (1-q)(1+D) = 1+R", q * (1 + u) + (1 - q) * (1 + d), 1 + r, 1e-12, failures);
    }

    std::println("--- Stock prices and payoff ---");
    checkClose("S(2, 2) = 100 * 1.05^2", pricer::stockPrice(s0, u, d, 2, 2), 110.25, 1e-9, failures);
    checkClose("S(2, 1) = 100 * 1.05 * 0.95", pricer::stockPrice(s0, u, d, 2, 1), 99.75, 1e-9, failures);
    checkClose("S(2, 0) = 100 * 0.95^2", pricer::stockPrice(s0, u, d, 2, 0), 90.25, 1e-9, failures);
    checkClose("callPayoff(105, 100)", pricer::callPayoff(105.0, 100.0), 5.0, 1e-12, failures);
    checkClose("callPayoff(95, 100)", pricer::callPayoff(95.0, 100.0), 0.0, 1e-12, failures);

    std::println("--- Hand calculations ---");
    // One period: payoffs 5 and 0, price = 0.6 * 5 / 1.01
    checkClose("N = 1 by hand: 0.6 * 5 / 1.01",
               pricer::priceEuropeanCall(s0, k, u, d, r, 1), 0.6 * 5.0 / 1.01, 1e-12, failures);
    // Two periods: payoffs 10.25, 0, 0; price = q^2 * 10.25 / 1.01^2
    checkClose("N = 2 by hand: 0.36 * 10.25 / 1.01^2",
               pricer::priceEuropeanCall(s0, k, u, d, r, 2), 0.36 * 10.25 / (1.01 * 1.01), 1e-12, failures);

    std::println("--- Reference values from the project sheet (4 decimals) ---");
    std::vector<int> refPeriods{1, 2, 10, 50};
    std::vector<double> refPrices{2.9703, 3.6173, 11.8186, 40.1445};
    for (std::size_t j = 0; j < refPeriods.size(); ++j)
    {
        checkClose("reference price, N = " + std::to_string(refPeriods[j]),
                   pricer::priceEuropeanCall(s0, k, u, d, r, refPeriods[j]),
                   refPrices[j], 5e-5, failures);
    }

    std::println("--- Backward induction vs explicit formula ---");
    std::vector<double> strikes{0.0, 50.0, 100.0, 150.0};
    std::vector<int> periodsList{1, 3, 10, 100, 1000};
    int agree = 0;
    int total = 0;
    double worst = 0.0;
    for (const auto &strike : strikes)
    {
        for (const auto &periods : periodsList)
        {
            double a = pricer::priceEuropeanCall(s0, strike, 0.08, -0.03, 0.002, periods);
            double b = pricer::priceEuropeanCallExplicit(s0, strike, 0.08, -0.03, 0.002, periods);
            double diff = std::abs(a - b);
            worst = diff > worst ? diff : worst;
            ++total;
            if (diff <= 1e-8 * (1.0 + a))
            {
                ++agree;
            }
        }
    }
    std::println("       largest absolute difference: {:.3e}", worst);
    checkTrue("both methods agree on " + std::to_string(agree) + "/" + std::to_string(total) + " cases",
              agree == total, failures);

    std::println("--- Limiting cases ---");
    checkClose("K = 0: option is worth the stock, price = S0",
               pricer::priceEuropeanCall(s0, 0.0, u, d, r, 10), s0, 1e-9, failures);
    checkClose("very large K: option is worthless, price = 0",
               pricer::priceEuropeanCall(s0, 1e6, u, d, r, 10), 0.0, 1e-12, failures);
    {
        // K below the lowest possible stock price: payoff is S - K in every
        // state, so the price is S0 - K / (1 + R)^N (the lower bound is attained)
        double lowK = 10.0;
        checkClose("K below all terminal prices: S0 - K/(1+R)^N",
                   pricer::priceEuropeanCall(s0, lowK, u, d, r, 10),
                   s0 - lowK / std::pow(1.0 + r, 10), 1e-9, failures);
    }

    // Bounds max(S0 - K/(1+R)^N, 0) <= price <= S0 on a grid of parameters
    std::vector<double> gridK{0.0, 80.0, 100.0, 120.0, 300.0};
    std::vector<double> gridR{-0.02, 0.0, 0.01, 0.04};
    std::vector<int> gridN{1, 5, 20, 200};
    int insideBounds = 0;
    int gridTotal = 0;
    for (const auto &strike : gridK)
    {
        for (const auto &rate : gridR)
        {
            for (const auto &periods : gridN)
            {
                double price = pricer::priceEuropeanCall(s0, strike, u, d, rate, periods);
                double lower = s0 - strike / std::pow(1.0 + rate, periods);
                lower = lower > 0.0 ? lower : 0.0;
                ++gridTotal;
                if (price >= lower - 1e-9 && price <= s0 + 1e-9)
                {
                    ++insideBounds;
                }
            }
        }
    }
    checkTrue("price within no-arbitrage bounds on " + std::to_string(insideBounds) + "/"
                  + std::to_string(gridTotal) + " grid points",
              insideBounds == gridTotal, failures);

    std::println("--- Monotonicity ---");
    {
        bool decreasingInK = true;
        double previous = pricer::priceEuropeanCall(s0, 0.0, u, d, r, 10);
        for (int strike = 5; strike <= 200; strike += 5)
        {
            double price = pricer::priceEuropeanCall(s0, strike, u, d, r, 10);
            if (price > previous + 1e-12)
            {
                decreasingInK = false;
            }
            previous = price;
        }
        checkTrue("price is non-increasing in K", decreasingInK, failures);

        bool increasingInR = true;
        previous = pricer::priceEuropeanCall(s0, k, u, d, -0.04, 10);
        for (int step = -3; step <= 4; ++step)
        {
            double price = pricer::priceEuropeanCall(s0, k, u, d, 0.01 * step, 10);
            if (price < previous - 1e-12)
            {
                increasingInR = false;
            }
            previous = price;
        }
        checkTrue("price is non-decreasing in R", increasingInR, failures);
    }

    std::println("");
    if (failures == 0)
    {
        std::println("All checks passed.");
    }
    else
    {
        std::println("{} check(s) FAILED.", failures);
    }
    return failures == 0 ? 0 : 1;
}
