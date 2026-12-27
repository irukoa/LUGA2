#ifndef FunctionalOptimizationAlgorithms_CH
#define FunctionalOptimizationAlgorithms_CH

#include <stdbool.h>
#include <stddef.h>

/*
 * C size_t arguments reach the Fortran implementation as integer(C_SIZE_T).
 * A value above HUGE(0_C_SIZE_T) arrives as a negative integer: Dimension is
 * then treated like 0 (a no-op) and MaxIterations like 0 (a rejection), before
 * any array view is formed. See "C size_t arguments" in README.md.
 */

/**
 * @brief Objective function signature, as called by C.
 *
 * @details
 * Evaluates the objective at a point of R^Dimension, a real vector of
 * arbitrary length, whose value is consumed through its sign, its magnitude,
 * or both. It is the only assumption the algorithms make about the function
 * they work on.
 *
 * - EvaluationPoint addresses Dimension doubles owned by the algorithm: the
 *   memory is valid only for the duration of the call, and must not be
 *   written to.
 * - UserContext is forwarded verbatim, and is whatever the caller supplied,
 *   NULL included.
 * - A NaN value marks a point without a defined objective value: the
 *   algorithms stop and report the absence of an answer.
 * - An infinite value is not a rejection.
 *
 * @param[in] Dimension
 *     Number of components of the point, as passed by the algorithm which
 *     invokes the callback.
 *
 * @param[in] EvaluationPoint
 *     Pointer to Dimension doubles holding the point. It is valid only inside
 *     the callback, and must not be written to.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim by the algorithm which
 *     invokes the callback. May be NULL.
 *
 * @return
 *     Value of the objective at the point.
 *
 * @note
 * - A NULL procedure is a rejection: FOA returns without evaluating it.
 * - The callback runs synchronously, on the calling thread, and only while the
 *   algorithm which requires it is running.
 * - FOA keeps no global state. Concurrent calls are safe provided the callback
 *   is thread-safe.
 */
typedef double
ObjectiveFunctionInterface(const size_t Dimension,
                           const double EvaluationPoint[Dimension],
                           void        *UserContext);

/**
 * @brief Signature of a root-finding procedure on a segment.
 *
 * @details
 * The signature which the root-finding algorithms of the module share.
 *
 * @param[in] Dimension
 *     Number of components of the pivots and of Result. 0 is a valid no-op.
 *
 * @param[in] LeftPivot
 *     Pointer to the Dimension doubles of the first pivot. Must not be NULL.
 *
 * @param[in] RightPivot
 *     Pointer to the Dimension doubles of the second pivot. Must not be NULL.
 *
 * @param[in] ObjectiveFunction
 *     Objective whose sign change is sought. Must not be NULL.
 *
 * @param[in] MaxIterations
 *     Upper bound on the number of iterations. 0 is a rejection.
 *
 * @param[in] Tolerance
 *     Non-negative bound on the stopping quantity of the search, the residual
 *     |f(Result)| for the root finders of the module. A negative or NaN value
 *     is a rejection. An infinite Tolerance is accepted: the first stopping
 *     test is satisfied the first time it is reached.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the search stopped on a condition of its own, and false when
 *     it ran out of iterations, when the objective returned NaN, or when the
 *     call was rejected.
 *
 * @note
 * - Result is filled with NaN before the remaining arguments are validated,
 *   so every rejection leaves it with a defined, "no answer" value.
 * - FOA keeps no global state. Concurrent calls are safe provided
 *   ObjectiveFunction is thread-safe.
 *
 * @see ObjectiveFunctionInterface
 */
typedef bool
RootFindingProcedureInterface(const size_t               Dimension,
                              const double               LeftPivot[Dimension],
                              const double               RightPivot[Dimension],
                              ObjectiveFunctionInterface ObjectiveFunction,
                              const size_t               MaxIterations,
                              const double               Tolerance,
                              double                     Result[Dimension],
                              void                      *UserContext);

