// Parameter sweeps for the experiments in the report (no menu involved).
// Prints one CSV table to the standard output; redirect it into a file:
//     build/sweep > analysis/sweep.csv
// Columns: experiment, x (the parameter being varied), price, q, extra
// ("extra" is an experiment-specific second quantity, see below).

#include "binomial.hpp"

#include <cmath>
#include <print>

int main()
{
    // Baseline: default parameters from the project sheet
    const double s0 = 100.0;
    const double k = 100.0;
    const double u = 0.05;
    const double d = -0.05;
    const double r = 0.01;
    const int n = 10;

    std::println("experiment,x,price,q,extra");

    // 1) Strike K. extra = lower bound max(S0 - K/(1+R)^N, 0)
    for (int step = 0; step <= 200; ++step)
    {
        double strike = 1.0 * step;
        double lower = s0 - strike / std::pow(1.0 + r, n);
        lower = lower > 0.0 ? lower : 0.0;
        std::println("strike,{},{},{},{}", strike,
                     pricer::priceEuropeanCall(s0, strike, u, d, r, n),
                     pricer::riskNeutralProbability(u, d, r), lower);
    }

    // 2) Interest rate R across the whole arbitrage-free range D < R < U.
    //    extra = price of the at-the-money call with N = 1
    for (int step = 1; step < 200; ++step)
    {
        double rate = d + (u - d) * step / 200.0;
        std::println("rate,{},{},{},{}", rate,
                     pricer::priceEuropeanCall(s0, k, u, d, rate, n),
                     pricer::riskNeutralProbability(u, d, rate),
                     pricer::priceEuropeanCall(s0, k, u, d, rate, 1));
    }

    // 3) Spread U - D with a symmetric tree U = s, D = -s (s > R required).
    //    extra = annualised volatility if one period is one month, s * sqrt(12)
    for (int step = 2; step <= 60; ++step)
    {
        double s = 0.005 * step;
        if (s <= r)
        {
            continue;
        }
        std::println("spread,{},{},{},{}", 2.0 * s,
                     pricer::priceEuropeanCall(s0, k, s, -s, r, n),
                     pricer::riskNeutralProbability(s, -s, r), s * std::sqrt(12.0));
    }

    // 4) Number of periods N with fixed per-period parameters.
    //    extra = same with R = 0 (no discounting effect on the strike)
    for (int periods = 1; periods <= 300; ++periods)
    {
        std::println("periods,{},{},{},{}", periods,
                     pricer::priceEuropeanCall(s0, k, u, d, r, periods),
                     pricer::riskNeutralProbability(u, d, r),
                     pricer::priceEuropeanCall(s0, k, u, d, 0.0, periods));
    }

    // 5) Number of periods N for a fixed maturity of T = 1 year: the period
    //    length is dt = T / N, and the rates are scaled with dt
    //    (Cox-Ross-Rubinstein: 1 + U = exp(sigma sqrt(dt)), 1 + D = 1 / (1 + U),
    //    1 + R = exp(r dt)). extra = explicit-formula price (cross-check).
    const double sigma = 0.2;   // annual volatility
    const double rAnnual = 0.05; // continuously compounded annual rate
    for (int periods = 1; periods <= 500; ++periods)
    {
        double dt = 1.0 / periods;
        double up = std::exp(sigma * std::sqrt(dt)) - 1.0;
        double down = std::exp(-sigma * std::sqrt(dt)) - 1.0;
        double rate = std::exp(rAnnual * dt) - 1.0;
        std::println("scaled,{},{},{},{}", periods,
                     pricer::priceEuropeanCall(s0, k, up, down, rate, periods),
                     pricer::riskNeutralProbability(up, down, rate),
                     pricer::priceEuropeanCallExplicit(s0, k, up, down, rate, periods));
    }

    return 0;
}
