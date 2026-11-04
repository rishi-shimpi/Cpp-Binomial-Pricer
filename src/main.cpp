#include "binomial.hpp"

#include <print>
#include <vector>

int main()
{
    // Temporary hard-coded check of the model before the menu exists.
    // Reference values for S0 = K = 100, U = 0.05, D = -0.05, R = 0.01:
    // N = 1: 2.9703, N = 2: 3.6173, N = 10: 11.8186, N = 50: 40.1445
    std::vector<int> testPeriods{1, 2, 10, 50};
    for (int periods : testPeriods)
    {
        std::println("N = {:2}: price = {:.4f}", periods,
                     pricer::priceEuropeanCall(100.0, 100.0, 0.05, -0.05, 0.01, periods));
    }
    return 0;
}
