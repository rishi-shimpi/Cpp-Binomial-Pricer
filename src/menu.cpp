#include "menu.hpp"
#include "binomial.hpp"

#include <cmath>
#include <iostream>
#include <print>
#include <string>

namespace pricer
{

// Default parameters from the project sheet
const double defaultSpot = 100.0;
const double defaultStrike = 100.0;
const double defaultUp = 0.05;
const double defaultDown = -0.05;
const double defaultRate = 0.01;
const int defaultPeriods = 10;

// Upper bound for N: backward induction needs about N^2 / 2 updates, so
// N = 10000 still takes well under a second, while much larger N would make
// the program appear to hang (and the stock prices could overflow).
const int maxPeriods = 10000;

// Menu entries
const int choiceQuit = 0;
const int choiceCompute = 7;
const int choiceCompare = 8;
const int choiceReset = 9;

/**
 * Check whether a character is a decimal digit '0' to '9'.
 *
 * @param c The character to check.
 * @return true if c is a digit, false otherwise.
 */
bool isDigit(char c)
{
    return c >= '0' && c <= '9';
}

/**
 * Remove leading and trailing spaces, tabs and carriage returns.
 *
 * @param text The text to trim.
 * @return A copy of the text without surrounding whitespace.
 */
std::string trim(const std::string &text)
{
    std::size_t first = 0;
    while (first < text.length() && (text[first] == ' ' || text[first] == '\t' || text[first] == '\r'))
    {
        ++first;
    }
    std::size_t last = text.length();
    while (last > first && (text[last - 1] == ' ' || text[last - 1] == '\t' || text[last - 1] == '\r'))
    {
        --last;
    }
    return text.substr(first, last - first);
}

bool parseDouble(const std::string &text, double &value)
{
    const std::string s = trim(text);
    std::size_t pos = 0;

    // optional sign
    double sign = 1.0;
    if (pos < s.length() && (s[pos] == '+' || s[pos] == '-'))
    {
        sign = (s[pos] == '-') ? -1.0 : 1.0;
        ++pos;
    }

    // All digits are collected into one whole number (the mantissa); the
    // decimal point only shifts the power of ten. Dividing once at the end
    // gives the correctly rounded result for ordinary inputs like 0.05.
    double mantissa = 0.0;
    int digitCount = 0;
    int fractionDigits = 0;
    while (pos < s.length() && isDigit(s[pos]))
    {
        mantissa = 10.0 * mantissa + (s[pos] - '0');
        ++digitCount;
        ++pos;
    }
    if (pos < s.length() && s[pos] == '.')
    {
        ++pos;
        while (pos < s.length() && isDigit(s[pos]))
        {
            mantissa = 10.0 * mantissa + (s[pos] - '0');
            ++digitCount;
            ++fractionDigits;
            ++pos;
        }
    }
    if (digitCount == 0)
    {
        return false; // no digits at all, e.g. "", "abc", "-", "."
    }

    // optional exponent, e.g. "1e-3"
    int exponent = 0;
    if (pos < s.length() && (s[pos] == 'e' || s[pos] == 'E'))
    {
        ++pos;
        int exponentSign = 1;
        if (pos < s.length() && (s[pos] == '+' || s[pos] == '-'))
        {
            exponentSign = (s[pos] == '-') ? -1 : 1;
            ++pos;
        }
        int exponentDigits = 0;
        while (pos < s.length() && isDigit(s[pos]))
        {
            exponent = 10 * exponent + (s[pos] - '0');
            ++exponentDigits;
            ++pos;
        }
        if (exponentDigits == 0 || exponentDigits > 3)
        {
            return false; // "1e" or absurd exponents like "1e99999"
        }
        exponent *= exponentSign;
    }

    if (pos != s.length())
    {
        return false; // trailing characters, e.g. "12abc" or "1.2.3"
    }

    int power = exponent - fractionDigits;
    double result = (power >= 0) ? mantissa * std::pow(10.0, power)
                                 : mantissa / std::pow(10.0, -power);
    result *= sign;
    if (!std::isfinite(result))
    {
        return false; // e.g. "1e400" overflows to infinity
    }
    value = result;
    return true;
}

bool parseInt(const std::string &text, int &value)
{
    const std::string s = trim(text);
    std::size_t pos = 0;
    int sign = 1;
    if (pos < s.length() && (s[pos] == '+' || s[pos] == '-'))
    {
        sign = (s[pos] == '-') ? -1 : 1;
        ++pos;
    }
    if (pos == s.length() || s.length() - pos > 9)
    {
        return false; // no digits, or too many to fit safely into an int
    }
    int result = 0;
    for (; pos < s.length(); ++pos)
    {
        if (!isDigit(s[pos]))
        {
            return false;
        }
        result = 10 * result + (s[pos] - '0');
    }
    value = sign * result;
    return true;
}

bool readLine(const std::string &prompt, std::string &line)
{
    std::print("{}", prompt);
    std::getline(std::cin, line);
    return !std::cin.fail();
}

bool readBoundedDouble(const std::string &prompt, double lowerBound,
                       bool boundIncluded, double &value)
{
    std::string line;
    while (readLine(prompt, line))
    {
        double candidate = 0.0;
        if (!parseDouble(line, candidate))
        {
            std::println("  Invalid input \"{}\": please enter a number (e.g. 100 or -0.05).", trim(line));
        }
        else if (candidate < lowerBound || (!boundIncluded && candidate == lowerBound))
        {
            std::println("  Invalid value: it must be {} {}.", boundIncluded ? ">=" : ">", lowerBound);
        }
        else
        {
            value = candidate;
            return true;
        }
    }
    return false; // end of input
}

bool readBoundedInt(const std::string &prompt, int minValue, int maxValue, int &value)
{
    std::string line;
    while (readLine(prompt, line))
    {
        int candidate = 0;
        if (!parseInt(line, candidate))
        {
            std::println("  Invalid input \"{}\": please enter a whole number.", trim(line));
        }
        else if (candidate < minValue || candidate > maxValue)
        {
            std::println("  Invalid value: it must be between {} and {}.", minValue, maxValue);
        }
        else
        {
            value = candidate;
            return true;
        }
    }
    return false; // end of input
}

void printMenu(double spot, double strike, double up, double down,
               double rate, int periods)
{
    std::println("");
    std::println("Current parameters:");
    std::println("  [1] Current price      S0 : {:>12.4f}", spot);
    std::println("  [2] Strike price       K  : {:>12.4f}", strike);
    std::println("  [3] Up rate            U  : {:>12.4f}", up);
    std::println("  [4] Down rate          D  : {:>12.4f}", down);
    std::println("  [5] Interest rate      R  : {:>12.4f}", rate);
    std::println("  [6] Number of periods  N  : {:>7}", periods);
    std::println("Actions:");
    std::println("  [7] Compute option price");
    std::println("  [8] Compare with explicit formula");
    std::println("  [9] Reset all parameters to defaults");
    std::println("  [0] Quit");
}

bool checkNoArbitrage(double up, double down, double rate)
{
    if (isArbitrageFree(up, down, rate))
    {
        return true;
    }
    std::println("The model is not arbitrage-free: it requires D < R < U, but");
    std::println("D = {:.4f}, R = {:.4f}, U = {:.4f}.", down, rate, up);
    if (up <= down)
    {
        std::println("The up rate U must be larger than the down rate D.");
    }
    else if (rate >= up)
    {
        std::println("R >= U: selling the stock short and investing the proceeds in the bank");
        std::println("account is a risk-free profit, since the bank grows at least as fast as the stock.");
    }
    else
    {
        std::println("R <= D: borrowing from the bank to buy the stock is a risk-free profit,");
        std::println("since the stock grows at least as fast as the loan.");
    }
    std::println("Please change U, D or R. No price was computed.");
    return false;
}

void computeAndPrintPrice(double spot, double strike, double up, double down,
                          double rate, int periods)
{
    if (!checkNoArbitrage(up, down, rate))
    {
        return;
    }
    double price = priceEuropeanCall(spot, strike, up, down, rate, periods);
    double q = riskNeutralProbability(up, down, rate);
    if (!std::isfinite(price))
    {
        std::println("The price is too large to represent (the stock price overflows).");
        std::println("Please choose a smaller U or N.");
        return;
    }
    std::println("Fair price of the European call: {:.4f} (risk-neutral probability q = {:.4f})",
                 price, q);
}

void compareMethods(double spot, double strike, double up, double down,
                    double rate, int periods)
{
    if (!checkNoArbitrage(up, down, rate))
    {
        return;
    }
    double backward = priceEuropeanCall(spot, strike, up, down, rate, periods);
    double explicitPrice = priceEuropeanCallExplicit(spot, strike, up, down, rate, periods);
    std::println("Backward induction : {:.10f}", backward);
    std::println("Explicit formula   : {:.10f}", explicitPrice);
    std::println("Difference         : {:.3e}", backward - explicitPrice);
}

int runMenu()
{
    // Approach (a) from the project sheet: one variable per parameter,
    // each with its natural type (N is an int).
    double spot = defaultSpot;
    double strike = defaultStrike;
    double up = defaultUp;
    double down = defaultDown;
    double rate = defaultRate;
    int periods = defaultPeriods;

    std::println("European call option pricer (binomial model)");

    // Each read returns false at the end of the input (Ctrl-D);
    // inputOk then ends the loop cleanly.
    bool inputOk = true;
    bool quit = false;
    while (inputOk && !quit)
    {
        printMenu(spot, strike, up, down, rate, periods);
        int choice = 0;
        inputOk = readBoundedInt("Select an option: ", 0, 9, choice);
        if (!inputOk)
        {
            break;
        }

        if (choice == choiceQuit)
        {
            quit = true;
        }
        else if (choice == 1)
        {
            inputOk = readBoundedDouble("New current price S0 (> 0): ", 0.0, false, spot);
        }
        else if (choice == 2)
        {
            inputOk = readBoundedDouble("New strike price K (>= 0): ", 0.0, true, strike);
        }
        else if (choice == 3)
        {
            inputOk = readBoundedDouble("New up rate U (> -1): ", -1.0, false, up);
        }
        else if (choice == 4)
        {
            inputOk = readBoundedDouble("New down rate D (> -1): ", -1.0, false, down);
        }
        else if (choice == 5)
        {
            inputOk = readBoundedDouble("New interest rate R (> -1): ", -1.0, false, rate);
        }
        else if (choice == 6)
        {
            inputOk = readBoundedInt("New number of periods N (1 to " + std::to_string(maxPeriods) + "): ",
                                     1, maxPeriods, periods);
        }
        else if (choice == choiceCompute)
        {
            computeAndPrintPrice(spot, strike, up, down, rate, periods);
        }
        else if (choice == choiceCompare)
        {
            compareMethods(spot, strike, up, down, rate, periods);
        }
        else if (choice == choiceReset)
        {
            spot = defaultSpot;
            strike = defaultStrike;
            up = defaultUp;
            down = defaultDown;
            rate = defaultRate;
            periods = defaultPeriods;
            std::println("All parameters reset to their default values.");
        }
    }

    if (!inputOk)
    {
        std::println("");
        std::println("End of input reached.");
    }
    std::println("Goodbye.");
    return 0;
}

} // namespace pricer
