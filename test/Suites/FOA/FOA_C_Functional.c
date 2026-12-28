#include "src/FOA/FunctionalOptimizationAlgorithms.h"
#include "test/TSD/TSD.h"
#include <fenv.h>
#include <float.h>
#include <math.h>

// Number of evaluations that RecordingObjective can memorize.
#define FOA_RecordLimit ((size_t)64)

// Points passed to RecordingObjective, in order, and how many were recorded.
static double RecordedPoints[FOA_RecordLimit];
static size_t RecordedCount;

// Context observed by NullContextObjective.
static bool ObservedNullContext;

static void ResetRecording(void) {
  size_t i;

  RecordedCount = 0;
  for (i = 0; i < FOA_RecordLimit; i++) {
    RecordedPoints[i] = 0.0;
  }
}

// Records its argument before evaluating x - 2, so that the sequence of the
// evaluations and not only their number can be checked.
static double RecordingObjective(const size_t Dimension,
                                 const double EvaluationPoint[Dimension],
                                 void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  if (RecordedCount < FOA_RecordLimit) {
    RecordedPoints[RecordedCount] = EvaluationPoint[0];
  }
  RecordedCount++;

  return EvaluationPoint[0] - (double)2.0;
}

// |x / DBL_MAX - 0.9|, recording its argument like RecordingObjective: a
// V-shaped objective over the whole range of the type, with its minimum at
// nine tenths of the largest value and no intermediate quantity which
// overflows.
static double RecordedVObjective(const size_t Dimension,
                                 const double EvaluationPoint[Dimension],
                                 void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  if (RecordedCount < FOA_RecordLimit) {
    RecordedPoints[RecordedCount] = EvaluationPoint[0];
  }
  RecordedCount++;

  return fabs(EvaluationPoint[0] / DBL_MAX - (double)0.9);
}

// A strictly unimodal V with its minimum at 0.8, slope 1 on the left and 6.7
// on the right: the parabola through three points proposes an end of the
// bracket while the bracket is still wide.
static double AsymmetricVObjective(const size_t Dimension,
                                   const double EvaluationPoint[Dimension],
                                   void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  if (EvaluationPoint[0] <= (double)0.8) {
    return (double)0.8 - EvaluationPoint[0];
  }

  return (double)6.7 * (EvaluationPoint[0] - (double)0.8);
}

// A strictly unimodal V with its minimum at 0.4, slope 1 on the left and 4 on
// the right: the parabola through three points has its vertex on the estimate
// while the bracket is still wide.
static double SlopedVObjective(const size_t Dimension,
                               const double EvaluationPoint[Dimension],
                               void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  if (EvaluationPoint[0] <= (double)0.4) {
    return (double)0.4 - EvaluationPoint[0];
  }

  return (double)4.0 * (EvaluationPoint[0] - (double)0.4);
}

// A strictly unimodal V with its minimum at 0.25 and slope 2 on the right:
// with a positive tolerance the parabolic step and the golden fallback can
// both need the tolerance floor while the estimate sits left of the midpoint.
static double QuarterVObjective(const size_t Dimension,
                                const double EvaluationPoint[Dimension],
                                void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  if (EvaluationPoint[0] <= (double)0.25) {
    return (double)0.25 - EvaluationPoint[0];
  }

  return (double)2.0 * (EvaluationPoint[0] - (double)0.25);
}

// x^2 - 1, whose zeros are -1 and 1.
static double QuadraticObjective(const size_t Dimension,
                                 const double EvaluationPoint[Dimension],
                                 void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return EvaluationPoint[0] * EvaluationPoint[0] - (double)1.0;
}

// x - 2.
static double LineObjective(const size_t Dimension,
                            const double EvaluationPoint[Dimension],
                            void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return EvaluationPoint[0] - (double)2.0;
}

// x - Target, with Target read from the context: the zero can sit anywhere on
// the segment, including between two pivots whose sum overflows.
static double TargetLineObjective(const size_t Dimension,
                                  const double EvaluationPoint[Dimension],
                                  void        *UserContext) {
  const double Target = *(const double *)UserContext;

  (void)Dimension;

  return EvaluationPoint[0] - Target;
}

// x0 + x1 - 5: the zero depends on both components, so a search which treats
// the point as a single scalar cannot find it.
static double SumObjective(const size_t Dimension,
                           const double EvaluationPoint[Dimension],
                           void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return EvaluationPoint[0] + EvaluationPoint[1] - (double)5.0;
}

// x^2 - C, with C read from the context.
static double OffsetObjective(const size_t Dimension,
                              const double EvaluationPoint[Dimension],
                              void        *UserContext) {
  const double Offset = *(const double *)UserContext;

  (void)Dimension;

  return EvaluationPoint[0] * EvaluationPoint[0] - Offset;
}

// -1 below 2, +1 at and above 2: a sign change without a zero.
static double StepObjective(const size_t Dimension,
                            const double EvaluationPoint[Dimension],
                            void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return EvaluationPoint[0] < (double)2.0 ? (double)-1.0 : (double)1.0;
}

// -Inf below 2, +Inf at and above 2: the same sign change as StepObjective,
// with infinite values which no arithmetic may turn into NaN.
static double InfiniteStepObjective(const size_t Dimension,
                                    const double EvaluationPoint[Dimension],
                                    void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return EvaluationPoint[0] < (double)2.0 ? (double)-INFINITY
                                          : (double)INFINITY;
}

// Same sign change as StepObjective, with values whose product overflows.
static double HugeStepObjective(const size_t Dimension,
                                const double EvaluationPoint[Dimension],
                                void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return EvaluationPoint[0] < (double)2.0 ? (double)-1.0E200 : (double)1.0E200;
}

// Same sign change as StepObjective, with values whose product underflows.
static double TinyStepObjective(const size_t Dimension,
                                const double EvaluationPoint[Dimension],
                                void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return EvaluationPoint[0] < (double)2.0 ? (double)-1.0E-200
                                          : (double)1.0E-200;
}

// Undefined above 2: the sign change is lost.
static double NaNObjective(const size_t Dimension,
                           const double EvaluationPoint[Dimension],
                           void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return EvaluationPoint[0] < (double)2.0 ? (double)-1.0 : (double)NAN;
}

// No sign change at all.
static double ConstantObjective(const size_t Dimension,
                                const double EvaluationPoint[Dimension],
                                void        *UserContext) {
  (void)Dimension;
  (void)EvaluationPoint;
  (void)UserContext;

  return (double)1.0;
}

// Notices whether the context reached it.
static double NullContextObjective(const size_t Dimension,
                                   const double EvaluationPoint[Dimension],
                                   void        *UserContext) {
  (void)Dimension;

  ObservedNullContext = (UserContext == NULL);

  return EvaluationPoint[0] - (double)2.0;
}
// -1 below 1e16 + 2, +1 at and above: the bracket [1e16, 1e16 + 2] holds a
// sign change but no representable point between its ends.
static double UlpStepObjective(const size_t Dimension,
                               const double EvaluationPoint[Dimension],
                               void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return EvaluationPoint[0] < (double)1.0E16 + (double)2.0 ? (double)-1.0
                                                           : (double)1.0;
}

// -1 below 2, NaN between 2 and 3, +1 above 3: the sign change is there, but
// an interval without a value stands in its way.
static double GapNaNObjective(const size_t Dimension,
                              const double EvaluationPoint[Dimension],
                              void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  if (EvaluationPoint[0] < (double)2.0) {
    return (double)-1.0;
  }
  if (EvaluationPoint[0] > (double)3.0) {
    return (double)1.0;
  }

  return (double)NAN;
}

// (x - 1)^2, whose minimum is 1.
static double SquareObjective(const size_t Dimension,
                              const double EvaluationPoint[Dimension],
                              void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return (EvaluationPoint[0] - (double)1.0) *
         (EvaluationPoint[0] - (double)1.0);
}

// Records its argument before evaluating (x - 1)^2, so that the sequence of the
// evaluations of a minimization and not only their number can be checked.
static double RecordingSquareObjective(const size_t Dimension,
                                       const double EvaluationPoint[Dimension],
                                       void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  if (RecordedCount < FOA_RecordLimit) {
    RecordedPoints[RecordedCount] = EvaluationPoint[0];
  }
  RecordedCount++;

  return (EvaluationPoint[0] - (double)1.0) *
         (EvaluationPoint[0] - (double)1.0);
}

// Records its argument before evaluating (x - 2.5)^2, which is undefined above
// 2.7: the first estimates are values and a later one crosses the edge.
static double
RecordingPartialNaNObjective(const size_t Dimension,
                             const double EvaluationPoint[Dimension],
                             void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  if (RecordedCount < FOA_RecordLimit) {
    RecordedPoints[RecordedCount] = EvaluationPoint[0];
  }
  RecordedCount++;

  if (EvaluationPoint[0] > (double)2.7) {
    return (double)NAN;
  }

  return (EvaluationPoint[0] - (double)2.5) *
         (EvaluationPoint[0] - (double)2.5);
}

// Records its argument before evaluating (x - 1)^2, which is undefined at and
// below 1: the two interior points of the first bracket are values, and the one
// refined towards the left end crosses the edge.
static double
RecordingLowEdgeNaNObjective(const size_t Dimension,
                             const double EvaluationPoint[Dimension],
                             void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  if (RecordedCount < FOA_RecordLimit) {
    RecordedPoints[RecordedCount] = EvaluationPoint[0];
  }
  RecordedCount++;

  if (EvaluationPoint[0] <= (double)1.0) {
    return (double)NAN;
  }

  return (EvaluationPoint[0] - (double)1.0) *
         (EvaluationPoint[0] - (double)1.0);
}

// (x0 - 2)^2 + (x1 - 3)^2: the minimum depends on both components, so a search
// which treats the point as a single scalar cannot find it.
static double BowlObjective(const size_t Dimension,
                            const double EvaluationPoint[Dimension],
                            void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return (EvaluationPoint[0] - (double)2.0) *
             (EvaluationPoint[0] - (double)2.0) +
         (EvaluationPoint[1] - (double)3.0) *
             (EvaluationPoint[1] - (double)3.0);
}

// The bowl of the five-dimensional space, the products of the errors of
// neighbouring components added to their squares: the floor is (1, 2, 3, 4, 5),
// where every error is zero, and the axes of the box are not conjugate
// directions of it.
static double CoupledBowlObjective(const size_t Dimension,
                                   const double EvaluationPoint[Dimension],
                                   void        *UserContext) {
  double Errors[5];
  double Value = (double)0.0;
  size_t i;

  (void)Dimension;
  (void)UserContext;

  for (i = 0; i < 5; i++) {
    Errors[i] = EvaluationPoint[i] - (double)(i + 1);
  }

  for (i = 0; i < 5; i++) {
    Value += Errors[i] * Errors[i];
  }
  for (i = 0; i < 4; i++) {
    Value += Errors[i] * Errors[i + 1];
  }

  return Value;
}

// The box which WatchedBowlObjective checks its points against, how many
// evaluations it made, and how many of those points fell outside the box.
static double WatchedLower[2];
static double WatchedUpper[2];
static size_t BowlEvaluations;
static size_t PointsOutsideBox;

// Starts a fresh watch: nothing evaluated, nothing outside the box, whose
// corners must be the ones the call under test is given.
static void WatchBox(const double Lower[2],
                     const double Upper[2]) {
  WatchedLower[0]  = Lower[0];
  WatchedLower[1]  = Lower[1];
  WatchedUpper[0]  = Upper[0];
  WatchedUpper[1]  = Upper[1];
  BowlEvaluations  = 0;
  PointsOutsideBox = 0;
}

