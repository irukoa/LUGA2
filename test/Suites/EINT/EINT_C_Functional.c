#include "src/EINT/ExtrapolationIntegration.h"
#include "test/TSD/TSD.h"
#include <fenv.h>
#include <float.h>
#include <math.h>

TEST(EINTNominalReference) {
  const size_t Count = 2 * 2 * 2 * 2 * 2 * 2 * 2 * 2 * 3 * 3 * 3 + 1;
  double       Array[Count];

  const double UpperBound = (double)10.0,
               Reference  = (double)1.658347594218874049;

  const double Tolerance = DBL_EPSILON * (double)10000;

  double x, Result;
  size_t i;

  Array[0] = (double)1.0;
  for (i = 2; i <= Count; i++) {
    x            = UpperBound * (double)(i - 1) / (double)(Count - 1);
    Array[i - 1] = sin(x) / x;
  }

  Result = UpperBound * EINT(Count, Array, 2);

  ASSERT((double)100.0 * fabs(Result - Reference) / Reference < Tolerance);
}

TEST(EINTPrimeBaseReference) {
  const size_t Count = 3 * 3 * 3 + 1;
  double       Array[Count];

  /*27 = 3^3: base 3 unlocks three extrapolation steps, which remove the
    h^2, h^4 and h^6 terms of the trapezoidal error, so a degree-6
    polynomial integrates exactly. The same grid read with the default base
    (2, and 27 is odd, so n_p = 0) is the bare trapezoidal rule and lands
    4.8e-3 off: a silent fallback to base 2 cannot pass.*/
  const double Reference = (double)1.0 / (double)7.0;

  const double Tolerance = DBL_EPSILON * (double)1000;

  double x;
  size_t i;

  for (i = 1; i <= Count; i++) {
    x            = (double)(i - 1) / (double)(Count - 1);
    Array[i - 1] = x * x * x * x * x * x;
  }

  ASSERT(fabs(EINT(Count, Array, 3) - Reference) < Tolerance);
}

TEST(EINTZeroCount) {
  double       Array[1];
  const double Result = EINT((size_t)0, Array, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
TEST(EINTWrappedCount) {
  double Array[1] = {(double)1.0};

  // A size_t above HUGE(0_C_SIZE_T) arrives at the Fortran side as a negative
  // integer and cannot be an array extent. The call must return the empty
  // result without forming a view of the one-element buffer.
  const double Result = EINT((size_t)-1, Array, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}
#pragma GCC diagnostic pop

TEST(EINTNULLArray) {
  const double Result = EINT((size_t)1, NULL, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}

TEST(EINTFastReturn) {
  const double Sample = (double)2.5;
  const double Result = EINT((size_t)1, (double[]){Sample}, 2);
  ASSERT(fabs(Result - Sample) < DBL_EPSILON);
}

TEST_SUITE(EINTNominalSuite,
           EINTNominalReference,
           EINTPrimeBaseReference);

// The two ends are enormous and of the same sign: their sum overflows, so the
// endpoint average must be formed from their halves. The average is the answer
// of the two-point grid, and no exception is raised.
TEST(EINTSaturatingEndpointAverage) {
  double Array[2] = {(double)1.0E308, (double)1.5E308};

  feclearexcept(FE_OVERFLOW);

  ASSERT(fabs(EINT(2, Array, 2) - (double)1.25E308) <= (double)1.0E293);
  ASSERT(fetestexcept(FE_OVERFLOW) == 0);
}

// Five enormous samples of one sign: the interior of the coarsest trapezoid
// leaves the range, and so does the next level, whose difference with it is a
// NaN. The refinement ends at the first saturated level, so the answer is the
// infinity whose sign the samples give, through no extrapolation at all.
TEST(EINTSaturatingTrapezoidalSum) {
  double Array[5];
  double Result;
  size_t i;

  for (i = 0; i < 5; i++) {
    Array[i] = (double)1.0E308;
  }

  Result = EINT(5, Array, 2);
  ASSERT(isinf(Result));
  ASSERT(Result > (double)0.0);

  for (i = 0; i < 5; i++) {
    Array[i] = -(double)1.0E308;
  }

  Result = EINT(5, Array, 2);
  ASSERT(isinf(Result));
  ASSERT(Result < (double)0.0);
}

TEST_SUITE(EINTEdgeCaseSuite,
           EINTZeroCount,
           EINTWrappedCount,
           EINTNULLArray,
           EINTFastReturn,
           EINTSaturatingEndpointAverage,
           EINTSaturatingTrapezoidalSum);

TEST(EINT_PNominalReference) {
  const size_t Count = 2 * 2 * 2 * 2 * 2 * 2 * 2 * 2 * 3 * 3 * 3 + 1;
  double       Array[Count];

  const double UpperBound = (double)10.0,
               Reference  = (double)1.658347594218874049;

  const double Tolerance = DBL_EPSILON * (double)10000;

  double x, Result;
  size_t i;

  Array[0] = (double)1.0;
  for (i = 2; i <= Count; i++) {
    x            = UpperBound * (double)(i - 1) / (double)(Count - 1);
    Array[i - 1] = sin(x) / x;
  }

  Result = UpperBound * EINT_P(Count, Array, 2);

  ASSERT((double)100.0 * fabs(Result - Reference) / Reference < Tolerance);
}

TEST(EINT_PZeroCount) {
  double       Array[1];
  const double Result = EINT_P((size_t)0, Array, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
TEST(EINT_PWrappedCount) {
  double Array[1] = {(double)1.0};

  // Same wrapped count as EINTWrappedCount, through the parallel entry point.
  const double Result = EINT_P((size_t)-1, Array, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}
#pragma GCC diagnostic pop

TEST(EINT_PNULLArray) {
  const double Result = EINT_P((size_t)1, NULL, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}

TEST(EINT_PFastReturn) {
  const double Sample = (double)2.5;
  const double Result = EINT_P((size_t)1, (double[]){Sample}, 2);
  ASSERT(fabs(Result - Sample) < DBL_EPSILON);
}

TEST_SUITE(EINT_PNominalSuite,
           EINT_PNominalReference);

// Same endpoints as EINTSaturatingEndpointAverage, through the parallel entry
// point: the reduction starts from the halves and adds no interior sample.
TEST(EINT_PSaturatingEndpointAverage) {
  double Array[2] = {(double)1.0E308, (double)1.5E308};

  feclearexcept(FE_OVERFLOW);

  ASSERT(fabs(EINT_P(2, Array, 2) - (double)1.25E308) <= (double)1.0E293);
  ASSERT(fetestexcept(FE_OVERFLOW) == 0);
}

// Same samples as EINTSaturatingTrapezoidalSum, through the parallel entry
// point: the reduction has no early exit to offer, so the saturated level is
// recognized after the level is complete.
TEST(EINT_PSaturatingTrapezoidalSum) {
  double Array[5];
  double Result;
  size_t i;

  for (i = 0; i < 5; i++) {
    Array[i] = (double)1.0E308;
  }

  Result = EINT_P(5, Array, 2);
  ASSERT(isinf(Result));
  ASSERT(Result > (double)0.0);

  for (i = 0; i < 5; i++) {
    Array[i] = -(double)1.0E308;
  }

  Result = EINT_P(5, Array, 2);
  ASSERT(isinf(Result));
  ASSERT(Result < (double)0.0);
}

TEST_SUITE(EINT_PEdgeCaseSuite,
           EINT_PZeroCount,
           EINT_PWrappedCount,
           EINT_PNULLArray,
           EINT_PFastReturn,
           EINT_PSaturatingEndpointAverage,
           EINT_PSaturatingTrapezoidalSum);