/**
 * @brief Signature of a segment minimizer.
 *
 * @details
 * The signature which the minimum-finding algorithms of the module share.
 *
 * @param[in] Dimension
 *     Number of components of the pivots and of Result. 0 is a valid no-op.
 *
 * @param[in] LeftPivot
 *     Pointer to the Dimension doubles of the first pivot. Must not be NULL.
 *
 * @param[in] RightPivot
 *     Pointer to the Dimension doubles of the second pivot. Must not be NULL.
 *
 * @param[in] ObjectiveFunction
 *     Objective whose minimum is sought. Must not be NULL.
 *
 * @param[in] MaxIterations
 *     Upper bound on the number of iterations. 0 is a rejection.
 *
 * @param[in] Tolerance
 *     Non-negative bound on the stopping quantity of the search, the width of
 *     the bracket for the segment minimizers of the module. A negative or NaN
 *     value is a rejection. An infinite Tolerance is accepted: the first
 *     stopping test is satisfied the first time it is reached.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the minimizer reached a stopping rule of its own, and false
 *     when it ran out of iterations, when the objective returned NaN, or when
 *     the call was rejected.
 *
 * @note
 * - Result is filled with NaN before the remaining arguments are validated,
 *   so every rejection leaves it with a defined, "no answer" value.
 * - FOA keeps no global state. Concurrent calls are safe provided
 *   ObjectiveFunction is thread-safe.
 *
 * @see ObjectiveFunctionInterface
 * @see PowellMinimization
 */
typedef bool
MinimizationProcedureInterface(const size_t               Dimension,
                               const double               LeftPivot[Dimension],
                               const double               RightPivot[Dimension],
                               ObjectiveFunctionInterface ObjectiveFunction,
                               const size_t               MaxIterations,
                               const double               Tolerance,
                               double                     Result[Dimension],
                               void                      *UserContext);

/**
 * @brief Locates a sign change of an objective function on the segment which
 * joins two pivots.
 *
 * @details
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * Find the point of the segment x(t) = LeftPivot + t * (RightPivot -
 * LeftPivot), t in [0, 1], at which the objective changes sign. The only
 * assumption is that the pivots lie on opposite sides of zero: neither
 * continuity nor differentiability is required, and the pivots may be given in
 * either order.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Bisection along the segment. Each iteration evaluates the objective at the
 * midpoint of the current bracket, the sum of the halves of its two ends, and
 * keeps the half which still holds the sign change. Two points are evaluated
 * before the first iteration and at most one per iteration after.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * After k halvings the returned point lies within |RightPivot - LeftPivot| /
 * 2^k of a sign change. The search stops at the first of a pivot where the
 * objective vanishes, a NaN value, a residual within Tolerance, a bracket
 * which cannot be halved, and MaxIterations. The return value separates a
 * search which reached one of these from one which ran out of iterations, and
 * Tolerance is a stopping rule and not a promise, so the caller validates
 * Result either way.
 *
 * @param[in] Dimension
 *     Number of components of the pivots and of Result. 0 is a valid no-op.
 *
 * @param[in] LeftPivot
 *     Pointer to the Dimension doubles of the first pivot. Must not be NULL.
 *
 * @param[in] RightPivot
 *     Pointer to the Dimension doubles of the second pivot. Must not be NULL.
 *
 * @param[in] ObjectiveFunction
 *     Objective whose sign change is sought. Must not be NULL.
 *
 * @param[in] MaxIterations
 *     Upper bound on the number of iterations. 0 is a rejection.
 *
 * @param[in] Tolerance
 *     Non-negative bound on the residual |f(Result)|, checked at every
 *     midpoint. A negative or NaN value is a rejection. An infinite Tolerance
 *     is accepted: the first stopping test is satisfied the first time it is
 *     reached.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL and must not overlap either pivot.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the search stopped on a condition of its own, and false when
 *     it ran out of iterations, when the objective returned NaN, or when the
 *     call was rejected.
 *
 * @note
 * - Result is filled with NaN before the remaining arguments are validated,
 *   so every rejection leaves it with a defined, "no answer" value.
 * - Result must not overlap either pivot: the NaN fill runs before the pivots
 *   are read, so an overlapping buffer would be overwritten and the call
 *   would report the absence of an answer.
 * - A NULL pointer is a rejection, and it returns false without evaluating
 *   anything. Dimension = 0 is a no-op: it returns true and writes nothing,
 *   not even the NaN fill.
 * - The caller owns every buffer: the entry point only borrows them for the
 *   duration of the call.
 *
 * @see ObjectiveFunctionInterface
 * @see BrentRootFinding
 */