// (x0 - 2)^2 + (x1 - 3)^2, counting its evaluations and checking that each
// point lies inside [WatchedLower, WatchedUpper]: a routine which evaluates
// outside the box asks its caller for a value the caller did not define.
static double WatchedBowlObjective(const size_t Dimension,
                                   const double EvaluationPoint[Dimension],
                                   void        *UserContext) {
  size_t i;

  (void)UserContext;

  BowlEvaluations++;
  for (i = 0; i < Dimension; i++) {
    if (EvaluationPoint[i] < WatchedLower[i] ||
        EvaluationPoint[i] > WatchedUpper[i]) {
      PointsOutsideBox++;
    }
  }

  return (EvaluationPoint[0] - (double)2.0) *
             (EvaluationPoint[0] - (double)2.0) +
         (EvaluationPoint[1] - (double)3.0) *
             (EvaluationPoint[1] - (double)3.0);
}

// -x0/(1 + |x0|) - 0.5 x1/(1 + |x1|) on the watched box: a ramp which
// saturates, so its value stays inside the range of the type however wide the
// box is, and which falls towards the corner of positive coordinates.
static double WatchedRampObjective(const size_t Dimension,
                                   const double EvaluationPoint[Dimension],
                                   void        *UserContext) {
  double Value;
  size_t i;

  (void)UserContext;

  for (i = 0; i < Dimension; i++) {
    if (EvaluationPoint[i] < WatchedLower[i] ||
        EvaluationPoint[i] > WatchedUpper[i]) {
      PointsOutsideBox++;
    }
  }

  Value = -EvaluationPoint[0] / ((double)1.0 + fabs(EvaluationPoint[0]));
  Value -= (double)0.5 * EvaluationPoint[1] /
           ((double)1.0 + fabs(EvaluationPoint[1]));

  return Value;
}

// 1e6 (x - 0.7)^2: a steep valley, whose value stays large close to the
// minimum.
static double SteepObjective(const size_t Dimension,
                             const double EvaluationPoint[Dimension],
                             void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return (double)1.0E6 * (EvaluationPoint[0] - (double)0.7) *
         (EvaluationPoint[0] - (double)0.7);
}

// |x|, whose minimum sits between pivots of enormous size and opposite sign.
static double AbsObjective(const size_t Dimension,
                           const double EvaluationPoint[Dimension],
                           void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  return fabs(EvaluationPoint[0]);
}

// 0.5 (x - 2.5)^2 - exp(-((x - 1)/0.3)^2): a shallow valley at 2.5 and a deep
// one at 1, so the global minimum is out of reach of a search which looks at
// one valley at a time.
static double DeceptiveObjective(const size_t Dimension,
                                 const double EvaluationPoint[Dimension],
                                 void        *UserContext) {
  const double Offset = EvaluationPoint[0] - (double)1.0;

  (void)Dimension;
  (void)UserContext;

  return (double)0.5 * (EvaluationPoint[0] - (double)2.5) *
             (EvaluationPoint[0] - (double)2.5) -
         exp(-(Offset / (double)0.3) * (Offset / (double)0.3));
}

// (x - C)^2, with C read from the context.
static double TargetObjective(const size_t Dimension,
                              const double EvaluationPoint[Dimension],
                              void        *UserContext) {
  const double Target = *(const double *)UserContext;

  (void)Dimension;

  return (EvaluationPoint[0] - Target) * (EvaluationPoint[0] - Target);
}

// Undefined everywhere, recorded like RecordingObjective so that the number of
// evaluations can be counted.
static double AlwaysNaNObjective(const size_t Dimension,
                                 const double EvaluationPoint[Dimension],
                                 void        *UserContext) {
  (void)Dimension;
  (void)UserContext;

  if (RecordedCount < FOA_RecordLimit) {
    RecordedPoints[RecordedCount] = EvaluationPoint[0];
  }
  RecordedCount++;

  return (double)NAN;
}

// A single component, a moderate tolerance and enough iterations to reach it:
// the residual stop is the binding rule.
TEST(FOAOneDimensionalNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)2.5}, Root[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-9;
  bool         Converged;

  Converged = LUGA2_BisectionRootFinding(1, A, B, QuadraticObjective,
                                         MaxIterations, Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(!isnan(Root[0]));
  ASSERT(fabs(Root[0] - (double)1.0) <= (double)1.0E-9);
  ASSERT(fabs(QuadraticObjective(1, Root, NULL)) <= (double)1.0E-9);
}

// Two components: the search runs along the segment which joins the pivots,
// so the zero of a function of both components is reachable.
TEST(FOAMultidimensionalSegmentNominal) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)6.0};
  double       Root[2];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BisectionRootFinding(2, A, B, SumObjective, MaxIterations,
                                         Tolerance, Root, NULL);
  ASSERT(Converged);

  // The first midpoint is (2, 3), where the objective vanishes exactly.
  ASSERT(Root[0] == (double)2.0);
  ASSERT(Root[1] == (double)3.0);
}

// The pivots may be supplied in either order: the segment is the same, and so
// is the answer.
TEST(FOAReversedPivotNominal) {
  double       A[1] = {(double)5.0}, B[1] = {(double)-1.0}, Fwd[1], Bwd[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-9;
  bool         Converged;

  Converged = LUGA2_BisectionRootFinding(1, A, B, LineObjective, MaxIterations,
                                         Tolerance, Fwd, NULL);
  ASSERT(Converged);
  Converged = LUGA2_BisectionRootFinding(1, B, A, LineObjective, MaxIterations,
                                         Tolerance, Bwd, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Fwd[0] - (double)2.0) <= (double)1.0E-9);
  ASSERT(fabs(Bwd[0] - (double)2.0) <= (double)1.0E-9);
}

// The context reaches the callback: the objective reads its constant from it,
// and a NULL context would make the callback dereference NULL.
TEST(FOAContextForwardingNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)5.0}, Root[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-12;
  double       Constant      = (double)9.0;
  bool         Converged;

  Converged = LUGA2_BisectionRootFinding(
      1, A, B, OffsetObjective, MaxIterations, Tolerance, Root, &Constant);
  ASSERT(Converged);

  // The zero of x^2 - 9 on [0, 5] is 3, not the zero of x^2 - 1.
  ASSERT(fabs(Root[0] - (double)3.0) <= (double)1.0E-9);
}

// The context is NULL when the caller does not supply one.
TEST(FOANullContextNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Root[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ObservedNullContext = false;

  Converged = LUGA2_BisectionRootFinding(1, A, B, NullContextObjective,
                                         MaxIterations, Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(ObservedNullContext);
  ASSERT(Root[0] == (double)2.0);
}

// The two pivots are evaluated first, then one point per iteration, and the
// last estimate is the point of the last iteration. The values below are
// exact in binary, so the sequence is pinned without a tolerance.
TEST(FOACallbackProtocolNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0}, Root[1];
  const size_t MaxIterations = 3;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BisectionRootFinding(1, A, B, RecordingObjective,
                                         MaxIterations, Tolerance, Root, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 5);
  ASSERT(RecordedPoints[0] == (double)0.0);
  ASSERT(RecordedPoints[1] == (double)3.0);
  ASSERT(RecordedPoints[2] == (double)1.5);
  ASSERT(RecordedPoints[3] == (double)2.25);
  ASSERT(RecordedPoints[4] == (double)1.875);
  ASSERT(Root[0] == (double)1.875);
}

// The minimum of a quadratic lies inside the segment: the estimate is the
// minimum itself, and a zero tolerance asks for all the accuracy there is.
TEST(FOASquareOneDimensionalNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)2.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, SquareObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Minimum[0] - (double)1.0) <= 1.0E-12);
}

// Two components, whose minimum depends on both: the search runs along the
// segment which joins the pivots.
TEST(FOABowlMultidimensionalNominal) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)6.0};
  double       Minimum[2];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      2, A, B, BowlObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Minimum[0] - (double)2.0) <= 1.0E-12);
  ASSERT(fabs(Minimum[1] - (double)3.0) <= 1.0E-12);
}

// The pivots may be supplied in either order: the segment is the same.
TEST(FOAReversedPivotMinimizationNominal) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)6.0};
  double       ForwardMinimum[2], BackwardMinimum[2];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      2, A, B, BowlObjective, MaxIterations, Tolerance, ForwardMinimum, NULL);
  ASSERT(Converged);
  Converged = LUGA2_GoldenSectionMinimization(
      2, B, A, BowlObjective, MaxIterations, Tolerance, BackwardMinimum, NULL);
  ASSERT(Converged);

  ASSERT(fabs(ForwardMinimum[0] - (double)2.0) <= 1.0E-12);
  ASSERT(fabs(ForwardMinimum[1] - (double)3.0) <= 1.0E-12);
  ASSERT(fabs(BackwardMinimum[0] - (double)2.0) <= 1.0E-12);
  ASSERT(fabs(BackwardMinimum[1] - (double)3.0) <= 1.0E-12);
}

// The context reaches the objective, which places the minimum at its value.
TEST(FOAMinimumContextForwardingNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  double       Target        = (double)3.0;
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-12;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, TargetObjective, MaxIterations, Tolerance, Minimum, &Target);
  ASSERT(Converged);

  ASSERT(fabs(Minimum[0] - (double)3.0) <= 1.0E-12);
}

// A NULL context is a value like any other, and reaches the objective.
TEST(FOAMinimumNullContextNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ObservedNullContext = false;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, NullContextObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(ObservedNullContext);
  ASSERT(fabs(Minimum[0] - (double)0.0) <= 1.0E-12);
}

// The two interior points are evaluated before the first iteration, and one
// point per iteration afterwards; the estimate is their midpoint.
TEST(FOAMinimumCallbackProtocolNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 1;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordingObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  // The interior points of [0, 4] sit at 1 - rho and rho of the segment.
  ASSERT(RecordedCount == 3);
  ASSERT(fabs(RecordedPoints[0] - (double)1.5278640450004204) <= 1.0E-9);
  ASSERT(fabs(RecordedPoints[1] - (double)2.4721359549995796) <= 1.0E-9);
  ASSERT(fabs(RecordedPoints[2] - (double)0.9442719099991592) <= 1.0E-9);
  ASSERT(fabs(Minimum[0] - (double)1.2360679774997898) <= 1.0E-9);
}

// A single component and a smooth objective: the Brent search reproduces the
// zero of the quadratic to the accuracy the tolerance asks for.
TEST(FOABrentRootOneDimensionalNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)2.5}, Root[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-9;
  bool         Converged;

  Converged = LUGA2_BrentRootFinding(1, A, B, QuadraticObjective, MaxIterations,
                                     Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(!isnan(Root[0]));
  ASSERT(fabs(Root[0] - (double)1.0) <= (double)1.0E-9);
  ASSERT(fabs(QuadraticObjective(1, Root, NULL)) <= (double)1.0E-9);
}

// Two components: the search runs along the segment which joins the pivots, so
// a zero which depends on both components is reachable. The first interpolation
// falls back to bisection, whose midpoint (2, 3) is the zero itself.
TEST(FOABrentRootMultidimensionalSegmentNominal) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)6.0};
  double       Root[2];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentRootFinding(2, A, B, SumObjective, MaxIterations,
                                     Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(Root[0] == (double)2.0);
  ASSERT(Root[1] == (double)3.0);
}

// The pivots may be supplied in either order: the segment is the same, and so
// is the answer.
TEST(FOABrentRootReversedPivotNominal) {
  double       A[1] = {(double)5.0}, B[1] = {(double)-1.0}, Fwd[1], Bwd[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-9;
  bool         Converged;

  Converged = LUGA2_BrentRootFinding(1, A, B, LineObjective, MaxIterations,
                                     Tolerance, Fwd, NULL);
  ASSERT(Converged);
  Converged = LUGA2_BrentRootFinding(1, B, A, LineObjective, MaxIterations,
                                     Tolerance, Bwd, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Fwd[0] - (double)2.0) <= (double)1.0E-9);
  ASSERT(fabs(Bwd[0] - (double)2.0) <= (double)1.0E-9);
}

