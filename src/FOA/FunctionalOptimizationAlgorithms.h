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
 * @brief Objective function evaluated by the FOA algorithms.
 *
 * @details
 * Evaluates the objective at a point of R^Dimension. It is the only assumption
 * the algorithms make about the function they work on: the point is a real
 * vector of arbitrary length, and the value is a real scalar consumed through
 * its sign, its magnitude, or both.
 *
 * The callback runs synchronously, on the calling thread, and only while the
 * algorithm which requires it is running.
 *
 * - EvaluationPoint addresses Dimension doubles: the callback reads the length
 *   of the point from the algorithm, so an objective need not know it in
 *   advance. The memory is the algorithm's own: it is valid only for the
 *   duration of the call, and must not be written to.
 * - UserContext is forwarded verbatim from the algorithm, and is whatever the
 *   caller supplied, NULL included.
 * - The value must be deterministic: the algorithms assume that the sign and
 *   the magnitude of the objective at a point do not depend on how many times
 *   the procedure has been invoked.
 * - A NaN value marks a point without a defined objective value: the algorithms
 *   stop and report the absence of an answer.
 * - The procedure must not be null: the algorithms reject a call which does not
 *   supply one, without evaluating it.
 *
 * @param[in] Dimension
 *     Number of components of the evaluation point, as passed by the algorithm
 *     which invokes the callback.
 *
 * @param[in] EvaluationPoint
 *     Pointer to Dimension doubles holding the point. It is valid only inside
 *     the callback, and must not be written to.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim from the algorithm which
 *     invokes the callback. May be NULL.
 *
 * @return
 *     Value of the objective function at the specified point.
 *
 * @note
 * - The callback must not be NULL: FOA rejects such a call without evaluating
 *   it.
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
 * The contract which the root-finding algorithms of the module share,
 * BisectionRootFinding and BrentRootFinding among them: the point of the
 * segment between the two pivots at which the objective changes sign, which
 * order the segment and which the procedure may evaluate. Any conforming root
 * finder can be given to any algorithm which searches a segment for a sign
 * change.
 *
 * The pivots are read from the memory of the caller, and the answer is written
 * into Result, which the caller owns as well.
 *
 * No FOA entry point takes a procedure of this type yet, so the typedef names
 * the signature and nothing else: a root finder which a future entry point
 * accepts is expected to have this shape.
 *
 * The value the procedure returns reports what the Converged of the routines of
 * the module reports: true when the search reached a stopping rule of its own,
 * and false when it ran out of iterations, when the objective returned NaN, or
 * when the call was rejected.
 *
 * A definition of this type describes a function and not an object:
 * `RootFindingProcedureInterface MyRootFinder;` declares a function, and a
 * pointer to one is `RootFindingProcedureInterface *MyRootFinder`.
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
 *     Non-negative bound on the stopping quantity of the search: the residual
 *     |f(Result)| for the root finders of the module, which is what they
 *     compare against it. A negative or NaN value is a rejection.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the search stopped on a condition of its own, and
 *     false when it ran out of iterations, when the objective
 *     returned NaN, or when the call was rejected.
 *
 * @note
 * - Result is filled with NaN before any other argument is validated, so every
 *   rejection leaves it with a defined, "no answer" value.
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
 * @brief Signature of a segment minimizer, as PowellMinimization calls one.
 *
 * @details
 * The contract PowellMinimization places on the MinimizationProcedure it is
 * handed, and the shape of the segment minimizers of the module,
 * GoldenSectionMinimization and BrentMinimization among them: the minimum of
 * the objective over the segment between the two pivots, which order the
 * segment and which the procedure may evaluate. Any conforming minimizer can
 * be given to any algorithm which performs line searches.
 *
 * PowellMinimization invokes the procedure once per direction and per sweep,
 * with an internal tolerance of a tenth of its own, so the Tolerance which
 * reaches the minimizer is the tolerance of a line search and not the one of
 * the sweep.
 *
 * The value the procedure returns reports what the Converged of the routines of
 * the module reports: true when the search reached a stopping rule of its own,
 * and false when it ran out of iterations, when the objective returned NaN, or
 * when the call was rejected.
 *
 * A definition of this type describes a function and not an object:
 * `MinimizationProcedureInterface MyMinimizer;` declares a function, and a
 * pointer to one is `MinimizationProcedureInterface *MyMinimizer`.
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
 *     is a rejection.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the minimizer reached a stopping rule of its own,
 *     and false when it ran out of iterations, when the objective
 *     returned NaN, or when the call was rejected.
 *
 * @note
 * - The procedure must stay on the segment: PowellMinimization takes the point
 *   it returns as the estimate of the next sweep without clipping it, so an
 *   answer outside the bracket is evaluated where the minimizer put it.
 * - Result is filled with NaN before any other argument is validated, so every
 *   rejection leaves it with a defined, "no answer" value.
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
 * For an objective f: R^Dimension -> R and two pivots of R^Dimension, the
 * routine searches the segment which joins them,
 *
 *     x(t) = LeftPivot + t * (RightPivot - LeftPivot),   t in [0, 1],
 *
 * and returns the point at which f changes sign. The only assumption on f is
 * that the pivots lie on opposite sides of zero: neither continuity nor
 * differentiability is required, and the pivots may be given in either order.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Bisection along the segment: every iteration evaluates f at the midpoint of
 * the current bracket and keeps the half which still holds the sign change.
 * The midpoint is the sum of the halves of the two ends, and the ends are
 * compared through their sign and never through their product, so neither the
 * point nor the comparison can over- or underflow.
 *
 * Two points are evaluated before the first iteration and at most one per
 * iteration afterwards.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * In exact arithmetic, after k halvings the returned point lies within
 *
 *     |RightPivot - LeftPivot| / 2^k
 *
 * of a sign change, for any norm of R^Dimension, because every bracket is a
 * copy of the segment scaled by a power of two.
 *
 * The search stops at whichever of these conditions comes first: a pivot at
 * which the objective vanishes, a value which is NaN, a residual |f(Result)|
 * less than or equal to Tolerance, a bracket which cannot be halved any
 * further, or MaxIterations iterations. Result is the last estimate in every
 * case. Converged tells a search which reached a condition of its own from one
 * which ran out of iterations, and Tolerance is a stopping rule and not a
 * promise, so the caller validates Result either way.
 *
 * -------------------------------------------------------------------------
 * NOTES
 * -------------------------------------------------------------------------
 *
 * Result holds an answer when the objective takes opposite signs at the
 * pivots or vanishes at one of them; otherwise, and on every rejection, it is
 * filled with NaN.
 *
 * Converged reports the outcome: it is true when the search stopped on a
 * condition of its own, and false when it ran out of iterations, when the
 * objective returned NaN, or when the call was rejected. Running out of
 * iterations is the case worth watching: Result is then the last estimate, a
 * finite point the search had no reason to trust.
 *
 * - The result never shares storage with the pivots: Result must not overlap
 *   either of them.
 * - The pivots are copied before the first evaluation, so an objective which
 *   reuses their memory through UserContext cannot alter the search.
 * - A zero at a pivot is an exact answer and is returned unchanged.
 * - A non-finite pivot (NaN or infinite), a negative or NaN Tolerance and a
 *   MaxIterations of zero are rejections: the objective is not evaluated.
 * - An objective which returns NaN terminates the search: Result is NaN.
 * - A zero-length space is a valid no-op: the objective is not evaluated,
 *   nothing is written, and true is returned, so Dimension tells the case
 *   apart from a rejection.
 * - The routine has no global state. Concurrent calls are safe provided the
 *   objective function is thread-safe.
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
 *     midpoint. A negative or NaN value is a rejection.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL and must not overlap either pivot.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the search stopped on a condition of its own, and
 *     false when it ran out of iterations, when the objective
 *     returned NaN, or when the call was rejected.
 *
 * @note
 * - Result is filled with NaN before any other argument is validated, so a
 *   rejected call still leaves the caller with a defined value.
 * - Result must not overlap either pivot: the NaN fill runs before the pivots
 *   are read, so an overlapping buffer would be overwritten and the call would
 *   report the absence of an answer.
 * - A NULL pivot, a NULL objective, or a NULL Result is a rejection.
 * - Dimension = 0 is a no-op: nothing is written, not even the NaN fill, and
 *   no objective is evaluated.
 * - The caller retains the ownership of every buffer: the entry point only
 *   borrows them for the duration of the call.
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
 * For an objective f: R^Dimension -> R and two pivots of R^Dimension, the
 * routine searches the segment which joins them,
 *
 *     x(t) = LeftPivot + t * (RightPivot - LeftPivot),   t in [0, 1],
 *
 * and returns the point at which f is smallest. The only assumption on f is
 * that it is unimodal there: nothing checks it, and the pivots may be given in
 * either order.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Golden-section search along the segment. The bracket is kept in the
 * parameter t and holds two interior points, each at a fraction rho of its
 * width from an end, where rho is (sqrt(5) - 1) / 2, near 0.618. The interior
 * point whose value is larger is discarded together with the part of the
 * bracket beyond it, so the bracket keeps a fraction rho of its width per
 * iteration, and the point which is kept is not evaluated again. Two points are
 * evaluated before the first iteration and at most one per iteration
 * afterwards.
 *
 * A point of the segment is the convex combination (1 - t) * LeftPivot +
 * t * RightPivot, which lies between the pivots and never forms their
 * difference, so neither the points nor the width of the bracket can overflow.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * In exact arithmetic, after k iterations the bracket keeps a fraction rho^k
 * of the segment, and the returned point is its midpoint, so it lies within
 *
 *     rho^k * |RightPivot - LeftPivot| / 2
 *
 * of a minimizer of f, measured in the largest component. The search stops at
 * whichever of these conditions is met first: a bracket whose width is less
 * than or equal to Tolerance, a value which is NaN, a bracket reduced to two
 * coincident points, or MaxIterations iterations. In the first case the
 * returned point lies within Tolerance / 2 of a minimizer.
 *
 * Converged tells a search which reached one of these conditions of its own
 * from one which ran out of iterations, where the returned point is the
 * midpoint of the last bracket and not an answer.
 *
 * Tolerance bounds the width of the bracket, and not the value of the
 * objective: it is a stopping rule and not a promise, so the caller validates
 * Result.
 *
 * -------------------------------------------------------------------------
 * NOTES
 * -------------------------------------------------------------------------
 *
 * Result is the midpoint of the last bracket, an estimate: the objective need
 * not have been evaluated there, and no exact answer can be reached, because
 * rho is irrational. It holds an answer only when the objective is unimodal
 * along the segment; when it is not, it is the minimum of the last bracket, and
 * Converged is still true, because unimodality is assumed rather than checked.
 * Converged is false when the iteration budget ran out, when the objective
 * returned NaN, or when the call was rejected.
 *
 * - The pivots are read in place at every iteration: an objective which writes
 *   to their memory through UserContext alters the search.
 * - The pivots themselves are never evaluated: the two evaluations which
 *   precede the first iteration are interior points, so a minimum at a pivot is
 *   approached only as the bracket shrinks onto it.
 * - A non-finite pivot (NaN or infinite), a negative or NaN Tolerance and a
 *   MaxIterations of zero are rejections: the objective is not evaluated, and
 *   Result is NaN.
 * - An objective which returns NaN terminates the search: Result is NaN.
 * - A zero-length space is a valid no-op: the objective is not evaluated,
 *   nothing is written, and true is returned, so Dimension tells the case
 *   apart from a rejection.
 * - The routine has no global state. Concurrent calls are safe provided the
 *   objective function is thread-safe.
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
 *     Non-negative bound on the width of the bracket, in the units of the
 *     points. A value which is not smaller than the length of the segment
 *     stops before the first evaluation, and Result is the midpoint of the
 *     segment. A negative or NaN value is a rejection.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL and must not overlap either pivot.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the minimizer reached a stopping rule of its own,
 *     and false when it ran out of iterations, when the objective
 *     returned NaN, or when the call was rejected.
 *
 * @note
 * - Result is filled with NaN before any other argument is validated, so a
 *   rejected call still leaves the caller with a defined value.
 * - Result must not overlap either pivot: the NaN fill runs before the pivots
 *   are read, so an overlapping buffer would be overwritten and the call would
 *   report the absence of an answer.
 * - A NULL pivot, a NULL objective, or a NULL Result is a rejection.
 * - Dimension = 0 is a no-op: nothing is written, not even the NaN fill, and
 *   no objective is evaluated.
 * - The caller retains the ownership of every buffer: the entry point only
 *   borrows them for the duration of the call.
 *
 * @see ObjectiveFunctionInterface
 */
