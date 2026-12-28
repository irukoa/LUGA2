#ifndef LUGA2_ExtrapolationIntegration_CH
#define LUGA2_ExtrapolationIntegration_CH

#include <stddef.h>

/**
 * @brief Computes the normalized integral (mean value) of a function on a
 * uniform grid on the interval [a, b] using extrapolated quadrature.
 *
 * @details
 * LUGA2_EINT computes the normalized integral (mean value) of a function over a
 * uniform grid on the interval [a, b]:
 *
 *     I = (1 / (b - a)) * ∫_a^b f(x) dx.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * The input array represents samples of a function evaluated on a uniform
 * grid:
 *
 *     x_i = a + (i - 1) * h,   i = 1, ..., N;
 *     h   = (b - a) / (N - 1),
 *
 * with:
 *
 *     Array[i - 1] = f(x_i).
 *
 * The method is based on a Richardson extrapolation scheme (Romberg-type
 * integration generalized to arbitrary refinement bases).
 *
 * -------------------------------------------------------------------------
 * REFINEMENT BASE (Base)
 * -------------------------------------------------------------------------
 *
 * The argument Base controls the extrapolation structure:
 *
 * - Base = p, where p is a prime number.
 * - If Base is not provided or invalid, Base = 2 is used. A Base larger than
 *   N - 1 cannot divide N - 1 and is invalid.
 *
 * The convergence behavior depends on the factorization of (N - 1):
 *
 *     N - 1 = p^(n_p) * k,   with p not dividing k,
 *
 * the extrapolation can be performed to level n_p using base p.
 * The achievable convergence order increases with n_p.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * If the function f is sufficiently smooth, the expected error scales as:
 *
 *     O(h^(2 * (n_p + 1))),
 *
 * where n_p is the highest exponent of the base actually used (Base, or 2
 * when Base is invalid) dividing (N - 1).
 *
 * The arithmetic is that of the type. The endpoint average is formed from
 * the halves of its ends and cannot overflow, and every trapezoidal level
 * is extrapolated only while it stays in range: a level whose partial sums
 * leave the range ends the refinement, and the sum it saturated at is the
 * answer, with the sign of the terms that produced it, rather than the NaN
 * that the difference of two saturated levels would give. A sampled NaN makes
 * its level NaN, and that NaN is the answer.
 *
 * -------------------------------------------------------------------------
 * NOTES
 * -------------------------------------------------------------------------
 *
 * - The algorithm requires a uniform grid including both endpoints.
 * - Larger powers of Base dividing (N - 1) improve convergence.
 * - This method generalizes classical Romberg integration (Base = 2).
 *
 * @param[in] Count
 *     Number of samples in Array. It must not exceed HUGE(0_C_SIZE_T).
 *
 * @param[in] Array
 *     Function values f(x_i) sampled on a uniform grid. Must not be NULL and
 *     must contain Count elements; may be NULL when Count is zero.
 *
 * @param[in] Base
 *     Extrapolation base. Must be a prime number.
 *     If invalid, a default value of 2 is used.
 *
 * @return
 *     Approximated value of the normalized integral.
 */
double LUGA2_EINT(const size_t Count,
                  const double Array[Count],
                  const size_t Base);

/**
 * @brief Computes the normalized integral (mean value) of a function on a
 * uniform grid on the interval [a, b] using extrapolated quadrature, in
 * parallel.
 *
 * @details
 * OpenMP version of LUGA2_EINT(): the same normalized integral computed with
 * the same extrapolation sequence:
 *
 *     I = (1 / (b - a)) * ∫_a^b f(x) dx.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * The trapezoidal sums of every refinement level are accumulated by the
 * threads of the current team in an OpenMP reduction, and the extrapolation
 * table is then built serially.
 *
 * @param[in] Count
 *     Number of samples in Array. It must not exceed HUGE(0_C_SIZE_T).
 *
 * @param[in] Array
 *     Function values f(x_i) sampled on a uniform grid. Must not be NULL and
 *     must contain Count elements; may be NULL when Count is zero.
 *
 * @param[in] Base
 *     Extrapolation base. Must be a prime number.
 *     If invalid, a default value of 2 is used.
 *
 * @return
 *     Approximated value of the normalized integral.
 *
 * @see LUGA2_EINT
 */
double LUGA2_EINT_P(const size_t Count,
                    const double Array[Count],
                    const size_t Base);