// The context reaches the callback: the objective reads its constant from it,
// and a NULL context would make the callback dereference NULL.
TEST(FOABrentRootContextForwardingNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)5.0}, Root[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-12;
  double       Constant      = (double)9.0;
  bool         Converged;

  Converged = LUGA2_BrentRootFinding(1, A, B, OffsetObjective, MaxIterations,
                                     Tolerance, Root, &Constant);
  ASSERT(Converged);

  // The zero of x^2 - 9 on [0, 5] is 3, not the zero of x^2 - 1.
  ASSERT(fabs(Root[0] - (double)3.0) <= (double)1.0E-9);
}

// The minimum of a quadratic lies inside the segment: the Brent search returns
// the minimum itself, and a zero tolerance asks for all the accuracy there is.
TEST(FOABrentMinimumSquareNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)2.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentMinimization(1, A, B, SquareObjective, MaxIterations,
                                      Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(!isnan(Minimum[0]));
  ASSERT(fabs(Minimum[0] - (double)1.0) <= 1.0E-12);
}

// Two components, whose minimum depends on both: the search runs along the
// segment which joins the pivots.
TEST(FOABrentMinimumBowlNominal) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)6.0};
  double       Minimum[2];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentMinimization(2, A, B, BowlObjective, MaxIterations,
                                      Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Minimum[0] - (double)2.0) <= 1.0E-12);
  ASSERT(fabs(Minimum[1] - (double)3.0) <= 1.0E-12);
}

// The pivots may be supplied in either order: the segment is the same.
TEST(FOABrentMinimumReversedPivotNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Fwd[1], Bwd[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentMinimization(1, A, B, SquareObjective, MaxIterations,
                                      Tolerance, Fwd, NULL);
  ASSERT(Converged);
  Converged = LUGA2_BrentMinimization(1, B, A, SquareObjective, MaxIterations,
                                      Tolerance, Bwd, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Fwd[0] - (double)1.0) <= 1.0E-12);
  ASSERT(fabs(Bwd[0] - (double)1.0) <= 1.0E-12);
}

// The context reaches the objective, which places the minimum at its value.
TEST(FOABrentMinimumContextForwardingNominal) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  double       Target        = (double)3.0;
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-12;
  bool         Converged;

  Converged = LUGA2_BrentMinimization(1, A, B, TargetObjective, MaxIterations,
                                      Tolerance, Minimum, &Target);
  ASSERT(Converged);

  ASSERT(fabs(Minimum[0] - (double)3.0) <= (double)1.0E-12);
}

// Two components, a minimum which depends on both and a box which does not
// favour either: the sweeps of conjugate directions reach it, each line search
// being a call to the minimizer the caller supplied.
TEST(FOAPowellBowlMultidimensionalNominal) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)7.0};
  double       Result[2];
  const size_t MaxIterations          = 200;
  const double Tolerance              = (double)1.0E-12;
  const size_t MinimizerMaxIterations = 200;
  bool         Converged;

  Converged = LUGA2_PowellMinimization(
      2, A, B, BowlObjective, MaxIterations, Tolerance,
      LUGA2_GoldenSectionMinimization, MinimizerMaxIterations, Result, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Result[0] - (double)2.0) <= (double)1.0E-10);
  ASSERT(fabs(Result[1] - (double)3.0) <= (double)1.0E-10);
}

// The minimizer is part of the interface, not an implementation detail: the
// same box with Brent line searches, which are exact on a quadratic, lands on
// the minimum itself.
TEST(FOAPowellBrentMinimizerNominal) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)7.0};
  double       Result[2];
  const size_t MaxIterations          = 200;
  const double Tolerance              = (double)1.0E-12;
  const size_t MinimizerMaxIterations = 200;
  bool         Converged;

  Converged = LUGA2_PowellMinimization(2, A, B, BowlObjective, MaxIterations,
                                       Tolerance, LUGA2_BrentMinimization,
                                       MinimizerMaxIterations, Result, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Result[0] - (double)2.0) <= (double)1.0E-12);
  ASSERT(fabs(Result[1] - (double)3.0) <= (double)1.0E-12);
}

// The minimum lies outside the box, so the answer is the corner which holds the
// closest point, and no evaluation leaves the box: the extrapolation of a sweep
// is clipped to the box before it becomes a line search.
TEST(FOAPowellClippedExtrapolationNominal) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)0.5, (double)2.5};
  double       Result[2];
  const size_t MaxIterations          = 200;
  const double Tolerance              = (double)1.0E-12;
  const size_t MinimizerMaxIterations = 200;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_PowellMinimization(
      2, A, B, WatchedBowlObjective, MaxIterations, Tolerance,
      LUGA2_GoldenSectionMinimization, MinimizerMaxIterations, Result, NULL);
  ASSERT(Converged);

  ASSERT(BowlEvaluations > 0);
  ASSERT(PointsOutsideBox == 0);
  ASSERT(fabs(Result[0] - (double)0.5) <= (double)1.0E-10);
  ASSERT(fabs(Result[1] - (double)2.5) <= (double)1.0E-10);
}

// A direct search which starts at the midpoint of the box and refines the mesh
// until the poll size is not greater than the tolerance: the polls walk down to
// the minimum, and every trial point is snapped inside the box.
TEST(FOAMadsBowlMultidimensionalNominal) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)7.0};
  double       Result[2];
  const size_t MaxIterations = 2000;
  const double Tolerance     = (double)1.0E-6;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_MadsMinimization(2, A, B, WatchedBowlObjective,
                                     MaxIterations, Tolerance, Result, NULL);
  ASSERT(Converged);

  ASSERT(BowlEvaluations > 0);
  ASSERT(PointsOutsideBox == 0);
  ASSERT(fabs(Result[0] - (double)2.0) <= Tolerance);
  ASSERT(fabs(Result[1] - (double)3.0) <= Tolerance);
}

// Five components, a floor at (1, 2, 3, 4, 5) and coupled errors: the set of
// directions starts as the five axes of the box, each accepted extrapolation
// replaces one of them by a direction which crosses the box, and the sweeps
// carry the estimate to the floor.
TEST(FOAPowellFiveDimensionalNominal) {
  double       A[5] = {(double)0.0, (double)0.0, (double)0.0, (double)0.0,
                       (double)0.0};
  double       B[5] = {(double)6.0, (double)6.0, (double)6.0, (double)6.0,
                       (double)6.0};
  double       Result[5];
  const size_t MaxIterations          = 200;
  const double Tolerance              = (double)1.0E-12;
  const size_t MinimizerMaxIterations = 400;
  bool         Converged;

  Converged = LUGA2_PowellMinimization(
      5, A, B, CoupledBowlObjective, MaxIterations, Tolerance,
      LUGA2_GoldenSectionMinimization, MinimizerMaxIterations, Result, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Result[0] - (double)1.0) <= (double)1.0E-10);
  ASSERT(fabs(Result[1] - (double)2.0) <= (double)1.0E-10);
  ASSERT(fabs(Result[2] - (double)3.0) <= (double)1.0E-10);
  ASSERT(fabs(Result[3] - (double)4.0) <= (double)1.0E-10);
  ASSERT(fabs(Result[4] - (double)5.0) <= (double)1.0E-10);
  ASSERT(CoupledBowlObjective(5, Result, NULL) <= (double)1.0E-20);
}

// The frame of the fifth dimension is as wide as the space and its bases are
// the first five primes, so the polls turn in it and not only along the axes:
// the walk reaches a floor the box holds whatever the coupling between the
// components of the objective.
TEST(FOAMadsFiveDimensionalNominal) {
  double       A[5] = {(double)0.0, (double)0.0, (double)0.0, (double)0.0,
                       (double)0.0};
  double       B[5] = {(double)6.0, (double)6.0, (double)6.0, (double)6.0,
                       (double)6.0};
  double       Result[5];
  const size_t MaxIterations = 1000;
  const double Tolerance     = (double)1.0E-12;
  bool         Converged;

  Converged = LUGA2_MadsMinimization(5, A, B, CoupledBowlObjective,
                                     MaxIterations, Tolerance, Result, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Result[0] - (double)1.0) <= (double)1.0E-10);
  ASSERT(fabs(Result[1] - (double)2.0) <= (double)1.0E-10);
  ASSERT(fabs(Result[2] - (double)3.0) <= (double)1.0E-10);
  ASSERT(fabs(Result[3] - (double)4.0) <= (double)1.0E-10);
  ASSERT(fabs(Result[4] - (double)5.0) <= (double)1.0E-10);
  ASSERT(Result[0] >= A[0] && Result[1] >= A[1] && Result[2] >= A[2] &&
         Result[3] >= A[3] && Result[4] >= A[4]);
  ASSERT(Result[0] <= B[0] && Result[1] <= B[1] && Result[2] <= B[2] &&
         Result[3] <= B[3] && Result[4] <= B[4]);
}

TEST_SUITE(FOACFunctionalNominalSuite,
           FOAOneDimensionalNominal,
           FOAMultidimensionalSegmentNominal,
           FOAReversedPivotNominal,
           FOAContextForwardingNominal,
           FOANullContextNominal,
           FOACallbackProtocolNominal,
           FOASquareOneDimensionalNominal,
           FOABowlMultidimensionalNominal,
           FOAReversedPivotMinimizationNominal,
           FOAMinimumContextForwardingNominal,
           FOAMinimumNullContextNominal,
           FOAMinimumCallbackProtocolNominal,
           FOABrentRootOneDimensionalNominal,
           FOABrentRootMultidimensionalSegmentNominal,
           FOABrentRootReversedPivotNominal,
           FOABrentRootContextForwardingNominal,
           FOABrentMinimumSquareNominal,
           FOABrentMinimumBowlNominal,
           FOABrentMinimumReversedPivotNominal,
           FOABrentMinimumContextForwardingNominal,
           FOAPowellBowlMultidimensionalNominal,
           FOAPowellBrentMinimizerNominal,
           FOAPowellClippedExtrapolationNominal,
           FOAMadsBowlMultidimensionalNominal,
           FOAPowellFiveDimensionalNominal,
           FOAMadsFiveDimensionalNominal);

// A minimum at a pivot is approached but never reached: the bracket collapses
// onto the end of the segment which holds it.
TEST(FOAMinimumAtPivotEdgeCase) {
  double       A[1] = {(double)2.0}, B[1] = {(double)5.0}, Minimum[1];
  double       Target        = (double)2.0;
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, TargetObjective, MaxIterations, Tolerance, Minimum, &Target);
  ASSERT(Converged);

  ASSERT(Minimum[0] >= (double)2.0);
  ASSERT(Minimum[0] - (double)2.0 <= 1.0E-12);

  // The same at the right pivot, where the segment ends at the minimum.
  A[0]   = (double)0.0;
  B[0]   = (double)3.0;
  Target = (double)3.0;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, TargetObjective, MaxIterations, Tolerance, Minimum, &Target);
  ASSERT(Converged);

  ASSERT(Minimum[0] <= (double)3.0);
  ASSERT((double)3.0 - Minimum[0] <= 1.0E-12);
}

// The tolerance measures the bracket, not the value of the objective: a steep
// valley is left while its value at the estimate is still large.
TEST(FOAToleranceNotResidualEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)2.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-3;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, SteepObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Minimum[0] - (double)0.7) <= (double)1.0E-3);
  ASSERT(SteepObjective(1, &Minimum[0], NULL) >= (double)1.0E-3);
}