MinimizationProcedureInterface GoldenSectionMinimization;

/**
 * @brief Locates a sign change of an objective function on the segment which
 * joins two pivots.
 *
 * @details
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * The problem is that of BisectionRootFinding: the segment which joins the two
 * pivots, and the assumption that the objective takes opposite signs at them.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * The Brent root finding method along the segment. The bracket is kept in the
 * parameter t, between two estimates which lie on opposite sides of zero, and
 * the two estimates which precede the current one are kept as well. Every
 * iteration forms the next estimate by inverse quadratic interpolation through
 * the three most recent ones, by the secant through the two most recent ones
 * when the first and the third coincide, and by bisection of the bracket
 * whenever the interpolated point falls outside the bracket or is not shorter
 * than the step which produced the current estimate. Interpolation is therefore
 * always backed by bisection, and the bracket is halved at least every second
 * iteration.
 *
 * A point of the segment is the convex combination (1 - t) * LeftPivot +
 * t * RightPivot, so the points cannot overflow, and the values are compared
 * through their sign, never through their product. Two points are evaluated
 * before the first iteration and at most one per iteration afterwards.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * The search needs at most twice the iterations of BisectionRootFinding, and on
 * a smooth objective far fewer, because the estimate converges superlinearly.
 *
 * The search stops at whichever of these conditions is met first: a pivot at
 * which the objective vanishes, a value which is NaN, a residual |f(Result)|
 * less than or equal to Tolerance, a bracket which has reached the spacing of
 * the parameter, or MaxIterations iterations. Result is the last estimate in
 * every case. Converged tells a search which reached a condition of its own
 * from one which ran out of iterations, and Tolerance is a stopping rule and
 * not a promise, so the caller validates Result either way.
 *
 * -------------------------------------------------------------------------
 * NOTES
 * -------------------------------------------------------------------------
 *
 * Result holds an answer when the objective takes opposite signs at the pivots,
 * or vanishes at one of them; otherwise, and on every rejection, it is filled
 * with NaN.
 *
 * Converged reports the outcome: it is true when the search stopped on a
 * condition of its own, and false when it ran out of iterations, when the
 * objective returned NaN, or when the call was rejected. Running out of
 * iterations is the case worth watching: Result is then the last estimate, a
 * finite point the search had no reason to trust.
 *
 * - The result never shares storage with the pivots: Result must not overlap
 *   either of them.
 * - The pivots are read in place at every iteration: an objective which writes
 *   to their memory through UserContext alters the search.
 * - A zero at a pivot is an exact answer and is returned unchanged.
 * - The points at which the objective is evaluated lie on the segment: the
 *   interpolation never extrapolates.
 * - A non-finite pivot (NaN or infinite), a pair of pivots on the same side of
 *   zero, a negative or NaN Tolerance and a MaxIterations of zero are
 *   rejections: the objective is not evaluated.
 * - An objective which returns NaN terminates the search: Result is NaN.
 * - A zero-length space is a valid no-op: the objective is not evaluated,
 *   nothing is written, and true is returned, so Dimension tells the case
 *   apart from a rejection.
 * - The routine has no global state. Concurrent calls are safe provided the
 *   objective function is thread-safe.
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
 *     Upper bound on the number of iterations. 0 is a rejection. The worst case
 *     needs twice the iterations of BisectionRootFinding, so a cap which suits
 *     that search may need to be doubled.
 *
 * @param[in] Tolerance
 *     Non-negative bound on the residual |f(Result)|, checked at every
 *     estimate. A negative or NaN value is a rejection.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL and must not overlap either pivot.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the search stopped on a condition of its own, and
 *     false when it ran out of iterations, when the objective
 *     returned NaN, or when the call was rejected.
 *
 * @note
 * - Result is filled with NaN before any other argument is validated, so a
 *   rejected call still leaves the caller with a defined value.
 * - Result must not overlap either pivot: the NaN fill runs before the pivots
 *   are read, so an overlapping buffer would be overwritten and the call would
 *   report the absence of an answer.
 * - A NULL pivot, a NULL objective, or a NULL Result is a rejection.
 * - Dimension = 0 is a no-op: nothing is written, not even the NaN fill, and
 *   no objective is evaluated.
 * - The caller retains the ownership of every buffer: the entry point only
 *   borrows them for the duration of the call.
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
 * The problem is that of GoldenSectionMinimization: the segment which joins
 * the two pivots, and the assumption that the objective is unimodal along it.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * The Brent method for minimization along the segment. The bracket is kept in
 * the parameter t together with three estimates: x, the best point found, and w
 * and v, the two points which precede it. Every iteration fits the parabola
 * through the three, and evaluates its vertex when the vertex lies inside the
 * bracket and is nearer to x than the step which produced w. Otherwise it takes
 * the golden-section step
 *
 *     d = c * e,     c = (3 - sqrt(5)) / 2, near 0.382,
 *
 * towards the larger part of the bracket. The point whose value is larger is
 * discarded together with the part of the bracket beyond it, so the parabola is
 * replaced by another as soon as the objective departs from it.
 *
 * A point of the segment is the convex combination (1 - t) * LeftPivot +
 * t * RightPivot, so neither the points nor the width can overflow, and one
 * point is evaluated before the first iteration and at most one per iteration
 * afterwards.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * Whenever the parabola is rejected the bracket keeps a fraction rho of its
 * width, with rho = (sqrt(5) - 1) / 2, exactly as in golden-section search.
 * The rejected step is the golden-section step, so the worst case is that of
 * that search, up to a small factor in the iteration count, while a smooth
 * objective converges superlinearly and reaches the tolerance far sooner.
 *
 * The search stops at whichever of these conditions is met first: a bracket
 * whose width is less than or equal to twice Tolerance, a value which is NaN,
 * a step which cannot move the estimate, or MaxIterations iterations. In the
 * first case the returned point lies within twice Tolerance of a minimizer,
 * because no step shorter than Tolerance is taken.
 *
 * Converged tells a search which reached one of these conditions of its own
 * from one which ran out of iterations, where the returned point is the best
 * point of the last bracket and not an answer.
 *
 * Tolerance bounds the width of the bracket, and not the value of the
 * objective: it is a stopping rule and not a promise, so the caller validates
 * Result.
 *
 * -------------------------------------------------------------------------
 * NOTES
 * -------------------------------------------------------------------------
 *
 * Result was evaluated by the objective, unless the search stopped before the
 * first evaluation, in which case it is the midpoint of the segment. It holds
 * an answer only when the objective is unimodal along the segment; when it is
 * not, it is the best point of the last bracket, and Converged is still true,
 * because unimodality is assumed rather than checked. Converged is false when
 * the iteration budget ran out, when the objective returned NaN, or when the
 * call was rejected.
 *
 * - The pivots are read in place at every iteration: an objective which writes
 *   to their memory through UserContext alters the search.
 * - The pivots themselves are never evaluated, so a minimum at a pivot is
 *   approached only as the bracket shrinks onto it.
 * - A non-finite pivot (NaN or infinite), a negative or NaN Tolerance and a
 *   MaxIterations of zero are rejections: the objective is not evaluated, and
 *   Result is NaN.
 * - An objective which returns NaN terminates the search: Result is NaN.
 * - A zero-length space is a valid no-op: the objective is not evaluated,
 *   nothing is written, and true is returned, so Dimension tells the case
 *   apart from a rejection.
 * - The routine has no global state. Concurrent calls are safe provided the
 *   objective function is thread-safe.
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
 *     Non-negative bound on the width of the bracket, in the units of the
 *     points: the search stops once the width is not greater than twice this
 *     value. A value which is not smaller than half the length of the segment
 *     stops before the first evaluation, and Result is the midpoint of the
 *     segment. A negative or NaN value is a rejection.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL and must not overlap either pivot.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the minimizer reached a stopping rule of its own,
 *     and false when it ran out of iterations, when the objective
 *     returned NaN, or when the call was rejected.
 *
 * @note
 * - Result is filled with NaN before any other argument is validated, so a
 *   rejected call still leaves the caller with a defined value.
 * - Result must not overlap either pivot: the NaN fill runs before the pivots
 *   are read, so an overlapping buffer would be overwritten and the call would
 *   report the absence of an answer.
 * - A NULL pivot, a NULL objective, or a NULL Result is a rejection.
 * - Dimension = 0 is a no-op: nothing is written, not even the NaN fill, and
 *   no objective is evaluated.
 * - The caller retains the ownership of every buffer: the entry point only
 *   borrows them for the duration of the call.
 *
 * @see ObjectiveFunctionInterface
 * @see GoldenSectionMinimization
 */
