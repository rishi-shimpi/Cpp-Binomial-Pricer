#ifndef BINOMIAL_H
#define BINOMIAL_H

namespace pricer
{

/**
 * Check the no-arbitrage condition D < R < U of the binomial model.
 *
 * @param up The up rate U per period (the stock is multiplied by 1 + U).
 * @param down The down rate D per period (the stock is multiplied by 1 + D).
 * @param rate The risk-free interest rate R per period.
 * @return true if D < R < U holds, false otherwise.
 */
bool isArbitrageFree(double up, double down, double rate);

/**
 * Compute the risk-neutral probability of an up-move, q = (R - D) / (U - D).
 * The value lies strictly between 0 and 1 only if the model is arbitrage-free,
 * so call isArbitrageFree() first.
 *
 * @param up The up rate U per period.
 * @param down The down rate D per period.
 * @param rate The risk-free interest rate R per period.
 * @return The risk-neutral probability q.
 */
double riskNeutralProbability(double up, double down, double rate);

/**
 * Compute the stock price after n periods with i up-moves and n - i
 * down-moves, S(n, i) = S0 (1 + U)^i (1 + D)^(n - i).
 *
 * @param spot The current stock price S0.
 * @param up The up rate U per period.
 * @param down The down rate D per period.
 * @param n The number of elapsed periods (n >= 0).
 * @param i The number of up-moves (0 <= i <= n).
 * @return The stock price S(n, i).
 */
double stockPrice(double spot, double up, double down, int n, int i);

/**
 * Compute the payoff of a European call option at expiry, max(S - K, 0).
 *
 * @param spot The stock price S at expiry.
 * @param strike The strike price K.
 * @return The payoff max(S - K, 0).
 */
double callPayoff(double spot, double strike);

/**
 * Price a European call option in the binomial model by backward induction.
 * Only a single vector of length N + 1 is stored: it starts with the payoffs
 * at time N and is overwritten in place, one time step at a time, until its
 * first entry holds the value H(0, 0) at the root of the tree.
 * The caller must make sure that the model is arbitrage-free.
 *
 * @param spot The current stock price S0 (> 0).
 * @param strike The strike price K (>= 0).
 * @param up The up rate U per period (> -1).
 * @param down The down rate D per period (> -1).
 * @param rate The risk-free interest rate R per period (> -1).
 * @param periods The number of periods N until expiry (>= 1).
 * @return The fair (no-arbitrage) price H(0, 0) of the call at time 0.
 */
double priceEuropeanCall(double spot, double strike, double up,
                         double down, double rate, int periods);

/**
 * Price a European call option in the binomial model with the explicit
 * formula H(0, 0) = (1 + R)^(-N) sum_i C(N, i) q^i (1 - q)^(N - i) H(N, i).
 * The binomial weights are evaluated in logarithmic form (via std::lgamma)
 * so that they neither overflow nor underflow for large N. This function is
 * independent of the backward induction and serves as a cross-check.
 * The caller must make sure that the model is arbitrage-free.
 *
 * @param spot The current stock price S0 (> 0).
 * @param strike The strike price K (>= 0).
 * @param up The up rate U per period (> -1).
 * @param down The down rate D per period (> -1).
 * @param rate The risk-free interest rate R per period (> -1).
 * @param periods The number of periods N until expiry (>= 1).
 * @return The fair (no-arbitrage) price of the call at time 0.
 */
double priceEuropeanCallExplicit(double spot, double strike, double up,
                                 double down, double rate, int periods);

} // namespace pricer

#endif