// The bracket keeps a factor rho per iteration, so the iteration cap and not
// the tolerance sets the accuracy when the cap comes first.
TEST(FOAMinimumIterationCapAccuracyEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)2.0}, Minimum[1];
  const size_t MaxIterations = 10;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, SquareObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(fabs(Minimum[0] - (double)1.0) <= 0.0082);

  // Two interior points before the loop and one point per iteration.
  A[0] = (double)0.0;
  B[0] = (double)4.0;

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordingObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 12);
}

// Pivots of enormous size with opposite sign: the interior points are convex
// combinations of them, and the search must not form a difference between the
// two which overflows.
TEST(FOAExtremePivotEdgeCase) {
  double       A[1] = {(double)1.0E308}, B[1] = {(double)-1.0E308}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, AbsObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(!isnan(Minimum[0]));
  ASSERT(Minimum[0] == (double)0.0);
}

// The segment spans twice the range of the type: the difference between its
// ends and the length restored from the halves both overflow, so the length
// saturates at the largest value of the type and no exception is raised.
TEST(FOAMinimumOverflowEdgeCase) {
  double       A[1] = {(double)-DBL_MAX}, B[1] = {(double)DBL_MAX};
  double       Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  feclearexcept(FE_OVERFLOW);

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, AbsObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(fetestexcept(FE_OVERFLOW) == 0);
  ASSERT(!isnan(Minimum[0]));
  ASSERT(fabs(Minimum[0]) <= DBL_EPSILON * DBL_MAX);
}

// The segment spans twice the range of the type: a tolerance equal to the
// largest value of the type covers half of it, and the midpoint of the segment
// is nine tenths of a value away from the minimum, so the search cannot stop
// before it evaluates.
TEST(FOAMinimumHugeBracketEdgeCase) {
  double       A[1] = {(double)-DBL_MAX}, B[1] = {(double)DBL_MAX};
  double       Minimum[1];
  const double Minimizer     = (double)0.9 * DBL_MAX;
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)DBL_MAX;
  bool         Converged;

  ResetRecording();
  feclearexcept(FE_OVERFLOW);

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordedVObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(fetestexcept(FE_OVERFLOW) == 0);
  ASSERT(RecordedCount > 0);
  ASSERT(fabs(Minimum[0] - Minimizer) <= Tolerance / (double)2.0);
}

// The objective changes sign at 2 between -Inf and +Inf: the search reads the
// sign of the pair like the sign of any other, and it forms no NaN from the
// infinities.
TEST(FOABisectionInfiniteValueEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Root[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  feclearexcept(FE_INVALID);

  Converged = LUGA2_BisectionRootFinding(1, A, B, InfiniteStepObjective,
                                         MaxIterations, Tolerance, Root, NULL);
  ASSERT(Converged);
  ASSERT(!isnan(Root[0]));
  ASSERT(fabs(Root[0] - (double)2.0) <= 1.0E-12);

  Converged = LUGA2_BrentRootFinding(1, A, B, InfiniteStepObjective,
                                     MaxIterations, Tolerance, Root, NULL);
  ASSERT(Converged);
  ASSERT(!isnan(Root[0]));
  ASSERT(fabs(Root[0] - (double)2.0) <= 1.0E-12);

  ASSERT(fetestexcept(FE_INVALID) == 0);
}

// An infinite tolerance is accepted, and the residual test it feeds is
// satisfied at the first midpoint: the two pivots are the only other points
// the search evaluates before it stops.
TEST(FOABisectionInfiniteToleranceEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Root[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)INFINITY;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BisectionRootFinding(1, A, B, RecordingObjective,
                                         MaxIterations, Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(Root[0] == (double)2.0);
  ASSERT(RecordedCount == 3);
}

// An infinite tolerance is accepted, and the bracket test it feeds is
// satisfied before the first evaluation: the midpoint of the segment is the
// answer, and no point of the segment is evaluated.
TEST(FOAGoldenSectionInfiniteToleranceEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)INFINITY;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordingObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(Minimum[0] == (double)2.0);
  ASSERT(RecordedCount == 0);
}

// Two pivots of enormous size with the same sign: their sum overflows, so the
// midpoint must be formed from their halves. The zero of the objective is that
// midpoint, which the search returns at once.
TEST(FOARootOverflowEdgeCase) {
  double       A[1] = {(double)1.0E308}, B[1] = {(double)1.5E308}, Root[1];
  double       Target        = (double)1.25E308;
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  feclearexcept(FE_OVERFLOW);

  Converged = LUGA2_BisectionRootFinding(
      1, A, B, TargetLineObjective, MaxIterations, Tolerance, Root, &Target);
  ASSERT(Converged);

  ASSERT(fetestexcept(FE_OVERFLOW) == 0);
  ASSERT(fabs(Root[0] - Target) <= 1.0E293);
}

// The pivots are two neighbouring numbers: there is no room for an interior
// point, so the segment is returned unchanged and nothing is evaluated.
TEST(FOAMinimumCollapsedBracketEdgeCase) {
  double       A[1] = {(double)1.0E16}, B[1] = {(double)1.0E16 + (double)2.0};
  double       Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, ConstantObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(Minimum[0] == (double)1.0E16);
}

// The objective has a shallow valley at 2.5 and a deep one at 1: golden section
// needs no more than unimodality, so it returns the local minimum it saw and
// reports nothing.
TEST(FOANonUnimodalEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, DeceptiveObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Minimum[0] - (double)2.5) <= 1.0E-6);

  // The value of the global minimum is -1 at x = 1, which is not what the
  // estimate holds.
  ASSERT(DeceptiveObjective(1, &Minimum[0], NULL) > (double)-1.0E-3);
}

// A tolerance which covers the whole segment settles on its midpoint at once;
// just below that width the bracket has to shrink first.
TEST(FOAToleranceCoversSegmentEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  bool         Converged;

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordingObjective, MaxIterations, (double)4.0, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(Minimum[0] == (double)2.0);

  // At 3.9 the bracket of width 4 does not satisfy the rule: two interior
  // points are evaluated, and one more after the width of the bracket has
  // fallen to 2.472, which leaves the midpoint of [0, 0.618] of the segment.
  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordingObjective, MaxIterations, (double)3.9, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(RecordedCount == 3);
  ASSERT(fabs(Minimum[0] - (double)1.2360679774997898) <= 1.0E-12);
}

// A constant objective gives three points of equal value to every iteration:
// each tie keeps the right part of the bracket, so the estimate runs to the
// right pivot.
TEST(FOAFlatObjectiveEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, ConstantObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Minimum[0] - (double)4.0) <= 1.0E-12);
}

// An objective which is undefined everywhere stops the search at the first
// comparison, after the two interior points.
TEST(FOAMinimumNaNAtStartEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, AlwaysNaNObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));
  ASSERT(RecordedCount == 2);
}

// An objective which becomes undefined part of the way through stops the search
// at the point which returned it.
TEST(FOANaNEncounteredEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, NaNObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));
}

// A NaN which appears at a point refined inside the loop, and not at the two
// with which the search opens, stops the search at that point. Which end of the
// bracket is refined decides the branch, so both are exercised.
TEST(FOAMinimumNaNInsideLoopEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  // (x - 1)^2 is smaller at the left interior point, so that end is refined
  // first, and the new point lies below the edge at 1.
  ResetRecording();
  Converged =
      LUGA2_GoldenSectionMinimization(1, A, B, RecordingLowEdgeNaNObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));
  ASSERT(RecordedCount == 3);

  // (x - 2.5)^2 is smaller at the right interior point, so that end is refined
  // first, and the new point lies above the edge at 2.7.
  ResetRecording();
  Converged =
      LUGA2_GoldenSectionMinimization(1, A, B, RecordingPartialNaNObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));
  ASSERT(RecordedCount == 3);
}

// A zero at a pivot is an exact answer: the sign change is at the pivot
// itself, the pivot is returned unchanged, and no iteration is needed.
TEST(FOAExactZeroAtPivotEdgeCase) {
  double       A[1] = {(double)2.0}, B[1] = {(double)5.0}, Root[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();
  Converged = LUGA2_BisectionRootFinding(1, A, B, RecordingObjective,
                                         MaxIterations, Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(Root[0] == (double)2.0);
  ASSERT(RecordedCount == 2);

  // The same at the right pivot, where x - 2 already vanishes.
  A[0] = (double)-1.0;
  B[0] = (double)2.0;

  ResetRecording();
  Converged = LUGA2_BisectionRootFinding(1, A, B, RecordingObjective,
                                         MaxIterations, Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(Root[0] == (double)2.0);
  ASSERT(RecordedCount == 2);
}

// The second midpoint of the bracket lands exactly on the zero: the residual
// stop fires with Tolerance = 0, although no pivot vanishes.
TEST(FOAExactZeroAtMidpointEdgeCase) {
  double       A[1] = {(double)3.0}, B[1] = {(double)-1.0}, Root[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BisectionRootFinding(1, A, B, LineObjective, MaxIterations,
                                         Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(Root[0] == (double)2.0);
}

// Two adjacent representable pivots: no point lies strictly between them, so
// the search returns the last estimate instead of halving the bracket forever.
TEST(FOACollapsedBracketEdgeCase) {
  double       A[1] = {(double)1.0E16}, B[1] = {(double)1.0E16 + (double)2.0};
  double       Root[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BisectionRootFinding(1, A, B, UlpStepObjective,
                                         MaxIterations, Tolerance, Root, NULL);
  ASSERT(Converged);

  // The midpoint of the two ends rounds back to the left one: the bracket
  // cannot be split, and the result is one of its ends.
  ASSERT(Root[0] == A[0]);
}

// The cap stops the search before the tolerance is met: the estimate is the
// fourth midpoint of the segment, and it is within |B - A| / 2^4 of the zero.
// The values are exact in binary, so they are pinned without a tolerance.
TEST(FOAIterationCapAccuracyEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)7.0}, Root[1];
  const size_t MaxIterations = 4;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BisectionRootFinding(1, A, B, LineObjective, MaxIterations,
                                         Tolerance, Root, NULL);
  ASSERT(!Converged);

  ASSERT(Root[0] == (double)2.1875);
  ASSERT(fabs(Root[0] - (double)2.0) <= (double)7.0 / (double)16.0);
}

// An objective which only reports a sign has a sign change but no zero: the
// residual stop never fires, and the bracket collapses onto the change.
TEST(FOASignOnlyObjectiveEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Root[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BisectionRootFinding(1, A, B, StepObjective, MaxIterations,
                                         Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Root[0] - (double)2.0) <= DBL_EPSILON);
}

// Values whose product overflows or underflows still bracket the sign change:
// the ends are compared through their sign, not through their product.
TEST(FOAScaledSignObjectiveEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0};
  double       Huge[1], Tiny[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BisectionRootFinding(1, A, B, HugeStepObjective,
                                         MaxIterations, Tolerance, Huge, NULL);
  ASSERT(Converged);
  Converged = LUGA2_BisectionRootFinding(1, A, B, TinyStepObjective,
                                         MaxIterations, Tolerance, Tiny, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Huge[0] - (double)2.0) <= (double)1.0E-12);
  ASSERT(fabs(Tiny[0] - (double)2.0) <= (double)1.0E-12);
}

// A value without a sign terminates the search: the bracket cannot be updated
// with it, so the point is reported as having no answer.
TEST(FOANaNObjectiveEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Root[1];
  double       Low[1] = {(double)0.0}, High[1] = {(double)5.0};
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  // NaN at a pivot.
  Converged = LUGA2_BisectionRootFinding(1, A, B, NaNObjective, MaxIterations,
                                         Tolerance, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  // NaN at a midpoint.
  Converged = LUGA2_BisectionRootFinding(1, Low, High, GapNaNObjective,
                                         MaxIterations, Tolerance, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));
}

// The result buffer must not overlap a pivot: the NaN fill runs before the
// pivots are read, so an overlapping buffer is poisoned, and the call reports
// the absence of an answer without evaluating the objective. There is no
// Fortran counterpart, because the Fortran result is a new array and cannot
// overlap the pivots.
TEST(FOAOverlappingRootEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)5.0};
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();

  // Root aliases the left pivot, whose value the fill turns into NaN.
  Converged = LUGA2_BisectionRootFinding(1, A, B, RecordingObjective,
                                         MaxIterations, Tolerance, A, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(A[0]));
  ASSERT(RecordedCount == 0);

  // Root aliases the right pivot.
  A[0] = (double)0.0;
  B[0] = (double)5.0;

  ResetRecording();

  Converged = LUGA2_BisectionRootFinding(1, A, B, RecordingObjective,
                                         MaxIterations, Tolerance, B, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(B[0]));
  ASSERT(RecordedCount == 0);
}

// A NaN pivot must not be mistaken for a bracket: it is the absence of a sign.
TEST(FOANaNPivotEdgeCase) {
  double       A[1] = {(double)NAN}, B[1] = {(double)4.0}, Root[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BisectionRootFinding(1, A, B, LineObjective, MaxIterations,
                                         Tolerance, Root, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Root[0]));
}

// An infinite pivot has no finite midpoint, so the segment cannot be halved:
// the call is rejected before the objective is evaluated.
TEST(FOAInfinitePivotEdgeCase) {
  double       A[1] = {(double)INFINITY}, B[1] = {(double)4.0}, Root[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();
  Converged = LUGA2_BisectionRootFinding(1, A, B, RecordingObjective,
                                         MaxIterations, Tolerance, Root, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Root[0]));

  // The same with the infinite value on the right: both ends are validated.
  A[0] = (double)0.0;
  B[0] = (double)INFINITY;

  ResetRecording();
  Converged = LUGA2_BisectionRootFinding(1, A, B, RecordingObjective,
                                         MaxIterations, Tolerance, Root, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Root[0]));
}

