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

  Result = UpperBound * LUGA2_EINT(Count, Array, 2);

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

  ASSERT(fabs(LUGA2_EINT(Count, Array, 3) - Reference) < Tolerance);
}

// Three samples at half the largest finite value: the trapezoidal sum reaches
// HUGE without leaving the range, and the constant sequence must return its
// own value through the kernel and the quadrature driver together.
TEST(EINTConstantHalfHugeNominal) {
  const double Expected = DBL_MAX / (double)2.0;
  double       Array[3] = {Expected, Expected, Expected};
  const double Result   = LUGA2_EINT(3, Array, 2);

  ASSERT(isfinite(Result));
  ASSERT(fabs(Result - Expected) <= DBL_EPSILON * (double)100.0 * Expected);
}

TEST(EINTZeroCount) {
  double       Array[1];
  const double Result = LUGA2_EINT((size_t)0, Array, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
TEST(EINTWrappedCount) {
  double Array[1] = {(double)1.0};

  // A size_t above HUGE(0_C_SIZE_T) arrives at the Fortran side as a negative
  // integer and cannot be an array extent. The call must return the empty
  // result without forming a view of the one-element buffer.
  const double Result = LUGA2_EINT((size_t)-1, Array, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}
#pragma GCC diagnostic pop

TEST(EINTNULLArray) {
  const double Result = LUGA2_EINT((size_t)1, NULL, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}

TEST(EINTFastReturn) {
  const double Sample = (double)2.5;
  const double Result = LUGA2_EINT((size_t)1, (double[]){Sample}, 2);
  ASSERT(fabs(Result - Sample) < DBL_EPSILON);
}

TEST_SUITE(EINTNominalSuite,
           EINTNominalReference,
           EINTPrimeBaseReference,
           EINTConstantHalfHugeNominal);

// The two ends are enormous and of the same sign: their sum overflows, so the
// endpoint average must be formed from their halves. The average is the answer
// of the two-point grid, and no exception is raised.
TEST(EINTSaturatingEndpointAverage) {
  double Array[2] = {(double)1.0E308, (double)1.5E308};

  feclearexcept(FE_OVERFLOW);

  ASSERT(fabs(LUGA2_EINT(2, Array, 2) - (double)1.25E308) <= (double)1.0E293);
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

  Result = LUGA2_EINT(5, Array, 2);
  ASSERT(isinf(Result));
  ASSERT(Result > (double)0.0);

  for (i = 0; i < 5; i++) {
    Array[i] = -(double)1.0E308;
  }

  Result = LUGA2_EINT(5, Array, 2);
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

  Result = UpperBound * LUGA2_EINT_P(Count, Array, 2);

  ASSERT((double)100.0 * fabs(Result - Reference) / Reference < Tolerance);
}

TEST(EINT_PZeroCount) {
  double       Array[1];
  const double Result = LUGA2_EINT_P((size_t)0, Array, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
TEST(EINT_PWrappedCount) {
  double Array[1] = {(double)1.0};

  // Same wrapped count as EINTWrappedCount, through the parallel entry point.
  const double Result = LUGA2_EINT_P((size_t)-1, Array, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}
#pragma GCC diagnostic pop

TEST(EINT_PNULLArray) {
  const double Result = LUGA2_EINT_P((size_t)1, NULL, 2);
  ASSERT(fabs(Result) < DBL_EPSILON);
}

TEST(EINT_PFastReturn) {
  const double Sample = (double)2.5;
  const double Result = LUGA2_EINT_P((size_t)1, (double[]){Sample}, 2);
  ASSERT(fabs(Result - Sample) < DBL_EPSILON);
}

TEST(EINT_PConstantHalfHugeNominal) {
  const double Expected = DBL_MAX / (double)2.0;
  double       Array[3] = {Expected, Expected, Expected};
  const double Result   = LUGA2_EINT_P(3, Array, 2);

  ASSERT(isfinite(Result));
  ASSERT(fabs(Result - Expected) <= DBL_EPSILON * (double)100.0 * Expected);
}

TEST_SUITE(EINT_PNominalSuite,
           EINT_PNominalReference,
           EINT_PConstantHalfHugeNominal);

// Same endpoints as EINTSaturatingEndpointAverage, through the parallel entry
// point: the reduction starts from the halves and adds no interior sample.
TEST(EINT_PSaturatingEndpointAverage) {
  double Array[2] = {(double)1.0E308, (double)1.5E308};

  feclearexcept(FE_OVERFLOW);

  ASSERT(fabs(LUGA2_EINT_P(2, Array, 2) - (double)1.25E308) <= (double)1.0E293);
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

  Result = LUGA2_EINT_P(5, Array, 2);
  ASSERT(isinf(Result));
  ASSERT(Result > (double)0.0);

  for (i = 0; i < 5; i++) {
    Array[i] = -(double)1.0E308;
  }

  Result = LUGA2_EINT_P(5, Array, 2);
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

TEST(EINTExtrapolationDriverExactNominal) {
  double       Approximations[4];
  const double Tolerance = DBL_EPSILON * (double)100.0;
  double       Step      = (double)0.5, StepSquared, Result;
  size_t       i;

  for (i = 0; i < 4; i++) {
    StepSquared       = Step * Step;
    Approximations[i] = (double)1.0 + (double)2.0 * StepSquared +
                        (double)3.0 * StepSquared * StepSquared +
                        (double)4.0 * StepSquared * StepSquared * StepSquared;
    Step *= (double)0.5;
  }

  Result =
      LUGA2_ExtrapolationDriver(4, Approximations, (double)2.0, (double)2.0);

  ASSERT(fabs(Result - (double)1.0) <= Tolerance);
  ASSERT(fabs(Approximations[0] - (double)1.0) > (double)0.5);
}

TEST(EINTExtrapolationDriverPrimeDivisorNominal) {
  double       Approximations[3];
  const double Tolerance = DBL_EPSILON * (double)100.0;
  double       Step      = (double)1.0, StepSquared, Result;
  size_t       i;

  for (i = 0; i < 3; i++) {
    StepSquared       = Step * Step;
    Approximations[i] = (double)2.5 + (double)4.0 * StepSquared +
                        (double)5.0 * StepSquared * StepSquared;
    Step /= (double)3.0;
  }

  Result =
      LUGA2_ExtrapolationDriver(3, Approximations, (double)3.0, (double)2.0);

  ASSERT(fabs(Result - (double)2.5) <= Tolerance);
}

TEST(EINTExtrapolationDriverNegativePowerNominal) {
  double       Approximations[3];
  const double Tolerance = DBL_EPSILON * (double)100.0;
  double       Step      = (double)1.0, Result;
  size_t       i;

  for (i = 0; i < 3; i++) {
    Approximations[i] =
        (double)1.0 + (double)2.0 / Step + (double)3.0 / (Step * Step);
    Step *= (double)0.5;
  }

  Result =
      LUGA2_ExtrapolationDriver(3, Approximations, (double)2.0, (double)-1.0);

  ASSERT(fabs(Result - (double)1.0) <= Tolerance);
}

TEST(EINTExtrapolationDriverExtremeFiniteNominal) {
  double       EqualHigh[2] = {(double)1.5E308, (double)1.5E308};
  double       HighBeta[2]  = {(double)1.7E308, (double)-1.0E307};
  double       LowBeta[2]   = {(double)1.0E307, (double)-1.79E308};
  double       Shifted[2]   = {(double)1.7E308, (double)9.0E307};
  double       NearOne[2]   = {(double)1.0E300, (double)1.0E300};
  const double Tolerance    = DBL_EPSILON * (double)100.0;
  double       Result;

  // Beta = 0.5: repeated values must return unchanged; the direct form
  // avoids dividing by Beta.
  Result = LUGA2_ExtrapolationDriver(2, EqualHigh, (double)0.5, (double)1.0);
  ASSERT(isfinite(Result));
  ASSERT(fabs(Result - EqualHigh[0]) <= Tolerance * EqualHigh[0]);

  // Beta = 2: the scaled form avoids forming Beta * Work(j + 1), which would
  // overflow here.
  Result = LUGA2_ExtrapolationDriver(2, Shifted, (double)2.0, (double)1.0);
  ASSERT(isfinite(Result));
  ASSERT(fabs(Result - (double)1.0E307) <= Tolerance * (double)1.0E307);

  // Beta = 0.1: the low-Beta form avoids overflow in the other forms.
  Result = LUGA2_ExtrapolationDriver(2, LowBeta, (double)0.1, (double)1.0);
  ASSERT(isfinite(Result));
  ASSERT(fabs(Result - (double)3.1E307) <= Tolerance * (double)3.1E307);

  // Beta = 10: the high-Beta form avoids overflow in the other forms.
  Result = LUGA2_ExtrapolationDriver(2, HighBeta, (double)10.0, (double)1.0);
  ASSERT(isfinite(Result));
  ASSERT(fabs(Result - (double)-3.0E307) <= Tolerance * (double)3.0E307);

  // Beta is accepted just away from 1; equal values return unchanged.
  Result = LUGA2_ExtrapolationDriver(2, NearOne, (double)2.0, (double)-1.0E-15);
  ASSERT(isfinite(Result));
  ASSERT(fabs(Result - NearOne[0]) <= Tolerance * NearOne[0]);
}

TEST(EINTExtrapolationDriverSingleApproximationNominal) {
  double       Approximations[1] = {(double)2.5};
  const double Result =
      LUGA2_ExtrapolationDriver(1, Approximations, (double)2.0, (double)2.0);

  ASSERT(fabs(Result - (double)2.5) <= DBL_EPSILON * (double)10.0);
}

// The trapezoidal means of the refinement levels, coarsest first, are the
// sequence LUGA2_EINT assembles internally when Base = 3: the driver must
// reproduce both quadrature entry points and the exact integral of x^6.
TEST(EINTExtrapolationDriverQuadratureAgreementNominal) {
  const size_t Power     = 3;
  const size_t Count     = 27 + 1;
  const double Tolerance = DBL_EPSILON * (double)1000.0;

  double Approximations[Power + 1];
  double Array[Count];
  double Parallel, Reference, Result, TrapezoidalSum, x;
  size_t SummandCount, Stride, i, j, k;

  for (i = 0; i < Count; i++) {
    x        = (double)i / (double)(Count - 1);
    Array[i] = x * x * x * x * x * x;
  }

  for (k = 0; k <= Power; k++) {
    Stride = 1;
    for (j = 0; j < Power - k; j++) {
      Stride *= 3;
    }
    SummandCount   = (Count - 1) / Stride + 1;
    TrapezoidalSum = Array[0] / (double)2.0 + Array[Count - 1] / (double)2.0;
    for (i = 1; i + 1 < SummandCount; i++) {
      TrapezoidalSum += Array[Stride * i];
    }
    Approximations[k] = TrapezoidalSum / (double)(SummandCount - 1);
  }

  Result    = LUGA2_ExtrapolationDriver(Power + 1, Approximations, (double)3.0,
                                        (double)2.0);
  Reference = LUGA2_EINT(Count, Array, 3);
  Parallel  = LUGA2_EINT_P(Count, Array, 3);

  ASSERT(fabs(Result - Reference) <=
         Tolerance * fmax((double)1.0, fabs(Reference)));
  ASSERT(fabs(Parallel - Result) <=
         Tolerance * fmax((double)1.0, fabs(Result)));
  ASSERT(fabs(Result - (double)1.0 / (double)7.0) < Tolerance);
}

TEST(EINTExtrapolationDriverConstantHugeNominal) {
  double       HalfHuge[3] = {DBL_MAX / (double)2.0, DBL_MAX / (double)2.0,
                              DBL_MAX / (double)2.0};
  double       Huge[3]     = {DBL_MAX, DBL_MAX, DBL_MAX};
  const double Tolerance   = DBL_EPSILON * (double)100.0;
  double       Result;

  // A constant sequence is its own extrapolation, even near the range limit.
  Result = LUGA2_ExtrapolationDriver(3, HalfHuge, (double)2.0, (double)2.0);
  ASSERT(isfinite(Result));
  ASSERT(fabs(Result - HalfHuge[0]) <= Tolerance * HalfHuge[0]);

  Result = LUGA2_ExtrapolationDriver(3, Huge, (double)2.0, (double)2.0);
  ASSERT(isfinite(Result));
  ASSERT(fabs(Result - Huge[0]) <= Tolerance * Huge[0]);
}

TEST(EINTExtrapolationDriverMixedSignExtremeNominal) {
  double       HalfMixed[2]  = {(double)0.2 * DBL_MAX, -(double)0.4 * DBL_MAX};
  double       SlightBeta[2] = {DBL_MAX, (double)0.89 * DBL_MAX};
  const double Tolerance     = DBL_EPSILON * (double)100.0;
  double       Expected, Result;

  // Beta = 0.5: opposite signs must not overflow the correction term.
  Expected = (double)0.8 * DBL_MAX;
  Result   = LUGA2_ExtrapolationDriver(2, HalfMixed, (double)0.5, (double)1.0);
  ASSERT(isfinite(Result));
  ASSERT(fabs(Result - Expected) <= Tolerance * Expected);

  // Beta = 1.1: the scaled form must avoid overflow of the correction term.
  Expected = (double)0.21 * DBL_MAX;
  Result   = LUGA2_ExtrapolationDriver(2, SlightBeta, (double)1.1, (double)1.0);
  ASSERT(isfinite(Result));
  ASSERT(fabs(Result + Expected) <= Tolerance * Expected);
}

TEST(EINTExtrapolationDriverNearUnityOverflowNominal) {
  const double Huge    = (double)0.9 * DBL_MAX;
  const double Spacing = nextafter(Huge, DBL_MAX) - Huge;
  const double Above   = (double)1.0 + (double)2.0 * DBL_EPSILON;
  const double Below   = (double)1.0 - (double)2.0 * DBL_EPSILON;
  double       Approximations[2];
  double       Expected, Result;

  // Beta slightly above one: the middle form overflows on entries near HUGE,
  // and the scaled retry recovers the finite exact value.
  Approximations[0] = Huge;
  Approximations[1] = Huge - (double)4.0 * Spacing;
  Expected          = -(double)1.7976931348623255E307;
  Result = LUGA2_ExtrapolationDriver(2, Approximations, Above, (double)1.0);
  ASSERT(isfinite(Result));
  ASSERT(Result == Expected);

  // The mirror image returns the positive value.
  Approximations[0] = -Huge;
  Approximations[1] = -Huge + (double)4.0 * Spacing;
  Expected          = (double)1.7976931348623255E307;
  Result = LUGA2_ExtrapolationDriver(2, Approximations, Above, (double)1.0);
  ASSERT(isfinite(Result));
  ASSERT(Result == Expected);

  // Beta slightly below one: the direct-product fallback used to collapse to
  // zero; the scaled retry recovers the finite exact value.
  Approximations[0] = Huge;
  Approximations[1] = Huge + (double)4.0 * Spacing;
  Expected          = -(double)1.7976931348623095E307;
  Result = LUGA2_ExtrapolationDriver(2, Approximations, Below, (double)1.0);
  ASSERT(isfinite(Result));
  ASSERT(Result == Expected);

  // A spurious infinity is not reported when the exact value is finite.
  Approximations[0] = (double)0.6 * DBL_MAX;
  Approximations[1] = Approximations[0] - (double)6.0 * Spacing;
  Expected          = -(double)1.6179238213760858E308;
  Result = LUGA2_ExtrapolationDriver(2, Approximations, Above, (double)1.0);
  ASSERT(isfinite(Result));
  ASSERT(Result == Expected);

  // Genuine overflow still returns an infinity of the sign of the answer.
  Approximations[0] = Huge;
  Approximations[1] = Huge - (double)8.0 * Spacing;
  Result = LUGA2_ExtrapolationDriver(2, Approximations, Above, (double)1.0);
  ASSERT(isinf(Result));
  ASSERT(Result < (double)0.0);
}

TEST_SUITE(EINTExtrapolationDriverNominalSuite,
           EINTExtrapolationDriverExactNominal,
           EINTExtrapolationDriverPrimeDivisorNominal,
           EINTExtrapolationDriverNegativePowerNominal,
           EINTExtrapolationDriverExtremeFiniteNominal,
           EINTExtrapolationDriverConstantHugeNominal,
           EINTExtrapolationDriverMixedSignExtremeNominal,
           EINTExtrapolationDriverNearUnityOverflowNominal,
           EINTExtrapolationDriverSingleApproximationNominal,
           EINTExtrapolationDriverQuadratureAgreementNominal);

TEST(EINTExtrapolationDriverZeroCountStructural) {
  double Array[1] = {(double)1.0};
  double Result =
      LUGA2_ExtrapolationDriver((size_t)0, Array, (double)2.0, (double)2.0);
  ASSERT(Result == (double)0.0);

  // The empty sequence wins before any parameter is validated.
  Result =
      LUGA2_ExtrapolationDriver((size_t)0, Array, (double)0.0, (double)0.0);
  ASSERT(Result == (double)0.0);
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
TEST(EINTExtrapolationDriverWrappedCountStructural) {
  double Array[1] = {(double)1.0};

  // Same wrapped count as EINTWrappedCount, through the driver entry point.
  const double Result =
      LUGA2_ExtrapolationDriver((size_t)-1, Array, (double)2.0, (double)2.0);
  ASSERT(Result == (double)0.0);
}
#pragma GCC diagnostic pop

TEST(EINTExtrapolationDriverNULLArrayStructural) {
  double Result = LUGA2_ExtrapolationDriver(1, NULL, (double)2.0, (double)2.0);
  ASSERT(Result == (double)0.0);

  // The non-associated array wins before parameters are validated.
  Result = LUGA2_ExtrapolationDriver(1, NULL, (double)0.0, (double)0.0);
  ASSERT(Result == (double)0.0);

  Result = LUGA2_ExtrapolationDriver(0, NULL, (double)0.0, (double)0.0);
  ASSERT(Result == (double)0.0);
}

TEST(EINTExtrapolationDriverNonFiniteStructural) {
  double Approximations[3] = {(double)1.0, (double)2.0, (double)3.0};
  double Result;

  Result =
      LUGA2_ExtrapolationDriver(3, Approximations, (double)2.0, (double)2.0);
  ASSERT(!isnan(Result));

  Approximations[2] = NAN;
  Result =
      LUGA2_ExtrapolationDriver(3, Approximations, (double)2.0, (double)2.0);
  ASSERT(isnan(Result));

  Approximations[0] = INFINITY;
  Approximations[1] = (double)2.0;
  Approximations[2] = (double)3.0;
  Result =
      LUGA2_ExtrapolationDriver(3, Approximations, (double)2.0, (double)2.0);
  ASSERT(isnan(Result));

  Approximations[0] = (double)1.0;
  Approximations[1] = -INFINITY;
  Approximations[2] = (double)3.0;
  Result =
      LUGA2_ExtrapolationDriver(3, Approximations, (double)2.0, (double)2.0);
  ASSERT(isnan(Result));

  // A single approximation is returned only when it is finite.
  Approximations[0] = INFINITY;
  Result =
      LUGA2_ExtrapolationDriver(1, Approximations, (double)2.0, (double)2.0);
  ASSERT(isnan(Result));
}

TEST(EINTExtrapolationDriverStepDivisorStructural) {
  double       Approximations[3] = {(double)1.0, (double)2.0, (double)3.0};
  const double Invalid[8]        = {
      (double)0.0,         (double)-2.0, (double)1.0, (double)0.5 * DBL_EPSILON,
      (double)DBL_EPSILON, NAN,          INFINITY,    -INFINITY};
  double Result;
  size_t i;

  Result =
      LUGA2_ExtrapolationDriver(3, Approximations, (double)2.0, (double)2.0);
  ASSERT(!isnan(Result));

  for (i = 0; i < 8; i++) {
    Result =
        LUGA2_ExtrapolationDriver(3, Approximations, Invalid[i], (double)2.0);
    ASSERT(isnan(Result));
  }

  // The guard rejects a ratio that the Beta check would otherwise accept.
  Result =
      LUGA2_ExtrapolationDriver(2, Approximations, DBL_EPSILON, (double)0.001);
  ASSERT(isnan(Result));

  // One representable step above the guard is accepted.
  Result = LUGA2_ExtrapolationDriver(
      2, Approximations, nextafter(DBL_EPSILON, (double)1.0), (double)0.001);
  ASSERT(isfinite(Result));
}

TEST(EINTExtrapolationDriverExponentFactorStructural) {
  double       Approximations[3] = {(double)1.0, (double)2.0, (double)3.0};
  const double Invalid[8]        = {(double)0.0,
                                    (double)0.5 * DBL_EPSILON,
                                    (double)-0.5 * DBL_EPSILON,
                                    (double)DBL_EPSILON,
                                    (double)-DBL_EPSILON,
                                    NAN,
                                    INFINITY,
                                    -INFINITY};
  double       Result;
  size_t       i;

  Result =
      LUGA2_ExtrapolationDriver(3, Approximations, (double)2.0, (double)2.0);
  ASSERT(!isnan(Result));

  for (i = 0; i < 8; i++) {
    Result =
        LUGA2_ExtrapolationDriver(3, Approximations, (double)2.0, Invalid[i]);
    ASSERT(isnan(Result));
  }

  // The guard rejects an order that the Beta check would otherwise accept.
  Result =
      LUGA2_ExtrapolationDriver(2, Approximations, (double)1.0E16, DBL_EPSILON);
  ASSERT(isnan(Result));

  Result = LUGA2_ExtrapolationDriver(2, Approximations, (double)1.0E16,
                                     -DBL_EPSILON);
  ASSERT(isnan(Result));

  // One representable step above the guard is accepted.
  Result = LUGA2_ExtrapolationDriver(2, Approximations, (double)1.0E16,
                                     nextafter(DBL_EPSILON, (double)1.0));
  ASSERT(isfinite(Result));
}

TEST(EINTExtrapolationDriverNearUnityBetaStructural) {
  double Approximations[2] = {(double)1.0, (double)1.0};
  double Result;

  // Beta = 1 + DBL_EPSILON sits on the rejection boundary.
  Result = LUGA2_ExtrapolationDriver(2, Approximations,
                                     (double)1.0 + DBL_EPSILON, (double)1.0);
  ASSERT(isnan(Result));

  // Beta = 1 - DBL_EPSILON sits on the other side of the same boundary.
  Result = LUGA2_ExtrapolationDriver(2, Approximations,
                                     (double)1.0 - DBL_EPSILON, (double)1.0);
  ASSERT(isnan(Result));

  // One step farther from one is accepted.
  Result = LUGA2_ExtrapolationDriver(
      2, Approximations, (double)1.0 + (double)2.0 * DBL_EPSILON, (double)1.0);
  ASSERT(isfinite(Result));
  ASSERT(fabs(Result - (double)1.0) <= DBL_EPSILON * (double)100.0);
}

TEST(EINTExtrapolationDriverSaturatingBetaStructural) {
  double Approximations[5] = {(double)1.0, (double)2.0, (double)3.0,
                              (double)4.0, (double)5.0};
  double OppositeSigns[2]  = {(double)1.0E308, (double)-1.0E308};
  double MixedTriple[3] = {(double)1.0E308, (double)-1.0E308, (double)1.0E308};
  double Result;

  // Beta overflows: the table is never built.
  Result = LUGA2_ExtrapolationDriver(5, Approximations, (double)1.0E200,
                                     (double)2.0);
  ASSERT(isnan(Result));

  // A negative order underflows Beta to zero.
  Result = LUGA2_ExtrapolationDriver(5, Approximations, (double)2.0,
                                     (double)-1100.0);
  ASSERT(isnan(Result));

  // A finite positive Beta still underflows a higher power to zero.
  Result =
      LUGA2_ExtrapolationDriver(5, Approximations, (double)2.0, (double)-500.0);
  ASSERT(isnan(Result));

  // Beta is finite, but one of its powers is not.
  Result =
      LUGA2_ExtrapolationDriver(5, Approximations, (double)1.0E50, (double)2.0);
  ASSERT(isnan(Result));

  // A non-finite table entry is returned as it is, preserving its sign.
  Result =
      LUGA2_ExtrapolationDriver(2, OppositeSigns, (double)0.5, (double)1.0);
  ASSERT(isinf(Result));
  ASSERT(Result > (double)0.0);

  OppositeSigns[0] = -(double)1.0E308;
  OppositeSigns[1] = (double)1.0E308;
  Result =
      LUGA2_ExtrapolationDriver(2, OppositeSigns, (double)0.5, (double)1.0);
  ASSERT(isinf(Result));
  ASSERT(Result < (double)0.0);

  // A non-finite table entry abandons the table before a later level runs.
  Result = LUGA2_ExtrapolationDriver(3, MixedTriple, (double)0.5, (double)1.0);
  ASSERT(isinf(Result));
  ASSERT(Result > (double)0.0);

  // The parameter validation does not depend on the number of approximations.
  Result = LUGA2_ExtrapolationDriver(1, Approximations, (double)1.0E200,
                                     (double)2.0);
  ASSERT(isnan(Result));
}

TEST_SUITE(EINTExtrapolationDriverStructuralSuite,
           EINTExtrapolationDriverZeroCountStructural,
           EINTExtrapolationDriverWrappedCountStructural,
           EINTExtrapolationDriverNULLArrayStructural,
           EINTExtrapolationDriverNonFiniteStructural,
           EINTExtrapolationDriverStepDivisorStructural,
           EINTExtrapolationDriverExponentFactorStructural,
           EINTExtrapolationDriverNearUnityBetaStructural,
           EINTExtrapolationDriverSaturatingBetaStructural);