MinimizationProcedureInterface BrentMinimization;

/**
 * @brief Minimizes an objective function over a hyperrectangle by Powell's
 * method.
 *
 * @details
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * For an objective f: R^Dimension -> R and a hyperrectangle
 * [LowerBounds, UpperBounds], the routine searches the box and returns the
 * point at which f is smallest. It is a direct search over the box.
 *
 * The method seeks a local minimizer of f over the box, and it assumes that f
 * is smooth enough for the line searches it performs: a kink, a jump, or two
 * valleys along a line are outside what it assumes.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * The method of Powell: a set of directions is swept, a conjugate direction is
 * proposed and, when a quadratic model predicts a gain, replaces the direction
 * which decreased the objective the most.
 *
 * The set starts as the axes of R^Dimension and the estimate as the midpoint of
 * the box, (LowerBounds + UpperBounds) / 2. A sweep minimizes the objective
 * along every direction of the set, each such line search made by
 * MinimizationProcedure, the segment minimizer supplied by the caller, with
 * MinimizerMaxIterations iterations and an internal tolerance of a tenth of
 * Tolerance, and the estimate moves to the minimum of every one. The search
 * stops when the norm of the displacement of a sweep is less than or equal to
 * Tolerance, or after MaxIterations sweeps.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * The method is not robust, in the sense that it need not converge, as the
 * iterations go on, to a critical point of the objective. The search replaces
 * one direction of the set per accepted extrapolation and never resets the set
 * to the axes, so the directions need not stay independent: a set which becomes
 * nearly dependent searches a proper subspace, the sweeps stall, and the point
 * at which the search stops need not be a critical point. For a method which is
 * robust, use MadsMinimization.
 *
 * Where the assumptions hold the method is fast: on a smooth objective, near a
 * quadratic, the conjugate directions make the sweeps converge superlinearly,
 * and far fewer evaluations are spent than a direct search of the box would
 * spend.
 *
 * Converged tells a sweep which reached its own stopping rule, a displacement
 * within Tolerance, from one which ran out of sweeps.
 *
 * Tolerance bounds the displacement of a sweep, and not the value of the
 * objective or the distance to a minimizer: it is a stopping rule and not a
 * promise, so the caller validates Result.
 *
 * -------------------------------------------------------------------------
 * NOTES
 * -------------------------------------------------------------------------
 *
 * - Every point at which the objective is evaluated lies inside the box.
 * - MinimizationProcedure is a contract: it must be a segment minimizer
 *   conforming to MinimizationProcedureInterface, such as
 *   GoldenSectionMinimization or BrentMinimization, and it is called with an
 *   internal tolerance of a tenth of Tolerance, so Tolerance must leave it a
 *   meaningful precision.
 * - The Converged of MinimizationProcedure is not read: a line search which
 *   runs out of its own iterations still returns a point, and the sweeps
 *   govern the search.
 * - Converged reports the sweeps alone: it is true when a displacement fell
 *   within Tolerance, and false when the sweeps ran out, when the objective or
 *   the segment minimizer returned NaN, or when the call was rejected.
 * - A non-finite bound (NaN or infinite), a null objective, a null
 *   MinimizationProcedure, a negative or NaN Tolerance, a MaxIterations of zero
 *   and a MinimizerMaxIterations of zero are rejections: the objective is not
 *   evaluated, and Result is NaN.
 * - A hyperrectangle with LowerBounds > UpperBounds on any component is a
 *   rejection.
 * - An objective which returns NaN, and a segment minimizer which returns a NaN
 *   point, terminate the search: Result is NaN.
 * - A zero-length space is a valid no-op: the objective is not evaluated,
 *   nothing is written, and true is returned, so Dimension tells the case
 *   apart from a rejection.
 * - The routine has no global state. Concurrent calls are safe provided the
 *   objective function is thread-safe.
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
 *     Non-negative bound on the norm of the displacement of a sweep. A negative
 *     or NaN value is a rejection.
 *
 * @param[in] MinimizationProcedure
 *     Segment minimizer which performs the line searches, such as
 *     GoldenSectionMinimization or BrentMinimization. Must not be NULL. It must
 *     stay on the segment: the point it returns is taken as the next estimate
 *     without clipping.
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
 *     true when a sweep displaced the estimate by at most Tolerance,
 *     and false when the sweeps ran out, when the objective or the
 *     segment minimizer returned NaN, or when the call was
 *     rejected.
 *
 * @note
 * - Result is filled with NaN before any other argument is validated, so a
 *   rejected call still leaves the caller with a defined value.
 * - Result must not overlap either bound: the NaN fill runs before the bounds
 *   are read, so an overlapping buffer would be overwritten and the call would
 *   report the absence of an answer.
 * - A NULL bound, a NULL objective, a NULL minimizer, or a NULL Result is a
 *   rejection.
 * - MinimizationProcedure is handed the address of ObjectiveFunction, so it
 *   evaluates the objective of the caller in place of the library.
 * - Dimension = 0 is a no-op: nothing is written, not even the NaN fill, and
 *   no objective is evaluated.
 * - The caller retains the ownership of every buffer: the entry point only
 *   borrows them for the duration of the call.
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
 * @brief Minimizes an objective function over a hyperrectangle by mesh adaptive
 * direct search.
 *
 * @details
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * For an objective f: R^Dimension -> R and a hyperrectangle
 * [LowerBounds, UpperBounds], the routine searches the box and returns the
 * point at which f is smallest. It is a direct search over the box.
 *
 * Nothing is assumed of the objective beyond its values: it need not be smooth,
 * and it need not be unimodal.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Mesh adaptive direct search, MADS. The search keeps an estimate of the
 * minimizer, a poll size, the length of the moves it tries, and a mesh, the
 * lattice those moves are snapped to, which is never coarser than the poll size
 * and is far finer than it once the poll size is below one. The estimate starts
 * at the midpoint of the box, and the poll size at half of its widest
 * component.
 *
 * Every iteration is a poll: the axes of R^Dimension in both senses, which are
 * the same set at every iteration and are a positive spanning set of the space,
 * and then Dimension orthogonal directions which turn from iteration to
 * iteration, so that the directions the search tries are dense in the unit
 * sphere as the poll size falls. The first trial point which decreases the
 * objective ends the poll, and the estimate moves there.
 *
 * A poll which fails halves the poll size, and with it the mesh; a poll which
 * succeeds keeps the size it succeeded with. The search stops when the poll
 * size is less than or equal to Tolerance, when no trial point can be told
 * apart from the estimate any more, or after MaxIterations iterations.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * The method is robust: unlike PowellMinimization, a run converges, as the
 * iterations go on, to a Clarke-stationary point of the objective: a point
 * which no direction decreases to first order, and which is a critical point of
 * an objective which is differentiable.
 *
 * Converged tells a poll which reached its own stopping rule, a poll size
 * within Tolerance or a poll which no longer moves the estimate, from one
 * which ran out of iterations.
 *
 * Tolerance bounds the poll size, and not the value of the objective or the
 * distance to a minimizer: it is a stopping rule and not a promise, so the
 * caller validates Result.
 *
 * -------------------------------------------------------------------------
 * NOTES
 * -------------------------------------------------------------------------
 *
 * Result is the estimate: the objective has evaluated it, and it is the
 * smallest value the search has seen.
 *
 * - Every point at which the objective is evaluated lies inside the box.
 * - An iteration evaluates at most 4 * Dimension trial points, and it ends at
 *   the first of them which decreases the objective. A one-dimensional problem
 *   polls the axes alone, which are all the directions that space has.
 * - A non-finite bound (NaN or infinite), a null objective, a negative or NaN
 *   Tolerance and a MaxIterations of zero are rejections: the objective is not
 *   evaluated, and Result is NaN.
 * - A hyperrectangle with LowerBounds > UpperBounds on any component is a
 *   rejection.
 * - An objective which returns NaN terminates the search: Result is NaN.
 * - A zero-length space is a valid no-op: the objective is not evaluated,
 *   nothing is written, and true is returned, so Dimension tells the case
 *   apart from a rejection.
 * - A box reduced to a point is evaluated once and returned: no step is
 *   possible, and the answer is that point.
 * - Converged reports the outcome: it is true when the search stopped on a
 *   condition of its own, and false when it ran out of iterations, when the
 *   objective returned NaN, or when the call was rejected.
 * - The routine has no global state. Concurrent calls are safe provided the
 *   objective function is thread-safe.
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
 *     rejection.
 *
 * @param[out] Result
 *     Pointer to the Dimension doubles which receive the result. Must not be
 *     NULL and must not overlap either bound.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim. May be NULL.
 *
 * @return
 *     true when the poll reached a stopping rule of its own, and false
 *     when the iterations ran out, when the objective returned NaN, or
 *     when the call was rejected.
 *
 * @note
 * - Result is filled with NaN before any other argument is validated, so a
 *   rejected call still leaves the caller with a defined value.
 * - Result must not overlap either bound: the NaN fill runs before the bounds
 *   are read, so an overlapping buffer would be overwritten and the call would
 *   report the absence of an answer.
 * - A NULL bound, a NULL objective, or a NULL Result is a rejection.
 * - Dimension = 0 is a no-op: nothing is written, not even the NaN fill, and
 *   no objective is evaluated.
 * - The caller retains the ownership of every buffer: the entry point only
 *   borrows them for the duration of the call.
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