// Pivots on the same side of zero do not bracket it: the routine reports the
// absence of an answer instead of returning a point which is not one.
TEST(FOAUnbracketedPivotEdgeCase) {
  double       A[1] = {(double)2.0}, B[1] = {(double)5.0}, Root[1];
  double       Low[1] = {(double)0.0}, High[1] = {(double)4.0};
  const size_t MaxIterations = 100;
  bool         Converged;

  Converged = LUGA2_BisectionRootFinding(1, A, B, QuadraticObjective,
                                         MaxIterations, 0.0, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  Converged = LUGA2_BisectionRootFinding(1, Low, High, ConstantObjective,
                                         MaxIterations, 0.0, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));
}

// A negative residual bound can never be met, so the call is rejected before
// the objective is evaluated.
TEST(FOANegativeToleranceEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0}, Root[1];
  const size_t MaxIterations = 100;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BisectionRootFinding(
      1, A, B, RecordingObjective, MaxIterations, (double)-1.0E-6, Root, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Root[0]));
}

// A NaN residual bound cannot be compared with, so the call is rejected.
TEST(FOANaNToleranceEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0}, Root[1];
  const size_t MaxIterations = 100;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BisectionRootFinding(
      1, A, B, RecordingObjective, MaxIterations, (double)NAN, Root, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Root[0]));
}

// A cap of zero leaves no iteration to perform, so the call is rejected.
TEST(FOAZeroIterationsEdgeCase) {
  double A[1] = {(double)0.0}, B[1] = {(double)3.0}, Root[1];
  bool   Converged;

  ResetRecording();

  Converged = LUGA2_BisectionRootFinding(1, A, B, RecordingObjective, 0, 0.0,
                                         Root, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Root[0]));
}

// An empty space has no component to write: the routine is a no-op, and the
// caller buffer is left as it was.
TEST(FOAEmptySpaceEdgeCase) {
  double Root[1] = {(double)42.0};
  bool   Converged;

  ResetRecording();

  Converged =
      LUGA2_BisectionRootFinding(0, NULL, NULL, NULL, 100, 0.0, Root, NULL);
  ASSERT(Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(Root[0] == (double)42.0);
}

// A size_t above HUGE(0_C_SIZE_T) arrives at the Fortran side as a negative
// integer. Like Dimension = 0, it describes no component, so every algorithm
// must return before touching a pivot or a result buffer.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
TEST(FOAWrappedDimensionEdgeCase) {
  double Root[1]    = {(double)42.0};
  double Minimum[1] = {(double)42.0};
  bool   Converged;

  ResetRecording();

  Converged = LUGA2_BisectionRootFinding(
      (size_t)-1, NULL, NULL, RecordingObjective, 100, 0.0, Root, NULL);
  ASSERT(Converged);
  Converged = LUGA2_GoldenSectionMinimization(
      (size_t)-1, NULL, NULL, RecordingObjective, 100, 0.0, Minimum, NULL);
  ASSERT(Converged);
  Converged = LUGA2_BrentRootFinding((size_t)-1, NULL, NULL, RecordingObjective,
                                     100, 0.0, Root, NULL);
  ASSERT(Converged);
  Converged = LUGA2_BrentMinimization(
      (size_t)-1, NULL, NULL, RecordingObjective, 100, 0.0, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(Root[0] == (double)42.0);
  ASSERT(Minimum[0] == (double)42.0);
}
#pragma GCC diagnostic pop

// A wrapped iteration cap is a rejection, just like a zero cap. The result is
// therefore NaN and the objective is never evaluated.
TEST(FOAWrappedIterationsEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0};
  double       Root[1] = {(double)42.0}, Minimum[1] = {(double)42.0};
  const size_t Wrapped = (size_t)-1;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BisectionRootFinding(1, A, B, RecordingObjective, Wrapped,
                                         0.0, Root, NULL);
  ASSERT(!Converged);
  Converged = LUGA2_GoldenSectionMinimization(1, A, B, RecordingObjective,
                                              Wrapped, 0.0, Minimum, NULL);
  ASSERT(!Converged);
  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, Wrapped, 0.0,
                                     Root, NULL);
  ASSERT(!Converged);
  Converged = LUGA2_BrentMinimization(1, A, B, RecordingObjective, Wrapped, 0.0,
                                      Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Root[0]));
  ASSERT(isnan(Minimum[0]));
}

// A NULL pivot is a rejection: the routine reports it instead of reading an
// address the caller does not own.
TEST(FOANullPivotEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0}, Root[1];
  const size_t MaxIterations = 100;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BisectionRootFinding(1, NULL, B, RecordingObjective,
                                         MaxIterations, 0.0, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  Converged = LUGA2_BisectionRootFinding(1, A, NULL, RecordingObjective,
                                         MaxIterations, 0.0, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  ASSERT(RecordedCount == 0);
}

// A NULL objective is a rejection: there is nothing to evaluate.
TEST(FOANullObjectiveEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0}, Root[1];
  const size_t MaxIterations = 100;
  bool         Converged;

  Converged =
      LUGA2_BisectionRootFinding(1, A, B, NULL, MaxIterations, 0.0, Root, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Root[0]));
}

// A NULL result buffer is a rejection before anything is evaluated.
TEST(FOANullRootEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0};
  const size_t MaxIterations = 100;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BisectionRootFinding(1, A, B, RecordingObjective,
                                         MaxIterations, 0.0, NULL, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);
}

// A result buffer which overlaps a pivot is filled with NaN before the pivots
// are read, so the segment itself is undefined and the call reports it.
TEST(FOAMinimumOverlappingBufferEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0};
  const size_t MaxIterations = 200;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, SquareObjective, MaxIterations, (double)0.0, A, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(A[0]));
}

// A NaN pivot is not a segment: the call is rejected before the objective is
// evaluated, whatever the objective does with its argument.
TEST(FOAMinimumNaNPivotEdgeCase) {
  double       A[1] = {(double)NAN}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordingObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Minimum[0]));
}

// An infinite pivot has no finite length, so the segment cannot be measured:
// the call is rejected before the objective is evaluated.
TEST(FOAMinimumInfinitePivotEdgeCase) {
  double       A[1] = {(double)-INFINITY}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordingObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Minimum[0]));

  // The same with the infinite value on the right: both ends are validated.
  A[0] = (double)0.0;
  B[0] = (double)INFINITY;

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordingObjective, MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Minimum[0]));
}

// A negative tolerance is a rejection before anything is evaluated.
TEST(FOAMinimumNegativeToleranceEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0}, Minimum[1];
  const size_t MaxIterations = 100;
  bool         Converged;

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordingObjective, MaxIterations, (double)-1.0, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));
  ASSERT(RecordedCount == 0);
}

// An undefined tolerance is a rejection before anything is evaluated.
TEST(FOAMinimumNaNToleranceEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0}, Minimum[1];
  const size_t MaxIterations = 100;
  bool         Converged;

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordingObjective, MaxIterations, (double)NAN, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));
  ASSERT(RecordedCount == 0);
}

// Without iterations there is no estimate to report.
TEST(FOAMinimumZeroIterationsEdgeCase) {
  double A[1] = {(double)0.0}, B[1] = {(double)3.0}, Minimum[1];
  bool   Converged;

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(1, A, B, RecordingObjective, 0,
                                              (double)0.0, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));
  ASSERT(RecordedCount == 0);
}

// A segment without components has no minimum to look for.
TEST(FOAMinimumEmptySpaceEdgeCase) {
  ResetRecording();
  bool Converged;

  Converged = LUGA2_GoldenSectionMinimization(0, NULL, NULL, RecordingObjective,
                                              100, (double)0.0, NULL, NULL);
  ASSERT(Converged);

  ASSERT(RecordedCount == 0);
}

// A missing pivot is a rejection before anything is evaluated.
TEST(FOAMinimumNullPivotEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0}, Minimum[1];
  const size_t MaxIterations = 100;
  bool         Converged;

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(1, NULL, B, RecordingObjective,
                                              MaxIterations, (double)0.0,
                                              Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(1, A, NULL, RecordingObjective,
                                              MaxIterations, (double)0.0,
                                              Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));
  ASSERT(RecordedCount == 0);
}

// A missing objective is a rejection before anything is evaluated.
TEST(FOAMinimumNullObjectiveEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0}, Minimum[1];
  const size_t MaxIterations = 100;
  bool         Converged;

  Converged = LUGA2_GoldenSectionMinimization(1, A, B, NULL, MaxIterations,
                                              (double)0.0, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));
}

// A NULL result buffer is a rejection before anything is evaluated.
TEST(FOAMinimumNullResultEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)3.0};
  const size_t MaxIterations = 100;
  bool         Converged;

  ResetRecording();
  Converged = LUGA2_GoldenSectionMinimization(
      1, A, B, RecordingObjective, MaxIterations, (double)0.0, NULL, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);
}

// A linear objective is solved by the secant step of the first iteration: both
// pivots are evaluated first, the interpolation lands on the zero, and the
// search ends there. The values are exact in binary, so they are pinned.
TEST(FOABrentRootSecantEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)5.0}, Root[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, MaxIterations,
                                     Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(RecordedCount == 3);
  ASSERT(RecordedPoints[0] == (double)0.0);
  ASSERT(RecordedPoints[1] == (double)5.0);
  ASSERT(RecordedPoints[2] == (double)2.0);
  ASSERT(Root[0] == (double)2.0);
}

