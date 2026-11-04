#include "binomial.hpp"

#include <cmath>
#include <vector>

namespace pricer
{

bool isArbitrageFree(double up, double down, double rate)
{
    return down < rate && rate < up;
}

double riskNeutralProbability(double up, double down, double rate)
{
    return (rate - down) / (up - down);
}

double stockPrice(double spot, double up, double down, int n, int i)
{
    return spot * std::pow(1.0 + up, i) * std::pow(1.0 + down, n - i);
}

double callPayoff(double spot, double strike)
{
    auto diff = spot - strike;
    return diff > 0.0 ? diff : 0.0;
}

double priceEuropeanCall(double spot, double strike, double up,
                         double down, double rate, int periods)
{
    const double q = riskNeutralProbability(up, down, rate);
    const double discount = 1.0 / (1.0 + rate);

    // values[i] holds H(n, i) for the current time step n.
    // Start at expiry, n = N, with the payoffs H(N, i), i = 0, ..., N.
    std::vector<double> values(periods + 1);
    for (int i = 0; i <= periods; ++i)
    {
        values[i] = callPayoff(stockPrice(spot, up, down, periods, i), strike);
    }

    // Step backwards through the tree. At step n, entry i only needs the
    // old entries i and i + 1. Updating in increasing order of i overwrites
    // entry i only after it has been used, while entry i + 1 still holds the
    // value from time n + 1, so a single vector is enough.
    for (int n = periods - 1; n >= 0; --n)
    {
        for (int i = 0; i <= n; ++i)
        {
            values[i] = discount * (q * values[i + 1] + (1.0 - q) * values[i]);
        }
    }

    return values[0];
}

double priceEuropeanCallExplicit(double spot, double strike, double up,
                                 double down, double rate, int periods)
{
    const double q = riskNeutralProbability(up, down, rate);
    const double logQ = std::log(q);
    const double log1mQ = std::log(1.0 - q);
    // log of N!, reused for every binomial coefficient
    const double logFactN = std::lgamma(periods + 1.0);

    double sum = 0.0;
    for (int i = 0; i <= periods; ++i)
    {
        double payoff = callPayoff(stockPrice(spot, up, down, periods, i), strike);
        if (payoff == 0.0)
        {
            continue; // out of the money, contributes nothing
        }
        // log of C(N, i) q^i (1 - q)^(N - i)
        double logWeight = logFactN - std::lgamma(i + 1.0) - std::lgamma(periods - i + 1.0)
                           + i * logQ + (periods - i) * log1mQ;
        sum += std::exp(logWeight) * payoff;
    }

    return sum / std::pow(1.0 + rate, periods);
}

} // namespace pricer