RootFindingProcedureInterface BisectionRootFinding;

/**
 * @brief Locates the minimum of an objective function on the segment which
 * joins two pivots.
 *
 * @details
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * Find the point of the segment x(t) = LeftPivot + t * (RightPivot -
 * LeftPivot), t in [0, 1], at which the objective is smallest. The only
 * assumption is that the objective is strictly unimodal, which nothing checks:
 * strictly decreasing up to the minimizer and strictly increasing after it, so
 * a plateau above the minimum, including an infinite barrier, is outside the
 * hypothesis. The pivots may be given in either order.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Golden-section search in the parameter t. The bracket holds two interior
 * points, each at a fraction rho = (sqrt(5) - 1) / 2 of its width from an
 * end; the larger one is discarded with the part of the bracket beyond it, so
 * the bracket keeps a fraction rho of its width per iteration, and the point
 * which is kept is not evaluated again. A point of the segment is the convex
 * combination (1 - t) * LeftPivot + t * RightPivot, which lies between the
 * pivots.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * After k iterations the bracket keeps a fraction rho^k of the segment and
 * the returned point is its midpoint, within rho^k * |RightPivot - LeftPivot|
 * / 2 of a minimizer. The search stops at the first of a bracket within
 * Tolerance, a NaN value, a bracket reduced to two coincident points, and
 * MaxIterations, and in the first case the point is within Tolerance / 2 of a
 * minimizer. The return value separates a search which reached one of these
 * from one which ran out of iterations. Tolerance bounds the width of the
 * bracket, not the value, so the caller validates the point.
 *
 * @param[in] Dimension
 *     Number of components of the pivots and of Result. 0 is a valid no-op.
 *
 * @param[in] LeftPivot
 *     Pointer to the Dimension doubles of the first pivot. Must not be NULL.
 *
 * @param[in] RightPivot
 *     Pointer to the Dimension doubles of the second pivot. Must not be NULL.
 *
 * @param[in] ObjectiveFunction
 *     Objective whose minimum is sought. Must not be NULL.
 *
 * @param[in] MaxIterations
 *     Upper bound on the number of iterations. 0 is a rejection.
 *
 * @param[in] Tolerance
 *     Non-negative bound on the width of the bracket. A negative or NaN value
 *     is a rejection. An infinite Tolerance is accepted: the first
 *     stopping test is satisfied the first time it is reached.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL and must not overlap either pivot.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the minimizer reached a stopping rule of its own, and false
 *     when it ran out of iterations, when the objective returned NaN, or when
 *     the call was rejected.
 *
 * @note
 * - Result is filled with NaN before the remaining arguments are validated,
 *   so every rejection leaves it with a defined, "no answer" value.
 * - Result must not overlap either pivot: the NaN fill runs before the pivots
 *   are read, so an overlapping buffer would be overwritten and the call
 *   would report the absence of an answer.
 * - A NULL pointer is a rejection, and it returns false without evaluating
 *   anything. Dimension = 0 is a no-op: it returns true and writes nothing,
 *   not even the NaN fill.
 * - The caller owns every buffer: the entry point only borrows them for the
 *   duration of the call.
 *
 * @see ObjectiveFunctionInterface
 * @see BrentMinimization
 */
MinimizationProcedureInterface GoldenSectionMinimization;