// A zero at a pivot is an exact answer: the pivot is returned unchanged, and no
// iteration is needed.
TEST(FOABrentRootExactZeroAtPivotEdgeCase) {
  double       A[1] = {(double)2.0}, B[1] = {(double)5.0}, Root[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, MaxIterations,
                                     Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(Root[0] == (double)2.0);
  ASSERT(RecordedCount == 2);

  // The same at the right pivot, where x - 2 already vanishes.
  A[0] = (double)-1.0;
  B[0] = (double)2.0;

  ResetRecording();

  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, MaxIterations,
                                     Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(Root[0] == (double)2.0);
  ASSERT(RecordedCount == 2);
}

// An objective which only reports a sign has a sign change but no zero: the
// residual stop never fires, so the bracket collapses onto the change.
TEST(FOABrentRootSignOnlyEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Root[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentRootFinding(1, A, B, StepObjective, MaxIterations,
                                     Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Root[0] - (double)2.0) <= (double)1.0E-12);
}

// Two adjacent representable pivots: no point lies strictly between them, so
// the estimate cannot move and one of the ends is the answer.
TEST(FOABrentRootCollapsedBracketEdgeCase) {
  double       A[1] = {(double)1.0E16}, B[1] = {(double)1.0E16 + (double)2.0};
  double       Root[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentRootFinding(1, A, B, UlpStepObjective, MaxIterations,
                                     Tolerance, Root, NULL);
  ASSERT(Converged);

  ASSERT(Root[0] == A[0] || Root[0] == B[0]);
}

// The zero of x^2 - 2 is sqrt(2), which no interpolation can land on exactly:
// the last step is smaller than the spacing of the parameter around the
// estimate, so the step is replaced by one spacing unit towards the centre of
// the bracket, and the zero is resolved to the last bit of the type.
TEST(FOABrentRootSpacingStepEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Root[1];
  double       Offset        = (double)2.0;
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentRootFinding(1, A, B, OffsetObjective, MaxIterations,
                                     Tolerance, Root, &Offset);
  ASSERT(Converged);

  ASSERT(fabs(Root[0] - sqrt((double)2.0)) <=
         2.0 * DBL_EPSILON * sqrt((double)2.0));
  ASSERT(fabs(Root[0] * Root[0] - (double)2.0) <= 4.0 * DBL_EPSILON);
}

// A value without a sign terminates the search: the bracket cannot be updated
// with it, so the point is reported as having no answer.
TEST(FOABrentRootNaNObjectiveEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Root[1];
  double       Low[1] = {(double)0.0}, High[1] = {(double)5.0};
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  // NaN at a pivot.
  Converged = LUGA2_BrentRootFinding(1, A, B, NaNObjective, MaxIterations,
                                     Tolerance, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  // NaN at an interpolated point.
  Converged = LUGA2_BrentRootFinding(1, Low, High, GapNaNObjective,
                                     MaxIterations, Tolerance, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));
}

// The iteration cap, and not the tolerance, sets the accuracy when the cap
// comes first: one iteration from the midpoint of [0, 4] finds nothing better
// than the midpoint itself, so the midpoint is the estimate.
TEST(FOABrentMinimumIterationCapAccuracyEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 1;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentMinimization(1, A, B, DeceptiveObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(Minimum[0] == (double)2.0);
}

// A parabola is fitted exactly by the three estimates, so the search reaches
// the minimum itself in four evaluations. A zero parabolic step is not a
// reason to stop while the bracket is wide, so the search narrows the bracket
// to the resolution of the type and keeps the exact minimum.
TEST(FOABrentMinimumParabolicConvergenceEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BrentMinimization(1, A, B, RecordingSquareObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(RecordedCount > (size_t)4);
  ASSERT(RecordedCount < MaxIterations);
  ASSERT(Minimum[0] == (double)1.0);
}

// A tolerance which covers the whole segment settles on its midpoint at once,
// before the objective is evaluated at all.
TEST(FOABrentMinimumToleranceCoversSegmentEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  bool         Converged;

  ResetRecording();

  Converged =
      LUGA2_BrentMinimization(1, A, B, RecordingSquareObjective, MaxIterations,
                              (double)4.0, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(Minimum[0] == (double)2.0);
}

// A tolerance which is coarse but does not cover the segment: every step below
// it is replaced by a nudge as long as the tolerance itself, which lands on the
// end of the bracket instead of splitting it. The bracket then narrows by one
// tolerance per iteration, so a cap of five iterations stops the search before
// the bracket is twice the tolerance wide; the estimate it holds is still
// inside the tolerance of the minimum.
TEST(FOABrentMinimumToleranceNudgeEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 5;
  const double Tolerance     = (double)0.2;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BrentMinimization(1, A, B, RecordingSquareObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  // The midpoint and one estimate per iteration: the cap ends a search which
  // the tolerance would have ended one iteration later.
  ASSERT(RecordedCount == MaxIterations + 1);
  ASSERT(fabs(Minimum[0] - (double)1.0) <= Tolerance);
}

// A tolerance which is fine: the search ends as soon as the bracket is no wider
// than twice the tolerance, and the number of evaluations does not depend on
// the cap at all, so it is the tolerance and not the cap which ends it.
TEST(FOABrentMinimumToleranceExitEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  double       Wide[1];
  const size_t MaxIterations = 200;
  const size_t WideCap       = 1000;
  const double Tolerance     = (double)1.0E-3;
  size_t       Count;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BrentMinimization(1, A, B, RecordingSquareObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  Count = RecordedCount;

  ResetRecording();

  Converged = LUGA2_BrentMinimization(1, A, B, RecordingSquareObjective,
                                      WideCap, Tolerance, Wide, NULL);
  ASSERT(Converged);

  // The same evaluations for ten times the cap, and far fewer than the cap
  // allows: the bracket reaches the tolerance first.
  ASSERT(Count == (size_t)6);
  ASSERT(RecordedCount == Count);
  ASSERT(fabs(Minimum[0] - (double)1.0) <= Tolerance);
  ASSERT(fabs(Wide[0] - (double)1.0) <= Tolerance);
}

// A flat objective gives every point the same value, so every point of the
// segment is a minimizer and no estimate is better than the one held, but each
// tie still narrows the bracket: the search ends as soon as the bracket is no
// wider than twice the tolerance, and the estimate it holds is the answer.
TEST(FOABrentMinimumFlatObjectiveEdgeCase) {
  double       A[1] = {(double)0.5}, B[1] = {(double)1.5}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.3;
  bool         Converged;

  Converged = LUGA2_BrentMinimization(1, A, B, ConstantObjective, MaxIterations,
                                      Tolerance, Minimum, NULL);
  ASSERT(Converged);

  // The midpoint is a minimizer like every other point of the segment, so the
  // estimate is measured against it.
  ASSERT(Minimum[0] >= A[0]);
  ASSERT(Minimum[0] <= B[0]);
  ASSERT(fabs(Minimum[0] - (double)1.0) <= 2.0 * Tolerance);
}

// A minimum at a pivot is approached but never reached: the bracket collapses
// onto the end of the segment which holds it.
TEST(FOABrentMinimumAtPivotEdgeCase) {
  double       A[1] = {(double)2.0}, B[1] = {(double)5.0}, Minimum[1];
  double       Target        = (double)2.0;
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentMinimization(1, A, B, TargetObjective, MaxIterations,
                                      Tolerance, Minimum, &Target);
  ASSERT(Converged);

  ASSERT(Minimum[0] >= (double)2.0);
  ASSERT(Minimum[0] - (double)2.0 <= 1.0E-12);

  // The same at the right pivot, where the segment ends at the minimum.
  A[0]   = (double)0.0;
  B[0]   = (double)3.0;
  Target = (double)3.0;

  Converged = LUGA2_BrentMinimization(1, A, B, TargetObjective, MaxIterations,
                                      Tolerance, Minimum, &Target);
  ASSERT(Converged);

  ASSERT(Minimum[0] <= (double)3.0);
  ASSERT((double)3.0 - Minimum[0] <= 1.0E-12);
}

// The objective has a shallow valley at 2.5 and a deep one at 1: the search
// returns the local minimum it saw and reports nothing.
TEST(FOABrentMinimumNonUnimodalEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentMinimization(1, A, B, DeceptiveObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(fabs(Minimum[0] - (double)2.5) <= (double)1.0E-6);
  ASSERT(DeceptiveObjective(1, &Minimum[0], NULL) > (double)-1.0E-3);
}

// Strictly unimodal V objectives whose parabola proposes an end of the bracket
// or the estimate itself while the bracket is wide: the search falls back to
// golden-section steps and reaches the minimum instead of reporting false
// convergence.
TEST(FOABrentMinimumAsymmetricVEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)1.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentMinimization(1, A, B, AsymmetricVObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(Converged);
  ASSERT(fabs(Minimum[0] - (double)0.8) <= (double)1.0E-12);

  Converged = LUGA2_BrentMinimization(1, A, B, SlopedVObjective, MaxIterations,
                                      Tolerance, Minimum, NULL);
  ASSERT(Converged);
  ASSERT(fabs(Minimum[0] - (double)0.4) <= (double)1.0E-12);
}

// A positive tolerance with a V whose minimum is at 0.25: the parabolic step
// falls on an end or on the estimate while the bracket is still wide, the
// golden fallback is shorter than the tolerance floor, and the clamp chooses
// the next point above an estimate left of the midpoint.
TEST(FOABrentMinimumToleranceResolutionEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)1.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-8;
  bool         Converged;

  Converged = LUGA2_BrentMinimization(1, A, B, QuarterVObjective, MaxIterations,
                                      Tolerance, Minimum, NULL);
  ASSERT(Converged);
  ASSERT(fabs(Minimum[0] - (double)0.25) <= Tolerance);
}

// Pivots of enormous size and opposite sign: the points of the segment are
// convex combinations of them, and the minimum at their midpoint is reached
// without forming their difference.
TEST(FOABrentMinimumExtremePivotEdgeCase) {
  double       A[1] = {(double)1.0E308}, B[1] = {(double)-1.0E308};
  double       Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  Converged = LUGA2_BrentMinimization(1, A, B, AbsObjective, MaxIterations,
                                      Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(!isnan(Minimum[0]));
  ASSERT(Minimum[0] == (double)0.0);
}

// The segment spans twice the range of the type: the length restored from the
// halves overflows, so it saturates at the largest value of the type and no
// exception is raised.
TEST(FOABrentMinimumOverflowEdgeCase) {
  double       A[1] = {(double)-DBL_MAX}, B[1] = {(double)DBL_MAX};
  double       Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  feclearexcept(FE_OVERFLOW);

  Converged = LUGA2_BrentMinimization(1, A, B, AbsObjective, MaxIterations,
                                      Tolerance, Minimum, NULL);
  ASSERT(Converged);

  ASSERT(fetestexcept(FE_OVERFLOW) == 0);
  ASSERT(!isnan(Minimum[0]));
  ASSERT(fabs(Minimum[0]) <= DBL_EPSILON * DBL_MAX);
}

// An objective which is undefined everywhere stops the search at the first
// estimate, which is the midpoint of the segment.
TEST(FOABrentMinimumNaNObjectiveEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BrentMinimization(1, A, B, AlwaysNaNObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));
  ASSERT(RecordedCount == 1);
}

// The objective is defined at the first estimates but not everywhere on the
// segment: the estimate which lands where it has no value stops the search, and
// the answer is reported as missing instead of as a point which cannot be
// compared.
TEST(FOABrentMinimumNaNEncounteredEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)4.0}, Minimum[1];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();

  Converged = LUGA2_BrentMinimization(1, A, B, RecordingPartialNaNObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Minimum[0]));
  ASSERT(RecordedCount == 3);
  ASSERT(RecordedPoints[0] == (double)2.0);
}

// A box whose corners coincide holds a single point, and it is the answer: the
// smallest line search has no length, so the estimate is returned as it stands.
TEST(FOAPowellCollapsedBoxEdgeCase) {
  double       A[2]                   = {(double)2.0, (double)3.0};
  double       B[2]                   = {(double)2.0, (double)3.0};
  double       Result[2]              = {(double)42.0, (double)42.0};
  const size_t MaxIterations          = 200;
  const double Tolerance              = (double)1.0E-12;
  const size_t MinimizerMaxIterations = 200;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_PowellMinimization(
      2, A, B, WatchedBowlObjective, MaxIterations, Tolerance,
      LUGA2_GoldenSectionMinimization, MinimizerMaxIterations, Result, NULL);
  ASSERT(Converged);

  ASSERT(PointsOutsideBox == 0);
  ASSERT(Result[0] == (double)2.0);
  ASSERT(Result[1] == (double)3.0);
}

// The box is wider than the range of the type: the displacement of a sweep
// across it has an infinite norm, so the direction it divides to is not a
// vector of zeros, and the extrapolated point a clamped step asks for overflows
// before it is clamped. The ramp falls towards the corner of positive
// coordinates, so the sweeps leave the estimate there, and every point the
// search evaluates lies inside the box.
TEST(FOAPowellWideBoxEdgeCase) {
  double       A[2]                   = {(double)-1.3E308, (double)-1.3E308};
  double       B[2]                   = {(double)1.3E308, (double)1.3E308};
  double       Result[2]              = {(double)42.0, (double)42.0};
  const size_t MaxIterations          = 200;
  const double Tolerance              = (double)1.0E-12;
  const size_t MinimizerMaxIterations = 200;
  bool         Converged;

  WatchBox(A, B);
  feclearexcept(FE_INVALID);

  Converged = LUGA2_PowellMinimization(
      2, A, B, WatchedRampObjective, MaxIterations, Tolerance,
      LUGA2_GoldenSectionMinimization, MinimizerMaxIterations, Result, NULL);
  ASSERT(Converged);

  ASSERT(PointsOutsideBox == 0);
  ASSERT(Result[0] > (double)0.0);
  ASSERT(Result[1] > (double)0.0);
  ASSERT(Result[0] <= B[0]);
  ASSERT(Result[1] <= B[1]);
  ASSERT(WatchedRampObjective(2, Result, NULL) <= (double)-1.4);

  // A coordinate the direction does not move along has no slope to intersect
  // the box with, and the clipping keeps the estimate in it: no NaN, no flag.
  ASSERT(fetestexcept(FE_INVALID) == 0);
}

// The poll size of a box whose corners coincide is zero, which is already not
// greater than a non-negative tolerance: the midpoint is the answer, and it is
// the only point evaluated.
TEST(FOAMadsCollapsedBoxEdgeCase) {
  double       A[2]          = {(double)2.0, (double)3.0};
  double       B[2]          = {(double)2.0, (double)3.0};
  double       Result[2]     = {(double)42.0, (double)42.0};
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-6;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_MadsMinimization(2, A, B, WatchedBowlObjective,
                                     MaxIterations, Tolerance, Result, NULL);
  ASSERT(Converged);

  ASSERT(BowlEvaluations == 1);
  ASSERT(PointsOutsideBox == 0);
  ASSERT(Result[0] == (double)2.0);
  ASSERT(Result[1] == (double)3.0);
}

TEST_SUITE(FOACFunctionalEdgeCaseSuite,
           FOAExactZeroAtPivotEdgeCase,
           FOAExactZeroAtMidpointEdgeCase,
           FOACollapsedBracketEdgeCase,
           FOAIterationCapAccuracyEdgeCase,
           FOASignOnlyObjectiveEdgeCase,
           FOAScaledSignObjectiveEdgeCase,
           FOANaNObjectiveEdgeCase,
           FOAMinimumAtPivotEdgeCase,
           FOAToleranceNotResidualEdgeCase,
           FOAMinimumIterationCapAccuracyEdgeCase,
           FOAExtremePivotEdgeCase,
           FOAMinimumOverflowEdgeCase,
           FOAMinimumHugeBracketEdgeCase,
           FOABisectionInfiniteValueEdgeCase,
           FOABisectionInfiniteToleranceEdgeCase,
           FOAGoldenSectionInfiniteToleranceEdgeCase,
           FOARootOverflowEdgeCase,
           FOAMinimumCollapsedBracketEdgeCase,
           FOANonUnimodalEdgeCase,
           FOAToleranceCoversSegmentEdgeCase,
           FOAFlatObjectiveEdgeCase,
           FOAMinimumNaNAtStartEdgeCase,
           FOANaNEncounteredEdgeCase,
           FOAMinimumNaNInsideLoopEdgeCase,
           FOABrentRootSecantEdgeCase,
           FOABrentRootExactZeroAtPivotEdgeCase,
           FOABrentRootSignOnlyEdgeCase,
           FOABrentRootCollapsedBracketEdgeCase,
           FOABrentRootSpacingStepEdgeCase,
           FOABrentRootNaNObjectiveEdgeCase,
           FOABrentMinimumIterationCapAccuracyEdgeCase,
           FOABrentMinimumParabolicConvergenceEdgeCase,
           FOABrentMinimumToleranceCoversSegmentEdgeCase,
           FOABrentMinimumToleranceNudgeEdgeCase,
           FOABrentMinimumToleranceExitEdgeCase,
           FOABrentMinimumFlatObjectiveEdgeCase,
           FOABrentMinimumAtPivotEdgeCase,
           FOABrentMinimumNonUnimodalEdgeCase,
           FOABrentMinimumAsymmetricVEdgeCase,
           FOABrentMinimumToleranceResolutionEdgeCase,
           FOABrentMinimumExtremePivotEdgeCase,
           FOABrentMinimumOverflowEdgeCase,
           FOABrentMinimumNaNObjectiveEdgeCase,
           FOABrentMinimumNaNEncounteredEdgeCase,
           FOAPowellCollapsedBoxEdgeCase,
           FOAPowellWideBoxEdgeCase,
           FOAMadsCollapsedBoxEdgeCase);

// A result buffer which overlaps a pivot is filled with NaN before the pivots
// are read, so an overlapping buffer is poisoned and the call reports the
// absence of an answer without evaluating the objective.
TEST(FOABrentOverlappingBufferEdgeCase) {
  double       A[1] = {(double)0.0}, B[1] = {(double)5.0};
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();

  // The root aliases the left pivot, whose value the fill turns into NaN.
  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, MaxIterations,
                                     Tolerance, A, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(A[0]));
  ASSERT(RecordedCount == 0);

  // The root aliases the right pivot.
  A[0] = (double)0.0;
  B[0] = (double)5.0;

  ResetRecording();

  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, MaxIterations,
                                     Tolerance, B, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(B[0]));
  ASSERT(RecordedCount == 0);

  // The same for the minimum.
  A[0] = (double)0.0;
  B[0] = (double)4.0;

  ResetRecording();

  Converged = LUGA2_BrentMinimization(1, A, B, RecordingObjective,
                                      MaxIterations, Tolerance, A, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(A[0]));
  ASSERT(RecordedCount == 0);
}

// A NaN or infinite pivot is not a segment: the call is rejected before the
// objective is evaluated, whatever the objective does with its argument.
TEST(FOABrentNonFinitePivotEdgeCase) {
  double       A[1] = {(double)NAN}, B[1] = {(double)4.0}, Root[1], Minimum[1];
  const size_t MaxIterations = 100;
  const double Tolerance     = (double)0.0;
  bool         Converged;

  ResetRecording();
  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, MaxIterations,
                                     Tolerance, Root, NULL);
  ASSERT(!Converged);
  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Root[0]));

  ResetRecording();
  Converged = LUGA2_BrentMinimization(1, A, B, RecordingObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);
  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Minimum[0]));

  // The same with the infinite value on the right: both ends are validated.
  A[0] = (double)0.0;
  B[0] = (double)INFINITY;

  ResetRecording();
  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, MaxIterations,
                                     Tolerance, Root, NULL);
  ASSERT(!Converged);
  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Root[0]));

  ResetRecording();
  Converged = LUGA2_BrentMinimization(1, A, B, RecordingObjective,
                                      MaxIterations, Tolerance, Minimum, NULL);
  ASSERT(!Converged);
  ASSERT(RecordedCount == 0);
  ASSERT(isnan(Minimum[0]));
}

