#ifndef MENU_H
#define MENU_H

#include <string>

namespace pricer
{

/**
 * Convert a piece of text into a floating-point number. The whole text
 * (apart from leading and trailing whitespace) must be a number of the form
 * [+-]digits[.digits][e[+-]digits], e.g. "100", "-0.05", ".5" or "2.5e-3".
 * Unlike std::cin >> value, trailing characters such as in "12abc" are
 * rejected instead of being silently left in the input.
 *
 * @param text The text to convert.
 * @param value Receives the converted number if the conversion succeeds;
 *              left unchanged otherwise.
 * @return true if the text is a valid, finite number, false otherwise.
 */
bool parseDouble(const std::string &text, double &value);

/**
 * Convert a piece of text into an integer. The whole text (apart from
 * leading and trailing whitespace) must consist of an optional sign followed
 * by at most nine digits, so that the result always fits into an int.
 *
 * @param text The text to convert.
 * @param value Receives the converted integer if the conversion succeeds;
 *              left unchanged otherwise.
 * @return true if the text is a valid integer, false otherwise.
 */
bool parseInt(const std::string &text, int &value);

/**
 * Print a prompt and read one entire line from the standard input.
 *
 * @param prompt The text shown to the user before reading.
 * @param line Receives the line that was read (without the newline).
 * @return true if a line was read, false if the end of the input was
 *         reached (e.g. the user pressed Ctrl-D).
 */
bool readLine(const std::string &prompt, std::string &line);

/**
 * Ask for a real number until the user enters a valid value that is greater
 * than (or, if allowed, equal to) a given lower bound.
 *
 * @param prompt The text shown to the user before each attempt.
 * @param lowerBound The smallest admissible value.
 * @param boundIncluded true if the value may equal lowerBound, false if it
 *                      must be strictly larger.
 * @param value Receives the accepted value.
 * @return true once a valid value was read, false if the end of the input
 *         was reached first.
 */
bool readBoundedDouble(const std::string &prompt, double lowerBound,
                       bool boundIncluded, double &value);

/**
 * Ask for an integer until the user enters a value within [minValue, maxValue].
 *
 * @param prompt The text shown to the user before each attempt.
 * @param minValue The smallest admissible value.
 * @param maxValue The largest admissible value.
 * @param value Receives the accepted value.
 * @return true once a valid value was read, false if the end of the input
 *         was reached first.
 */
bool readBoundedInt(const std::string &prompt, int minValue, int maxValue, int &value);

/**
 * Print the current parameters and the list of available actions.
 *
 * @param spot The current stock price S0.
 * @param strike The strike price K.
 * @param up The up rate U per period.
 * @param down The down rate D per period.
 * @param rate The risk-free interest rate R per period.
 * @param periods The number of periods N.
 */
void printMenu(double spot, double strike, double up, double down,
               double rate, int periods);

/**
 * Check the no-arbitrage condition D < R < U and, if it is violated, print
 * an explanation of which inequality fails and why that allows arbitrage.
 *
 * @param up The up rate U per period.
 * @param down The down rate D per period.
 * @param rate The risk-free interest rate R per period.
 * @return true if the model is arbitrage-free, false otherwise.
 */
bool checkNoArbitrage(double up, double down, double rate);

/**
 * Price the European call by backward induction and print the result
 * together with the risk-neutral probability q. Nothing is priced if the
 * no-arbitrage condition is violated.
 *
 * @param spot The current stock price S0.
 * @param strike The strike price K.
 * @param up The up rate U per period.
 * @param down The down rate D per period.
 * @param rate The risk-free interest rate R per period.
 * @param periods The number of periods N.
 */
void computeAndPrintPrice(double spot, double strike, double up, double down,
                          double rate, int periods);

/**
 * Price the European call with both backward induction and the explicit
 * formula and print both values and their difference (a built-in sanity check).
 *
 * @param spot The current stock price S0.
 * @param strike The strike price K.
 * @param up The up rate U per period.
 * @param down The down rate D per period.
 * @param rate The risk-free interest rate R per period.
 * @param periods The number of periods N.
 */
void compareMethods(double spot, double strike, double up, double down,
                    double rate, int periods);

/**
 * Run the interactive menu loop: start with the default parameters, let the
 * user change them and compute prices, until they choose to quit or the
 * input ends.
 *
 * @return The exit code for main (0 on a clean exit).
 */
int runMenu();

} // namespace pricer

#endif