/**
 * @brief Richardson extrapolation of a sequence of step-size dependent
 * approximations.
 *
 * @details
 * Computes the extrapolated value of a quantity A from a sequence of
 * approximations whose error admits a power-law expansion in the step size.
 *
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * Let A be a quantity and A_0(h) a family of approximations to it which
 * admits the asymptotic expansion
 *
 *     A = A_0(h) + sum_{k = 1}^{inf} a_k * h^(ExponentFactor * k),
 *
 * with coefficients a_k independent of h. Given the Count values
 *
 *     Approximations[i - 1] = A_0(h / StepDivisor^(i - 1)),
 *     i = 1, ..., Count,
 *
 * where Approximations[0] uses the reference step h, the routine returns the
 * value obtained by eliminating the first Count - 1 powers of the expansion,
 * an approximation of A whose error is of order h^(ExponentFactor * Count)
 * when the expansion holds.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * The triangular Richardson table is built in place. With
 *
 *     Beta = StepDivisor^ExponentFactor,
 *
 * the error term of power ExponentFactor * k scales by the factor Beta^(-k)
 * between Approximations[j - 1] and Approximations[j], so the level i
 * combines the two entries of the previous level as
 *
 *     Work[j - 1] = (Work[j - 1] - Work[j] * Beta^(i - 1)) /
 *     (1 - Beta^(i - 1)).
 *
 * Each level removes one power and shortens the table by one entry; after
 * Count - 1 levels Work[0] is the answer. The routine performs O(Count^2)
 * operations and uses O(Count) stack storage.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * The table removes the powers ExponentFactor, 2 * ExponentFactor, ...,
 * (Count - 1) * ExponentFactor of the expansion exactly, and the error which
 * remains is the first term left, of order h^(ExponentFactor * Count) when the
 * expansion holds. The arithmetic is that of the type: if a power of Beta is
 * non-positive or not finite, the table is abandoned and the answer is NaN.
 * If a table entry is not finite, the table is abandoned and that entry is
 * returned as it is: an overflow therefore appears as an infinity of the
 * same sign.
 *
 * -------------------------------------------------------------------------
 * NOTES
 * -------------------------------------------------------------------------
 *
 * - The routine returns NaN when StepDivisor or ExponentFactor is not finite,
 *   when StepDivisor <= DBL_EPSILON, when |ExponentFactor| <= DBL_EPSILON,
 *   when StepDivisor^ExponentFactor is not finite or not positive, when
 *   |StepDivisor^ExponentFactor - 1| <= DBL_EPSILON, when any entry of
 *   Approximations is not finite, or when a power of Beta is non-positive or
 *   not finite.
 * - If a table entry is not finite, the table is abandoned and that entry is
 *   returned as it is: an overflow therefore yields an infinity rather than
 *   NaN.
 * - A zero Count or NULL Approximations returns 0 before any parameter is
 *   validated; a single approximation is returned unchanged when the
 *   parameters are accepted and the approximation is finite.
 * - StepDivisor > 1 is the usual refinement ratio; StepDivisor < 1 is
 *   accepted, and StepDivisor = 1 is rejected.
 * - ExponentFactor may be negative, in which case the error terms of the
 *   expansion grow as h approaches zero.
 * - The routine keeps no global state: concurrent calls are safe.
 *
 * @param[in] Count
 *     Number of approximations in Approximations. It must not exceed
 *     HUGE(0_C_SIZE_T).
 *
 * @param[in] Approximations
 *     Approximations of A on the refinement sequence, in order from the
 *     reference step h. Must contain Count elements; may be NULL, in which
 *     case the result is 0.
 *
 * @param[in] StepDivisor
 *     Ratio between the step sizes of consecutive approximations. Must be
 *     finite and greater than DBL_EPSILON; StepDivisor = 1 is a rejection.
 *
 * @param[in] ExponentFactor
 *     Power of the step size in the error expansion. Must be finite and have
 *     |ExponentFactor| > DBL_EPSILON; it may be negative.
 *
 * @return
 *     The extrapolated value, 0 when Approximations is NULL or Count is
 *     zero, NaN when a parameter is rejected, an approximation is not
 *     finite, or a power of Beta is non-positive or not finite, or the
 *     non-finite table entry when the table is abandoned.
 */
double LUGA2_ExtrapolationDriver(const size_t Count,
                                 const double Approximations[Count],
                                 const double StepDivisor,
                                 const double ExponentFactor);

#endif