// Pivots on the same side of zero do not bracket it: the routine reports the
// absence of an answer instead of returning a point which is not one.
TEST(FOABrentRootUnbracketedPivotEdgeCase) {
  double       A[1] = {(double)2.0}, B[1] = {(double)5.0}, Root[1];
  double       Low[1] = {(double)0.0}, High[1] = {(double)4.0};
  const size_t MaxIterations = 100;
  bool         Converged;

  Converged = LUGA2_BrentRootFinding(1, A, B, QuadraticObjective, MaxIterations,
                                     0.0, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  Converged = LUGA2_BrentRootFinding(1, Low, High, ConstantObjective,
                                     MaxIterations, 0.0, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));
}

// Arguments which cannot describe a search are rejected before anything is
// evaluated: a negative or undefined tolerance, no iteration, a missing pivot,
// a missing objective and a missing result.
TEST(FOABrentRootRejectionEdgeCase) {
  double A[1] = {(double)0.0}, B[1] = {(double)3.0}, Root[1];
  double Result[1] = {(double)42.0};
  bool   Converged;

  ResetRecording();
  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, 100,
                                     (double)-1.0E-6, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  ResetRecording();
  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, 100,
                                     (double)NAN, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  ResetRecording();
  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, 0,
                                     (double)0.0, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  ResetRecording();
  Converged = LUGA2_BrentRootFinding(1, NULL, B, RecordingObjective, 100,
                                     (double)0.0, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  ResetRecording();
  Converged = LUGA2_BrentRootFinding(1, A, NULL, RecordingObjective, 100,
                                     (double)0.0, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  ResetRecording();
  Converged =
      LUGA2_BrentRootFinding(1, A, B, NULL, 100, (double)0.0, Root, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Root[0]));

  ResetRecording();
  Converged = LUGA2_BrentRootFinding(1, A, B, RecordingObjective, 100,
                                     (double)0.0, NULL, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);

  // An empty space has no component to write: the caller buffer is untouched.
  ResetRecording();
  Converged = LUGA2_BrentRootFinding(0, NULL, NULL, NULL, 100, (double)0.0,
                                     Result, NULL);
  ASSERT(Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(Result[0] == (double)42.0);
}

// The same rejections apply to the minimization: nothing is evaluated until the
// arguments describe a segment and an objective.
TEST(FOABrentMinimumRejectionEdgeCase) {
  double A[1] = {(double)0.0}, B[1] = {(double)3.0}, Minimum[1];
  double Result[1] = {(double)42.0};
  bool   Converged;

  ResetRecording();
  Converged = LUGA2_BrentMinimization(1, A, B, RecordingObjective, 100,
                                      (double)-1.0E-6, Minimum, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Minimum[0]));

  ResetRecording();
  Converged = LUGA2_BrentMinimization(1, A, B, RecordingObjective, 100,
                                      (double)NAN, Minimum, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Minimum[0]));

  ResetRecording();
  Converged = LUGA2_BrentMinimization(1, A, B, RecordingObjective, 0,
                                      (double)0.0, Minimum, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Minimum[0]));

  ResetRecording();
  Converged = LUGA2_BrentMinimization(1, NULL, B, RecordingObjective, 100,
                                      (double)0.0, Minimum, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Minimum[0]));

  ResetRecording();
  Converged = LUGA2_BrentMinimization(1, A, NULL, RecordingObjective, 100,
                                      (double)0.0, Minimum, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Minimum[0]));

  ResetRecording();
  Converged =
      LUGA2_BrentMinimization(1, A, B, NULL, 100, (double)0.0, Minimum, NULL);
  ASSERT(!Converged);
  ASSERT(isnan(Minimum[0]));

  ResetRecording();
  Converged = LUGA2_BrentMinimization(1, A, B, RecordingObjective, 100,
                                      (double)0.0, NULL, NULL);
  ASSERT(!Converged);

  ASSERT(RecordedCount == 0);

  // An empty space has no component to write: the caller buffer is untouched.
  ResetRecording();
  Converged = LUGA2_BrentMinimization(0, NULL, NULL, NULL, 100, (double)0.0,
                                      Result, NULL);
  ASSERT(Converged);

  ASSERT(RecordedCount == 0);
  ASSERT(Result[0] == (double)42.0);
}

