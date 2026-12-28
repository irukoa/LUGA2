#include "src/Core/Core.h"
#include "src/MAC/MultidimensionalArrayContainers.h"
#include "src/TBCI/TightBindingCrystalInterpolation.h"
#include "test/CoreSupport/CoreSupport.h"
#include "test/TSD/TSD.h"
#include <stdint.h>

CONTEXT_FN(StructuralSetup) {
  (void)ContextData;
  LUGA2_Core_Malloc = FallibleMalloc;
  ResetFallibleMalloc();
  LUGA2_Core_MulOverflow = FallibleMulOverflow;
  ResetFallibleMulOverflow();
  LUGA2_Core_AddOverflow = FallibleAddOverflow;
  ResetFallibleAddOverflow();
}
CONTEXT_FN(StructuralTeardown) {
  (void)ContextData;
  RESET_FN(LUGA2_Core_Malloc);
  RESET_FN(LUGA2_Core_MulOverflow);
  RESET_FN(LUGA2_Core_AddOverflow);
}
CONTEXT(StructuralCtx,
        StructuralSetup,
        StructuralTeardown,
        (size_t)0);

TEST(FreeTBCrystal_BadInput) { LUGA2_FreeTBCrystal(NULL); }

TEST(FreeTBCrystal_Nominal) {
  LUGA2_TBCrystal *Crystal = NULL;

  Crystal = LUGA2_NewTBCrystal(1, 1, 1);
  ASSERT(Crystal);

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

TEST(NewTBCrystal_BadInput) {
  LUGA2_TBCrystal *Crystal = NULL;

  Crystal = LUGA2_NewTBCrystal(0, 1, 1);
  ASSERT(!Crystal);
  Crystal = LUGA2_NewTBCrystal(1, 0, 1);
  ASSERT(!Crystal);
  Crystal = LUGA2_NewTBCrystal(1, 1, 0);
  ASSERT(!Crystal);
}

TEST(NewTBCrystal_Nominal) {
  LUGA2_TBCrystal *Crystal = NULL;

  Crystal = LUGA2_NewTBCrystal(3, 4, 2);
  ASSERT(Crystal);
  ASSERT(LUGA2_TBCrystalGetDimensionality(Crystal) == 3);
  ASSERT(LUGA2_TBCrystalGetSiteCount(Crystal) == 4);
  ASSERT(LUGA2_TBCrystalGetBandCount(Crystal) == 2);

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

TEST(TBCrystalGetters_Null) {
  ASSERT(LUGA2_TBCrystalGetDimensionality(NULL) == 0);
  ASSERT(LUGA2_TBCrystalGetSiteCount(NULL) == 0);
  ASSERT(LUGA2_TBCrystalGetBandCount(NULL) == 0);
}

TEST_SUITE(TBCIStructuralLifetimeSuite,
           FreeTBCrystal_Nominal,
           NewTBCrystal_Nominal);

TEST_SUITE(TBCIStructuralNullArgumentSuite,
           FreeTBCrystal_BadInput,
           NewTBCrystal_BadInput,
           TBCrystalGetters_Null);

TEST_F(StructuralCtx,
       NewTBCrystal_MallocFail) {
  LUGA2_TBCrystal *Crystal = NULL;
  size_t           FailAt;

  (void)ContextData;
  for (FailAt = 1; FailAt <= 64; FailAt++) {
    SetFallibleMalloc(FailAt);
    Crystal = LUGA2_NewTBCrystal(3, 4, 2);
    if (Crystal) {
      LUGA2_FreeTBCrystal(&Crystal);
      break;
    }
  }
  ASSERT(FailAt == 14);
}

TEST_F(StructuralCtx,
       NewTBCrystal_MulOverflowFail) {
  LUGA2_TBCrystal *Crystal = NULL;
  size_t           FailAt;

  (void)ContextData;
  for (FailAt = 1; FailAt <= 64; FailAt++) {
    SetFallibleMulOverflow(FailAt);
    Crystal = LUGA2_NewTBCrystal(3, 4, 2);
    if (Crystal) {
      LUGA2_FreeTBCrystal(&Crystal);
      break;
    }
  }
  ASSERT(FailAt == 20);
}

TEST(NewTBCrystal_OverflowInput) {
  ASSERT(!LUGA2_NewTBCrystal(SIZE_MAX, 1, 1));
  ASSERT(!LUGA2_NewTBCrystal(1, SIZE_MAX, 1));
  ASSERT(!LUGA2_NewTBCrystal(1, 2, (size_t)1 << 31));
}

// LUGA2_TBCrystalHamiltonian evaluates the Derivative-th Cartesian k-derivative
// of the Bloch Hamiltonian and specifies the shape of the result on the way, so
// it allocates and it checks arithmetic. The tests below fail each of those
// operations in turn: every failure must come back through the return value,
// and the first fault-free attempt must produce the result. The accessors of
// the stored Hamiltonian share the LUGA2_TBCrystalHamiltonian prefix, hence the
// Bloch qualifier.

TEST_F(StructuralCtx,
       TBCrystalBlochHamiltonian_MallocFail) {
  LUGA2_TBCrystal *Crystal   = NULL;
  double           KPoint[1] = {0.25};
  double complex   Array[1];
  size_t           ArrayShape[2];
  size_t           FailAt;
  bool             Success = false;

  (void)ContextData;

  Crystal = LUGA2_NewTBCrystal(1, 1, 1);
  ASSERT(Crystal);
  ASSERT(LUGA2_TBCrystalSetTBHamiltonian(Crystal, 0, 0, 0, 1.0));

  for (FailAt = 1; FailAt <= 64; FailAt++) {
    SetFallibleMalloc(FailAt);
    Success = LUGA2_TBCrystalHamiltonian(Crystal, 1, KPoint, 0, 1, Array, 2,
                                         ArrayShape);
    if (Success) {
      break;
    }
  }
  // Four allocations: the specifier record, its shape buffer, the multi-index
  // buffer and the phase buffer.
  ASSERT(FailAt == 5);
  ASSERT(Success);

  // The fault-free attempt evaluated the crystal instead of skipping it.
  ASSERT(ArrayShape[0] == 1);
  ASSERT(ArrayShape[1] == 1);
  ASSERT(creal(Array[0]) == 1.0);

  ASSERT(cimag(Array[0]) == 0.0);

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

TEST_F(StructuralCtx,
       TBCrystalBlochHamiltonian_MulOverflowFail) {
  LUGA2_TBCrystal *Crystal   = NULL;
  double           KPoint[1] = {0.25};
  double complex   Array[1];
  size_t           ArrayShape[4];
  size_t           Derivative;
  size_t           FailAt;
  size_t           i;
  bool             Success;

  (void)ContextData;

  Crystal = LUGA2_NewTBCrystal(1, 1, 1);
  ASSERT(Crystal);
  ASSERT(LUGA2_TBCrystalSetTBHamiltonian(Crystal, 0, 0, 0, 1.0));

  // One product per shape entry of the (Derivative + 2)-ranked result, plus
  // the byte size of the shape buffer, plus the byte sizes of the multi-index
  // and the phase buffer. The derivatives add the two products of the
  // Cartesian offsets.
  for (Derivative = 0; Derivative <= 2; Derivative++) {
    Success = false;
    for (FailAt = 1; FailAt <= 64; FailAt++) {
      SetFallibleMulOverflow(FailAt);
      Success = LUGA2_TBCrystalHamiltonian(Crystal, 1, KPoint, Derivative, 1,
                                           Array, Derivative + 2, ArrayShape);
      if (Success) {
        break;
      }
    }
    if (Derivative == 0) {
      ASSERT(FailAt == Derivative + 6);
    } else {
      ASSERT(FailAt == Derivative + 8);
    }
    ASSERT(Success);
    ASSERT(ArrayShape[0] == 1);
    ASSERT(ArrayShape[1] == 1);
    for (i = 0; i < Derivative; i++) {
      ASSERT(ArrayShape[2 + i] == 1);
    }
    // The single site sits at the origin, so every derivative of order m > 0
    // vanishes while the m = 0 evaluation returns the on-site energy.
    ASSERT(creal(Array[0]) == (Derivative == 0 ? 1.0 : 0.0));
    ASSERT(cimag(Array[0]) == 0.0);
  }

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

TEST_F(StructuralCtx,
       TBCrystalBlochHamiltonian_AddOverflowFail) {
  LUGA2_TBCrystal *Crystal   = NULL;
  double           KPoint[1] = {0.25};
  double complex   Array[1];
  size_t           ArrayShape[2];
  size_t           FailAt;
  bool             Success = false;

  (void)ContextData;

  Crystal = LUGA2_NewTBCrystal(1, 1, 1);
  ASSERT(Crystal);
  ASSERT(LUGA2_TBCrystalSetTBHamiltonian(Crystal, 0, 0, 0, 1.0));

  // A single checked sum on the path, the shape rank Derivative + 2.
  for (FailAt = 1; FailAt <= 64; FailAt++) {
    SetFallibleAddOverflow(FailAt);
    Success = LUGA2_TBCrystalHamiltonian(Crystal, 1, KPoint, 0, 1, Array, 2,
                                         ArrayShape);
    if (Success) {
      break;
    }
  }
  ASSERT(FailAt == 2);
  ASSERT(Success);

  // A rank that cannot be represented is rejected, never truncated.
  ResetFallibleAddOverflow();
  ASSERT(!LUGA2_TBCrystalHamiltonian(Crystal, 1, KPoint, SIZE_MAX, 1, Array, 2,
                                     ArrayShape));

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

// LUGA2_TBCrystalPositionOperator evaluates the Derivative-th Cartesian
// k-derivative of the Bloch Berry connection and specifies the shape of the
// result on the way, so it allocates and it checks arithmetic. The tests below
// fail each of those operations in turn: every failure must come back through
// the return value, and the first fault-free attempt must produce the result.
// The result carries the extra Cartesian component index of the stored
// connection, so its rank is one higher than that of the Hamiltonian kernel.
// The accessors of the stored Berry connection share the LUGA2_TBCrystal
// prefix, hence the Bloch qualifier.

TEST_F(StructuralCtx,
       TBCrystalBlochPositionOperator_MallocFail) {
  LUGA2_TBCrystal *Crystal   = NULL;
  double           KPoint[1] = {0.25};
  double complex   Array[1];
  size_t           ArrayShape[3];
  size_t           FailAt;
  bool             Success = false;

  (void)ContextData;

  Crystal = LUGA2_NewTBCrystal(1, 1, 1);
  ASSERT(Crystal);
  ASSERT(LUGA2_TBCrystalSetTBPositionOperator(Crystal, 0, 0, 0, 0, 1.0));

  for (FailAt = 1; FailAt <= 64; FailAt++) {
    SetFallibleMalloc(FailAt);
    Success = LUGA2_TBCrystalPositionOperator(Crystal, 1, KPoint, 0, 1, Array,
                                              3, ArrayShape);
    if (Success) {
      break;
    }
  }
  // Four allocations: the specifier record, its shape buffer, the multi-index
  // buffer and the phase buffer.
  ASSERT(FailAt == 5);
  ASSERT(Success);

  // The fault-free attempt evaluated the crystal instead of skipping it.
  ASSERT(ArrayShape[0] == 1);
  ASSERT(ArrayShape[1] == 1);
  ASSERT(ArrayShape[2] == 1);
  ASSERT(creal(Array[0]) == 1.0);
  ASSERT(cimag(Array[0]) == 0.0);

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

TEST_F(StructuralCtx,
       TBCrystalBlochPositionOperator_MulOverflowFail) {
  LUGA2_TBCrystal *Crystal   = NULL;
  double           KPoint[1] = {0.25};
  double complex   Array[1];
  size_t           ArrayShape[5];
  size_t           Derivative;
  size_t           FailAt;
  size_t           i;
  bool             Success;

  (void)ContextData;

  Crystal = LUGA2_NewTBCrystal(1, 1, 1);
  ASSERT(Crystal);
  ASSERT(LUGA2_TBCrystalSetTBPositionOperator(Crystal, 0, 0, 0, 0, 1.0));

  // One product per shape entry of the (Derivative + 3)-ranked result, plus
  // the byte size of the shape buffer, plus the byte sizes of the multi-index
  // and the phase buffer. The derivatives add the two products of the
  // Cartesian offsets.
  for (Derivative = 0; Derivative <= 2; Derivative++) {
    Success = false;
    for (FailAt = 1; FailAt <= 64; FailAt++) {
      SetFallibleMulOverflow(FailAt);
      Success = LUGA2_TBCrystalPositionOperator(
          Crystal, 1, KPoint, Derivative, 1, Array, Derivative + 3, ArrayShape);
      if (Success) {
        break;
      }
    }
    if (Derivative == 0) {
      ASSERT(FailAt == Derivative + 7);
    } else {
      ASSERT(FailAt == Derivative + 9);
    }
    ASSERT(Success);
    ASSERT(ArrayShape[0] == 1);
    ASSERT(ArrayShape[1] == 1);
    ASSERT(ArrayShape[2] == 1);
    for (i = 0; i < Derivative; i++) {
      ASSERT(ArrayShape[3 + i] == 1);
    }
    // The single site sits at the origin, so every derivative of order m > 0
    // vanishes while the m = 0 evaluation returns the stored connection.
    ASSERT(creal(Array[0]) == (Derivative == 0 ? 1.0 : 0.0));
    ASSERT(cimag(Array[0]) == 0.0);
  }

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

TEST_F(StructuralCtx,
       TBCrystalBlochPositionOperator_AddOverflowFail) {
  LUGA2_TBCrystal *Crystal   = NULL;
  double           KPoint[1] = {0.25};
  double complex   Array[1];
  size_t           ArrayShape[3];
  size_t           FailAt;
  bool             Success = false;

  (void)ContextData;

  Crystal = LUGA2_NewTBCrystal(1, 1, 1);
  ASSERT(Crystal);
  ASSERT(LUGA2_TBCrystalSetTBPositionOperator(Crystal, 0, 0, 0, 0, 1.0));

  // A single checked sum on the path, the shape rank Derivative + 3.
  for (FailAt = 1; FailAt <= 64; FailAt++) {
    SetFallibleAddOverflow(FailAt);
    Success = LUGA2_TBCrystalPositionOperator(Crystal, 1, KPoint, 0, 1, Array,
                                              3, ArrayShape);
    if (Success) {
      break;
    }
  }
  ASSERT(FailAt == 2);
  ASSERT(Success);

  // A rank that cannot be represented is rejected, never truncated.
  ResetFallibleAddOverflow();
  ASSERT(!LUGA2_TBCrystalPositionOperator(Crystal, 1, KPoint, SIZE_MAX, 1,
                                          Array, 3, ArrayShape));

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

TEST_SUITE(TBCIStructuralAllocationSuite,
           NewTBCrystal_MallocFail,
           NewTBCrystal_MulOverflowFail,
           NewTBCrystal_OverflowInput,
           TBCrystalBlochHamiltonian_MallocFail,
           TBCrystalBlochHamiltonian_MulOverflowFail,
           TBCrystalBlochHamiltonian_AddOverflowFail,
           TBCrystalBlochPositionOperator_MallocFail,
           TBCrystalBlochPositionOperator_MulOverflowFail,
           TBCrystalBlochPositionOperator_AddOverflowFail);

TEST(TBCrystalDirectLattice_BadInput) {
  LUGA2_TBCrystal *Crystal = NULL;
  double           Val     = 0x1234;

  Crystal = LUGA2_NewTBCrystal(2, 1, 1);
  ASSERT(Crystal);
  ASSERT(LUGA2_TBCrystalSetDirectLatticeVal(Crystal, 0, 0, 1.0));
  ASSERT(LUGA2_TBCrystalSetDirectLatticeVal(Crystal, 1, 1, 2.0));

  ASSERT(!LUGA2_TBCrystalSetDirectLatticeVal(NULL, 0, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetDirectLatticeVal(Crystal, 2, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetDirectLatticeVal(Crystal, 0, 2, 5.0));
  ASSERT(!LUGA2_TBCrystalSetDirectLatticeVal(Crystal, SIZE_MAX, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetDirectLatticeVal(Crystal, 0, SIZE_MAX, 5.0));

  ASSERT(!LUGA2_TBCrystalGetDirectLatticeVal(NULL, 0, 0, &Val));
  ASSERT(Val == 0x1234);
  ASSERT(!LUGA2_TBCrystalGetDirectLatticeVal(Crystal, 2, 0, &Val));
  ASSERT(Val == 0x1234);
  ASSERT(!LUGA2_TBCrystalGetDirectLatticeVal(Crystal, 0, 2, &Val));
  ASSERT(Val == 0x1234);
  ASSERT(!LUGA2_TBCrystalGetDirectLatticeVal(Crystal, 0, 0, NULL));

  Val = 0.0;
  ASSERT(LUGA2_TBCrystalGetDirectLatticeVal(Crystal, 0, 0, &Val));
  ASSERT(Val == 1.0);
  ASSERT(LUGA2_TBCrystalGetDirectLatticeVal(Crystal, 1, 1, &Val));
  ASSERT(Val == 2.0);

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

TEST(TBCrystalSites_BadInput) {
  LUGA2_TBCrystal *Crystal = NULL;
  long int         Val     = 0x12345678;

  Crystal = LUGA2_NewTBCrystal(2, 3, 1);
  ASSERT(Crystal);
  ASSERT(LUGA2_TBCrystalSetSiteVal(Crystal, 0, 0, 11));
  ASSERT(LUGA2_TBCrystalSetSiteVal(Crystal, 2, 1, 22));

  ASSERT(!LUGA2_TBCrystalSetSiteVal(NULL, 0, 0, 5));
  ASSERT(!LUGA2_TBCrystalSetSiteVal(Crystal, 3, 0, 5));
  ASSERT(!LUGA2_TBCrystalSetSiteVal(Crystal, 0, 2, 5));
  ASSERT(!LUGA2_TBCrystalSetSiteVal(Crystal, SIZE_MAX, 0, 5));
  ASSERT(!LUGA2_TBCrystalSetSiteVal(Crystal, 0, SIZE_MAX, 5));

  ASSERT(!LUGA2_TBCrystalGetSiteVal(NULL, 0, 0, &Val));
  ASSERT(Val == 0x12345678);
  ASSERT(!LUGA2_TBCrystalGetSiteVal(Crystal, 3, 0, &Val));
  ASSERT(Val == 0x12345678);
  ASSERT(!LUGA2_TBCrystalGetSiteVal(Crystal, 0, 2, &Val));
  ASSERT(Val == 0x12345678);
  ASSERT(!LUGA2_TBCrystalGetSiteVal(Crystal, 0, 0, NULL));

  Val = 0;
  ASSERT(LUGA2_TBCrystalGetSiteVal(Crystal, 0, 0, &Val));
  ASSERT(Val == 11);
  ASSERT(LUGA2_TBCrystalGetSiteVal(Crystal, 2, 1, &Val));
  ASSERT(Val == 22);

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

TEST(TBCrystalHamiltonian_BadInput) {
  LUGA2_TBCrystal *Crystal = NULL;
  double complex   Val     = 0x1234 + 0x5678 * I;

  Crystal = LUGA2_NewTBCrystal(2, 3, 2);
  ASSERT(Crystal);
  ASSERT(LUGA2_TBCrystalSetTBHamiltonian(Crystal, 0, 0, 0, 1.0 + 2.0 * I));
  ASSERT(LUGA2_TBCrystalSetTBHamiltonian(Crystal, 1, 1, 2, 3.0 + 4.0 * I));

  ASSERT(!LUGA2_TBCrystalSetTBHamiltonian(NULL, 0, 0, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetTBHamiltonian(Crystal, 2, 0, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetTBHamiltonian(Crystal, 0, 2, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetTBHamiltonian(Crystal, 0, 0, 3, 5.0));
  ASSERT(!LUGA2_TBCrystalSetTBHamiltonian(Crystal, SIZE_MAX, 0, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetTBHamiltonian(Crystal, 0, SIZE_MAX, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetTBHamiltonian(Crystal, 0, 0, SIZE_MAX, 5.0));

  ASSERT(!LUGA2_TBCrystalGetTBHamiltonian(NULL, 0, 0, 0, &Val));
  ASSERT(creal(Val) == 0x1234);
  ASSERT(cimag(Val) == 0x5678);
  ASSERT(!LUGA2_TBCrystalGetTBHamiltonian(Crystal, 2, 0, 0, &Val));
  ASSERT(creal(Val) == 0x1234);
  ASSERT(!LUGA2_TBCrystalGetTBHamiltonian(Crystal, 0, 2, 0, &Val));
  ASSERT(creal(Val) == 0x1234);
  ASSERT(!LUGA2_TBCrystalGetTBHamiltonian(Crystal, 0, 0, 3, &Val));
  ASSERT(creal(Val) == 0x1234);
  ASSERT(!LUGA2_TBCrystalGetTBHamiltonian(Crystal, 0, 0, 0, NULL));

  Val = 0.0;
  ASSERT(LUGA2_TBCrystalGetTBHamiltonian(Crystal, 0, 0, 0, &Val));
  ASSERT(creal(Val) == 1.0);
  ASSERT(cimag(Val) == 2.0);
  ASSERT(LUGA2_TBCrystalGetTBHamiltonian(Crystal, 1, 1, 2, &Val));
  ASSERT(creal(Val) == 3.0);
  ASSERT(cimag(Val) == 4.0);

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

TEST(TBCrystalPositionOperator_BadInput) {
  LUGA2_TBCrystal *Crystal = NULL;
  double complex   Val     = 0x1234 + 0x5678 * I;

  Crystal = LUGA2_NewTBCrystal(2, 2, 2);
  ASSERT(Crystal);
  ASSERT(
      LUGA2_TBCrystalSetTBPositionOperator(Crystal, 0, 0, 0, 0, 1.0 + 2.0 * I));
  ASSERT(
      LUGA2_TBCrystalSetTBPositionOperator(Crystal, 1, 1, 1, 1, 3.0 + 4.0 * I));

  ASSERT(!LUGA2_TBCrystalSetTBPositionOperator(NULL, 0, 0, 0, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetTBPositionOperator(Crystal, 2, 0, 0, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetTBPositionOperator(Crystal, 0, 2, 0, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetTBPositionOperator(Crystal, 0, 0, 2, 0, 5.0));
  ASSERT(!LUGA2_TBCrystalSetTBPositionOperator(Crystal, 0, 0, 0, 2, 5.0));
  ASSERT(
      !LUGA2_TBCrystalSetTBPositionOperator(Crystal, SIZE_MAX, 0, 0, 0, 5.0));
  ASSERT(
      !LUGA2_TBCrystalSetTBPositionOperator(Crystal, 0, SIZE_MAX, 0, 0, 5.0));
  ASSERT(
      !LUGA2_TBCrystalSetTBPositionOperator(Crystal, 0, 0, SIZE_MAX, 0, 5.0));
  ASSERT(
      !LUGA2_TBCrystalSetTBPositionOperator(Crystal, 0, 0, 0, SIZE_MAX, 5.0));

  ASSERT(!LUGA2_TBCrystalGetTBPositionOperator(NULL, 0, 0, 0, 0, &Val));
  ASSERT(creal(Val) == 0x1234);
  ASSERT(cimag(Val) == 0x5678);
  ASSERT(!LUGA2_TBCrystalGetTBPositionOperator(Crystal, 2, 0, 0, 0, &Val));
  ASSERT(creal(Val) == 0x1234);
  ASSERT(!LUGA2_TBCrystalGetTBPositionOperator(Crystal, 0, 2, 0, 0, &Val));
  ASSERT(creal(Val) == 0x1234);
  ASSERT(!LUGA2_TBCrystalGetTBPositionOperator(Crystal, 0, 0, 2, 0, &Val));
  ASSERT(creal(Val) == 0x1234);
  ASSERT(!LUGA2_TBCrystalGetTBPositionOperator(Crystal, 0, 0, 0, 2, &Val));
  ASSERT(creal(Val) == 0x1234);
  ASSERT(!LUGA2_TBCrystalGetTBPositionOperator(Crystal, 0, 0, 0, 0, NULL));

  Val = 0.0;
  ASSERT(LUGA2_TBCrystalGetTBPositionOperator(Crystal, 0, 0, 0, 0, &Val));
  ASSERT(creal(Val) == 1.0);
  ASSERT(cimag(Val) == 2.0);
  ASSERT(LUGA2_TBCrystalGetTBPositionOperator(Crystal, 1, 1, 1, 1, &Val));
  ASSERT(creal(Val) == 3.0);
  ASSERT(cimag(Val) == 4.0);

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

typedef struct LUGA2_TBCrystal {
  LUGA2_MAC      *DirectLatticeSpec;
  double         *DirectLattice;
  LUGA2_MAC      *SiteCoordsSpec;
  long int       *SiteCoords;
  LUGA2_MAC      *HamiltonianSpec;
  double complex *Hamiltonian;
  LUGA2_MAC      *PositionOpSpec;
  double complex *PositionOp;
  size_t          Dimensionality;
  size_t          SiteCount;
  size_t          BandCount;
} TBCrystalCopy;

TEST(TBCIStructuralDefectiveObjectTest) {
  LUGA2_TBCrystal *Crystal    = NULL;
  TBCrystalCopy   *CrystalPtr = NULL;
  void            *Tmp;

  double         KPoint[1] = {0.25};
  double complex Array[1];
  size_t         ArrayShape[3];

  Crystal    = LUGA2_NewTBCrystal(1, 1, 1);
  CrystalPtr = (TBCrystalCopy *)Crystal;

  ASSERT(LUGA2_TBCrystalSetTBHamiltonian(Crystal, 0, 0, 0, 1.0));
  ASSERT(LUGA2_TBCrystalSetTBPositionOperator(Crystal, 0, 0, 0, 0, 2.0));

  // Corrupt field: DirectLattice.
  Tmp                       = CrystalPtr->DirectLattice;
  CrystalPtr->DirectLattice = NULL;
  ASSERT(!LUGA2_TBCrystalHamiltonian(Crystal, 1, KPoint, 0, 1, Array, 2,
                                     ArrayShape));
  ASSERT(!LUGA2_TBCrystalPositionOperator(Crystal, 1, KPoint, 0, 1, Array, 3,
                                          ArrayShape));
  CrystalPtr->DirectLattice = Tmp;

  // Corrupt field: SiteCoords.
  Tmp                    = CrystalPtr->SiteCoords;
  CrystalPtr->SiteCoords = NULL;
  ASSERT(!LUGA2_TBCrystalHamiltonian(Crystal, 1, KPoint, 0, 1, Array, 2,
                                     ArrayShape));
  ASSERT(!LUGA2_TBCrystalPositionOperator(Crystal, 1, KPoint, 0, 1, Array, 3,
                                          ArrayShape));
  CrystalPtr->SiteCoords = Tmp;

  // Corrupt field: Hamiltonian.
  Tmp                     = CrystalPtr->Hamiltonian;
  CrystalPtr->Hamiltonian = NULL;
  ASSERT(!LUGA2_TBCrystalHamiltonian(Crystal, 1, KPoint, 0, 1, Array, 2,
                                     ArrayShape));
  CrystalPtr->Hamiltonian = Tmp;

  // Corrupt field: PositionOp.
  Tmp                    = CrystalPtr->PositionOp;
  CrystalPtr->PositionOp = NULL;
  ASSERT(!LUGA2_TBCrystalPositionOperator(Crystal, 1, KPoint, 0, 1, Array, 3,
                                          ArrayShape));
  CrystalPtr->PositionOp = Tmp;

  // The repaired object evaluates both kernels again.
  ASSERT(LUGA2_TBCrystalHamiltonian(Crystal, 1, KPoint, 0, 1, Array, 2,
                                    ArrayShape));
  ASSERT(creal(Array[0]) == 1.0);
  ASSERT(LUGA2_TBCrystalPositionOperator(Crystal, 1, KPoint, 0, 1, Array, 3,
                                         ArrayShape));
  ASSERT(creal(Array[0]) == 2.0);

  LUGA2_FreeTBCrystal(&Crystal);
  ASSERT(!Crystal);
}

TEST_SUITE(TBCIStructuralFunctionReturnSuite,
           TBCrystalDirectLattice_BadInput,
           TBCrystalSites_BadInput,
           TBCrystalHamiltonian_BadInput,
           TBCrystalPositionOperator_BadInput,
           TBCIStructuralDefectiveObjectTest);