/**
 * @brief Locates a sign change of an objective function on the segment which
 * joins two pivots, faster than bisection on a smooth objective.
 *
 * @details
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * The problem of BisectionRootFinding.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * The Brent method: inverse quadratic interpolation through the three most
 * recent estimates, the secant through the two most recent ones when the first
 * and the third coincide, and bisection of the bracket whenever the
 * interpolated point falls outside it or is not shorter than the step which
 * produced the current estimate. Interpolation is therefore always backed by
 * bisection, and the bracket is halved at least every second iteration. A
 * point of the segment is the convex combination (1 - t) * LeftPivot + t *
 * RightPivot, and the values are compared through their sign.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * The search needs at most twice the iterations of BisectionRootFinding, and
 * far fewer on a smooth objective, where the convergence is superlinear. It
 * stops at the first of a pivot where the objective vanishes, a NaN value, a
 * residual within Tolerance, a bracket which has reached the spacing of the
 * parameter, and MaxIterations. The return value separates a search which
 * reached one of these from one which ran out of iterations, and Tolerance is
 * a stopping rule and not a promise.
 *
 * @param[in] Dimension
 *     Number of components of the pivots and of Result. 0 is a valid no-op.
 *
 * @param[in] LeftPivot
 *     Pointer to the Dimension doubles of the first pivot. Must not be NULL.
 *
 * @param[in] RightPivot
 *     Pointer to the Dimension doubles of the second pivot. Must not be NULL.
 *
 * @param[in] ObjectiveFunction
 *     Objective whose sign change is sought. Must not be NULL.
 *
 * @param[in] MaxIterations
 *     Upper bound on the number of iterations. 0 is a rejection.
 *
 * @param[in] Tolerance
 *     Non-negative bound on the residual |f(Result)|, checked at every
 *     estimate. A negative or NaN value is a rejection. An infinite Tolerance
 *     is accepted: the first stopping test is satisfied the first time it is
 *     reached.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL and must not overlap either pivot.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the search stopped on a condition of its own, and false when
 *     it ran out of iterations, when the objective returned NaN, or when the
 *     call was rejected.
 *
 * @note
 * - Result is filled with NaN before the remaining arguments are validated,
 *   so every rejection leaves it with a defined, "no answer" value.
 * - Result must not overlap either pivot: the NaN fill runs before the pivots
 *   are read, so an overlapping buffer would be overwritten and the call
 *   would report the absence of an answer.
 * - A NULL pointer is a rejection, and it returns false without evaluating
 *   anything. Dimension = 0 is a no-op: it returns true and writes nothing,
 *   not even the NaN fill.
 * - The caller owns every buffer: the entry point only borrows them for the
 *   duration of the call.
 *
 * @see ObjectiveFunctionInterface
 * @see BisectionRootFinding
 */
RootFindingProcedureInterface BrentRootFinding;

/**
 * @brief Locates the minimum of an objective function on the segment which
 * joins two pivots.
 *
 * @details
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * The problem of GoldenSectionMinimization.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * The Brent method: the parabola through the best point x and the two which
 * precede it, w and v, whose vertex is evaluated when it lies strictly inside
 * the bracket and is nearer to x than the step which produced w, and
 * otherwise the golden-section step d = c * e, with c = (3 - sqrt(5)) / 2,
 * towards the larger part of the bracket. A vertex on an end of the bracket
 * or on x is rejected like one outside it. The parabola is replaced by
 * another as soon as the objective departs from it. A point of the segment is
 * the convex combination (1 - t) * LeftPivot + t * RightPivot, so neither the
 * points nor the width can overflow.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * Whenever the parabola is rejected the bracket keeps a fraction rho of its
 * width, exactly as in GoldenSectionMinimization, so the worst case is that of
 * that search up to a small factor, while a smooth objective converges
 * superlinearly. The search stops at the first of a bracket within twice
 * Tolerance, a NaN value, a bracket reduced to the resolution of the type
 * around the estimate, where no representable point lies between it and either
 * end, and MaxIterations, and in the first case the point lies within twice
 * Tolerance of a minimizer, because no step shorter than Tolerance is taken.
 * The return value separates the first three from the last, and Tolerance
 * bounds the width of the bracket, not the value.
 *
 * @param[in] Dimension
 *     Number of components of the pivots and of Result. 0 is a valid no-op.
 *
 * @param[in] LeftPivot
 *     Pointer to the Dimension doubles of the first pivot. Must not be NULL.
 *
 * @param[in] RightPivot
 *     Pointer to the Dimension doubles of the second pivot. Must not be NULL.
 *
 * @param[in] ObjectiveFunction
 *     Objective whose minimum is sought. Must not be NULL.
 *
 * @param[in] MaxIterations
 *     Upper bound on the number of iterations. 0 is a rejection.
 *
 * @param[in] Tolerance
 *     Non-negative bound on the width of the bracket. A negative or NaN value
 *     is a rejection. An infinite Tolerance is accepted: the first
 *     stopping test is satisfied the first time it is reached.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL and must not overlap either pivot.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the minimizer reached a stopping rule of its own, and false
 *     when it ran out of iterations, when the objective returned NaN, or when
 *     the call was rejected.
 *
 * @note
 * - Result is filled with NaN before the remaining arguments are validated,
 *   so every rejection leaves it with a defined, "no answer" value.
 * - Result must not overlap either pivot: the NaN fill runs before the pivots
 *   are read, so an overlapping buffer would be overwritten and the call
 *   would report the absence of an answer.
 * - A NULL pointer is a rejection, and it returns false without evaluating
 *   anything. Dimension = 0 is a no-op: it returns true and writes nothing,
 *   not even the NaN fill.
 * - The caller owns every buffer: the entry point only borrows them for the
 *   duration of the call.
 *
 * @see ObjectiveFunctionInterface
 * @see GoldenSectionMinimization
 */