// A NULL bound is not a box: the call is rejected before the objective is
// evaluated, whichever corner is missing.
TEST(FOAPowellNullBoundEdgeCase) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)7.0};
  double       Result[2];
  const size_t MaxIterations          = 200;
  const double Tolerance              = (double)1.0E-12;
  const size_t MinimizerMaxIterations = 200;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_PowellMinimization(
      2, NULL, B, WatchedBowlObjective, MaxIterations, Tolerance,
      LUGA2_GoldenSectionMinimization, MinimizerMaxIterations, Result, NULL);
  ASSERT(!Converged);
  ASSERT(BowlEvaluations == 0);
  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));

  Converged = LUGA2_PowellMinimization(
      2, A, NULL, WatchedBowlObjective, MaxIterations, Tolerance,
      LUGA2_GoldenSectionMinimization, MinimizerMaxIterations, Result, NULL);
  ASSERT(!Converged);
  ASSERT(BowlEvaluations == 0);
  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));
}

// A NULL minimizer is a rejection: there is no line search to make, so the
// first sweep never starts.
TEST(FOAPowellNullMinimizerEdgeCase) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)7.0};
  double       Result[2];
  const size_t MaxIterations          = 200;
  const double Tolerance              = (double)1.0E-12;
  const size_t MinimizerMaxIterations = 200;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_PowellMinimization(2, A, B, WatchedBowlObjective,
                                       MaxIterations, Tolerance, NULL,
                                       MinimizerMaxIterations, Result, NULL);
  ASSERT(!Converged);

  ASSERT(BowlEvaluations == 0);
  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));
}

// A NULL result buffer is a rejection before anything is evaluated.
TEST(FOAPowellNullResultEdgeCase) {
  double       A[2]                   = {(double)0.0, (double)0.0};
  double       B[2]                   = {(double)4.0, (double)7.0};
  const size_t MaxIterations          = 200;
  const double Tolerance              = (double)1.0E-12;
  const size_t MinimizerMaxIterations = 200;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_PowellMinimization(
      2, A, B, WatchedBowlObjective, MaxIterations, Tolerance,
      LUGA2_GoldenSectionMinimization, MinimizerMaxIterations, NULL, NULL);
  ASSERT(!Converged);

  ASSERT(BowlEvaluations == 0);
}

// A lower corner above its upper one describes an empty box, which holds no
// point to return.
TEST(FOAPowellInvertedBoundsEdgeCase) {
  double       A[2] = {(double)4.0, (double)7.0};
  double       B[2] = {(double)0.0, (double)0.0};
  double       Result[2];
  const size_t MaxIterations          = 200;
  const double Tolerance              = (double)1.0E-12;
  const size_t MinimizerMaxIterations = 200;
  bool         Converged;

  WatchBox(B, A);

  Converged = LUGA2_PowellMinimization(
      2, A, B, WatchedBowlObjective, MaxIterations, Tolerance,
      LUGA2_GoldenSectionMinimization, MinimizerMaxIterations, Result, NULL);
  ASSERT(!Converged);

  ASSERT(BowlEvaluations == 0);
  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));
}

// A zero cap on the line searches is a rejection like every other zero cap: a
// sweep cannot be completed, so not even the starting point is evaluated.
TEST(FOAPowellZeroMinimizerIterationsEdgeCase) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)7.0};
  double       Result[2];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-12;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_PowellMinimization(
      2, A, B, WatchedBowlObjective, MaxIterations, Tolerance,
      LUGA2_GoldenSectionMinimization, 0, Result, NULL);
  ASSERT(!Converged);

  ASSERT(BowlEvaluations == 0);
  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
// A size_t above HUGE(0_C_SIZE_T) arrives at the Fortran side as a negative
// integer, which describes no component: the call is a no-op and the caller
// buffer keeps the values it had.
TEST(FOAPowellWrappedDimensionEdgeCase) {
  double A[2]      = {(double)0.0, (double)0.0};
  double B[2]      = {(double)4.0, (double)7.0};
  double Result[2] = {(double)42.0, (double)42.0};
  bool   Converged;

  WatchBox(A, B);

  Converged = LUGA2_PowellMinimization(
      (size_t)-1, NULL, NULL, WatchedBowlObjective, 200, (double)1.0E-12,
      LUGA2_GoldenSectionMinimization, 200, Result, NULL);
  ASSERT(Converged);

  ASSERT(BowlEvaluations == 0);
  ASSERT(Result[0] == (double)42.0);
  ASSERT(Result[1] == (double)42.0);
}
#pragma GCC diagnostic pop

// A NULL objective is a rejection: the poll has no value to compare.
TEST(FOAMadsNullObjectiveEdgeCase) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)7.0};
  double       Result[2];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-6;
  bool         Converged;

  Converged = LUGA2_MadsMinimization(2, A, B, NULL, MaxIterations, Tolerance,
                                     Result, NULL);
  ASSERT(!Converged);

  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));
}

// A lower corner above its upper one describes an empty box, which holds no
// point to return; its midpoint is not even defined.
TEST(FOAMadsInvertedBoundsEdgeCase) {
  double       A[2] = {(double)4.0, (double)7.0};
  double       B[2] = {(double)0.0, (double)0.0};
  double       Result[2];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-6;
  bool         Converged;

  WatchBox(B, A);

  Converged = LUGA2_MadsMinimization(2, A, B, WatchedBowlObjective,
                                     MaxIterations, Tolerance, Result, NULL);
  ASSERT(!Converged);

  ASSERT(BowlEvaluations == 0);
  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));
}

// A negative tolerance is a rejection: the poll size starts positive and no
// number of halvings makes it not greater than a negative bound.
TEST(FOAMadsNegativeToleranceEdgeCase) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)7.0};
  double       Result[2];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)-1.0E-6;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_MadsMinimization(2, A, B, WatchedBowlObjective,
                                     MaxIterations, Tolerance, Result, NULL);
  ASSERT(!Converged);

  ASSERT(BowlEvaluations == 0);
  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));
}

// A wrapped iteration cap is a rejection, just like a zero cap: the search
// returns without evaluating the objective.
TEST(FOAMadsWrappedIterationsEdgeCase) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)7.0};
  double       Result[2];
  const size_t Wrapped   = (size_t)-1;
  const double Tolerance = (double)1.0E-6;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_MadsMinimization(2, A, B, WatchedBowlObjective, Wrapped,
                                     Tolerance, Result, NULL);
  ASSERT(!Converged);

  ASSERT(BowlEvaluations == 0);
  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));
}

// A NULL objective is a rejection before the first sweep: there is no value to
// compare along a segment, so nothing is evaluated.
TEST(FOAPowellNullObjectiveEdgeCase) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)7.0};
  double       Result[2];
  const size_t MaxIterations          = 200;
  const double Tolerance              = (double)1.0E-12;
  const size_t MinimizerMaxIterations = 200;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_PowellMinimization(2, A, B, NULL, MaxIterations, Tolerance,
                                       LUGA2_GoldenSectionMinimization,
                                       MinimizerMaxIterations, Result, NULL);
  ASSERT(!Converged);

  ASSERT(BowlEvaluations == 0);
  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));
}

// A NULL result buffer is a rejection before the poll starts.
TEST(FOAMadsNullResultEdgeCase) {
  double       A[2]          = {(double)0.0, (double)0.0};
  double       B[2]          = {(double)4.0, (double)7.0};
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-6;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_MadsMinimization(2, A, B, WatchedBowlObjective,
                                     MaxIterations, Tolerance, NULL, NULL);
  ASSERT(!Converged);

  ASSERT(BowlEvaluations == 0);
}

// A NULL bound is not a box: the call is rejected before the objective is
// evaluated, whichever corner is missing.
TEST(FOAMadsNullBoundEdgeCase) {
  double       A[2] = {(double)0.0, (double)0.0};
  double       B[2] = {(double)4.0, (double)7.0};
  double       Result[2];
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-6;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_MadsMinimization(2, NULL, B, WatchedBowlObjective,
                                     MaxIterations, Tolerance, Result, NULL);
  ASSERT(!Converged);
  ASSERT(BowlEvaluations == 0);
  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));

  Converged = LUGA2_MadsMinimization(2, A, NULL, WatchedBowlObjective,
                                     MaxIterations, Tolerance, Result, NULL);
  ASSERT(!Converged);
  ASSERT(BowlEvaluations == 0);
  ASSERT(isnan(Result[0]));
  ASSERT(isnan(Result[1]));
}

// An empty space has no component to poll: the routine is a no-op which
// reports success and leaves the caller buffer as it was.
TEST(FOAMadsEmptySpaceEdgeCase) {
  double       A[2]          = {(double)0.0, (double)0.0};
  double       B[2]          = {(double)4.0, (double)7.0};
  double       Result[2]     = {(double)42.0, (double)42.0};
  const size_t MaxIterations = 200;
  const double Tolerance     = (double)1.0E-6;
  bool         Converged;

  WatchBox(A, B);

  Converged = LUGA2_MadsMinimization(0, A, B, WatchedBowlObjective,
                                     MaxIterations, Tolerance, Result, NULL);
  ASSERT(Converged);

  ASSERT(BowlEvaluations == 0);
  ASSERT(Result[0] == (double)42.0);
  ASSERT(Result[1] == (double)42.0);
}

TEST_SUITE(FOACStructuralSuite,
           FOAOverlappingRootEdgeCase,
           FOANaNPivotEdgeCase,
           FOAInfinitePivotEdgeCase,
           FOAUnbracketedPivotEdgeCase,
           FOANegativeToleranceEdgeCase,
           FOANaNToleranceEdgeCase,
           FOAZeroIterationsEdgeCase,
           FOAEmptySpaceEdgeCase,
           FOAWrappedDimensionEdgeCase,
           FOAWrappedIterationsEdgeCase,
           FOANullPivotEdgeCase,
           FOANullObjectiveEdgeCase,
           FOANullRootEdgeCase,
           FOAMinimumOverlappingBufferEdgeCase,
           FOAMinimumNaNPivotEdgeCase,
           FOAMinimumInfinitePivotEdgeCase,
           FOAMinimumNegativeToleranceEdgeCase,
           FOAMinimumNaNToleranceEdgeCase,
           FOAMinimumZeroIterationsEdgeCase,
           FOAMinimumEmptySpaceEdgeCase,
           FOAMinimumNullPivotEdgeCase,
           FOAMinimumNullObjectiveEdgeCase,
           FOAMinimumNullResultEdgeCase,
           FOABrentOverlappingBufferEdgeCase,
           FOABrentNonFinitePivotEdgeCase,
           FOABrentRootUnbracketedPivotEdgeCase,
           FOABrentRootRejectionEdgeCase,
           FOABrentMinimumRejectionEdgeCase,
           FOAPowellNullBoundEdgeCase,
           FOAPowellNullMinimizerEdgeCase,
           FOAPowellNullObjectiveEdgeCase,
           FOAPowellNullResultEdgeCase,
           FOAPowellInvertedBoundsEdgeCase,
           FOAPowellZeroMinimizerIterationsEdgeCase,
           FOAPowellWrappedDimensionEdgeCase,
           FOAMadsNullObjectiveEdgeCase,
           FOAMadsNullBoundEdgeCase,
           FOAMadsNullResultEdgeCase,
           FOAMadsInvertedBoundsEdgeCase,
           FOAMadsNegativeToleranceEdgeCase,
           FOAMadsWrappedIterationsEdgeCase,
           FOAMadsEmptySpaceEdgeCase);