MinimizationProcedureInterface BrentMinimization;

/**
 * @brief Locates the minimum of an objective function over a hyperrectangle,
 * by a direct search along a set of conjugate directions.
 *
 * @details
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * Find the point of the box [LowerBounds, UpperBounds] at which the objective
 * is smallest. The method seeks a local minimizer and assumes the objective
 * smooth enough for the line searches it performs: a kink, a jump, or two
 * valleys along a line are outside what it assumes.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * The method of Powell: a set of directions, starting as the axes of
 * R^Dimension, is swept from the midpoint of the box, every direction
 * minimized along by MinimizationProcedure with MinimizerMaxIterations
 * iterations and an internal tolerance of a tenth of Tolerance, and a
 * conjugate direction replaces the direction which decreased the objective the
 * most when a quadratic model predicts a gain. The search stops when a sweep
 * displaces the estimate by less than Tolerance, or after MaxIterations sweeps.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * The method is not robust: the set of directions is never reset to the axes,
 * so it can become nearly dependent, the sweeps stall, and the point at which
 * the search stops need not be a critical point. Use MadsMinimization for a
 * method which is robust. Where the assumptions hold it is fast, because
 * conjugate directions make the sweeps converge superlinearly on a smooth
 * objective near a quadratic. The return value marks a sweep which displaced
 * the estimate by less than Tolerance, and Tolerance bounds that displacement,
 * not the distance to a minimizer.
 *
 * @param[in] Dimension
 *     Number of components of the bounds and of Result. 0 is a valid no-op.
 *
 * @param[in] LowerBounds
 *     Pointer to the Dimension doubles of the lower corner. Must not be NULL,
 *     and no component may be greater than the matching one of UpperBounds.
 *
 * @param[in] UpperBounds
 *     Pointer to the Dimension doubles of the upper corner. Must not be NULL.
 *
 * @param[in] ObjectiveFunction
 *     Objective whose minimum is sought. Must not be NULL. It is handed to
 *     MinimizationProcedure as it is, so the minimizer evaluates the objective
 *     of the caller directly.
 *
 * @param[in] MaxIterations
 *     Upper bound on the number of sweeps. 0 is a rejection.
 *
 * @param[in] Tolerance
 *     Non-negative bound on the norm of the displacement of a sweep. A
 *     negative or NaN value is a rejection. An infinite Tolerance is accepted:
 *     the first stopping test is satisfied the first time it is reached.
 *
 * @param[in] MinimizationProcedure
 *     Segment minimizer which performs the line searches, such as
 *     GoldenSectionMinimization or BrentMinimization. Must not be NULL, and it
 *     must stay on the segment it is handed: the point it returns is taken as
 *     the next estimate without clipping, so a minimizer which leaves the
 *     segment evaluates the objective outside the bounds.
 *
 * @param[in] MinimizerMaxIterations
 *     Upper bound on the iterations of each line search. 0 is a rejection.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL and must not overlap either bound.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when a sweep displaced the estimate by less than Tolerance, and
 *     false when the sweeps ran out, when the objective or the segment
 *     minimizer returned NaN, or when the call was rejected.
 *
 * @note
 * - Result is filled with NaN before the remaining arguments are validated,
 *   so every rejection leaves it with a defined, "no answer" value.
 * - Result must not overlap either bound: the NaN fill runs before the bounds
 *   are read, so an overlapping buffer would be overwritten and the call
 *   would report the absence of an answer.
 * - A NULL pointer is a rejection, and it returns false without evaluating
 *   anything. Dimension = 0 is a no-op: it returns true and writes nothing,
 *   not even the NaN fill.
 * - The caller owns every buffer: the entry point only borrows them for the
 *   duration of the call.
 *
 * @see ObjectiveFunctionInterface
 * @see MinimizationProcedureInterface
 * @see MadsMinimization
 */
bool PowellMinimization(const size_t                   Dimension,
                        const double                   LowerBounds[Dimension],
                        const double                   UpperBounds[Dimension],
                        ObjectiveFunctionInterface     ObjectiveFunction,
                        const size_t                   MaxIterations,
                        const double                   Tolerance,
                        MinimizationProcedureInterface MinimizationProcedure,
                        const size_t                   MinimizerMaxIterations,
                        double                         Result[Dimension],
                        void                          *UserContext);

/**
 * @brief Locates the minimum of an objective function over a hyperrectangle,
 * by mesh adaptive direct search.
 *
 * @details
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * Find the point of the box [LowerBounds, UpperBounds] at which the objective
 * is smallest. Nothing is assumed of the objective beyond its values: it need
 * not be smooth, and it need not be unimodal.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Mesh adaptive direct search. The search keeps an estimate, starting at the
 * midpoint of the box, a poll size, starting at half of its widest component,
 * and a mesh which is never coarser than the poll size. Every iteration polls
 * the axes of R^Dimension in both senses, a positive spanning set which is the
 * same at every iteration, and then Dimension orthogonal directions which turn
 * from iteration to iteration, so that the directions tried are dense in the
 * unit sphere as the poll size falls. The first trial point which decreases
 * the objective ends the poll, the estimate moves there, and a failed poll
 * halves the poll size with the mesh.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * The method is robust: a run converges asymptotically to a Clarke-stationary
 * point of the objective, a point which no direction decreases to first order
 * and which is a critical point of a differentiable objective. The search stops
 * at the first of a poll size within Tolerance, a poll which no longer moves
 * the estimate, and MaxIterations. The return value separates the first two
 * from the last, and Tolerance bounds the poll size, not the value of the
 * objective or the distance to a minimizer.
 *
 * @param[in] Dimension
 *     Number of components of the bounds and of Result. 0 is a valid no-op.
 *
 * @param[in] LowerBounds
 *     Pointer to the Dimension doubles of the lower corner. Must not be NULL,
 *     and no component may be greater than the matching one of UpperBounds.
 *
 * @param[in] UpperBounds
 *     Pointer to the Dimension doubles of the upper corner. Must not be NULL.
 *
 * @param[in] ObjectiveFunction
 *     Objective whose minimum is sought. Must not be NULL.
 *
 * @param[in] MaxIterations
 *     Upper bound on the number of iterations. 0 is a rejection.
 *
 * @param[in] Tolerance
 *     Non-negative bound on the poll size. A negative or NaN value is a
 *     rejection. An infinite Tolerance is accepted: the first stopping test is
 *     satisfied the first time it is reached.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL and must not overlap either bound.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the poll reached a stopping rule of its own, and false when
 *     the iterations ran out, when the objective returned NaN, or when the
 *     call was rejected.
 *
 * @note
 * - Result is filled with NaN before the remaining arguments are validated,
 *   so every rejection leaves it with a defined, "no answer" value.
 * - Result must not overlap either bound: the NaN fill runs before the bounds
 *   are read, so an overlapping buffer would be overwritten and the call
 *   would report the absence of an answer.
 * - A NULL pointer is a rejection, and it returns false without evaluating
 *   anything. Dimension = 0 is a no-op: it returns true and writes nothing,
 *   not even the NaN fill.
 * - The caller owns every buffer: the entry point only borrows them for the
 *   duration of the call.
 *
 * @see ObjectiveFunctionInterface
 * @see PowellMinimization
 */
bool MadsMinimization(const size_t               Dimension,
                      const double               LowerBounds[Dimension],
                      const double               UpperBounds[Dimension],
                      ObjectiveFunctionInterface ObjectiveFunction,
                      const size_t               MaxIterations,
                      const double               Tolerance,
                      double                     Result[Dimension],
                      void                      *UserContext);

#endif
