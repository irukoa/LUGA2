#include "src/Core/Core.h"
#include "src/Core/OverrideAllocators.h"
#include "src/MAC/MultidimensionalArrayContainers.h"
#include "test/CoreSupport/CoreSupport.h"
#include "test/TSD/TSD.h"
#include <stdint.h>

CONTEXT_FN(StructuralSetup) {
  (void)ContextData;
  LUGA2_Core_Malloc = FallibleMalloc;
  ResetFallibleMalloc();
  LUGA2_Core_MulOverflow = FallibleMulOverflow;
  ResetFallibleMulOverflow();
}
CONTEXT_FN(StructuralTeardown) {
  (void)ContextData;
  RESET_FN(LUGA2_Core_Malloc);
  RESET_FN(LUGA2_Core_MulOverflow);
}
CONTEXT(StructuralCtx,
        StructuralSetup,
        StructuralTeardown,
        (size_t)0);

TEST(FreeMAC_BadInput) { LUGA2_FreeMAC(NULL); }

TEST(FreeMAC_Nominal) {
  LUGA2_MAC *Container = NULL;

  Container = LUGA2_NewMAC(1, (size_t[]){1}, LUGA2_COLUMN_MAJOR);
  ASSERT(Container);
  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);
}

TEST(NewMAC_BadInput) {
  LUGA2_MAC *Container = NULL;

  Container = LUGA2_NewMAC(0, (size_t[]){1}, LUGA2_COLUMN_MAJOR);
  ASSERT(!Container);
  Container = LUGA2_NewMAC(1, NULL, LUGA2_COLUMN_MAJOR);
  ASSERT(!Container);
  Container = LUGA2_NewMAC(1, (size_t[]){1}, LUGA2_ROW_MAJOR + 1);
  ASSERT(!Container);
}

TEST_F(StructuralCtx,
       NewMAC_OverflowFail) {
  (void)ContextData;
  LUGA2_MAC *Container = NULL;

  SetFallibleMulOverflow(1);
  Container = LUGA2_NewMAC(1, (size_t[]){1}, LUGA2_COLUMN_MAJOR);
  ASSERT(!Container);
}

TEST_F(StructuralCtx,
       NewMAC_ShapeSizeMulOverflowFail) {
  (void)ContextData;
  LUGA2_MAC *Container = NULL;

  SetFallibleMulOverflow(2);
  Container = LUGA2_NewMAC(1, (size_t[]){1}, LUGA2_COLUMN_MAJOR);
  ASSERT(!Container);
}

TEST_F(StructuralCtx,
       NewMAC_MainAllocFail) {
  (void)ContextData;
  LUGA2_MAC *Container = NULL;

  SetFallibleMalloc(1);
  Container = LUGA2_NewMAC(1, (size_t[]){1}, LUGA2_COLUMN_MAJOR);
  ASSERT(!Container);
}

TEST_F(StructuralCtx,
       NewMAC_ShapeAllocFail) {
  (void)ContextData;
  LUGA2_MAC *Container = NULL;

  SetFallibleMalloc(2);
  Container = LUGA2_NewMAC(1, (size_t[]){1}, LUGA2_COLUMN_MAJOR);
  ASSERT(!Container);
}

TEST(NewMAC_Nominal) {
  LUGA2_MAC    *Container = NULL;
  const size_t *ShapePrt;

  Container = LUGA2_NewMAC(3, (size_t[]){1, 2, 3}, LUGA2_COLUMN_MAJOR);
  ASSERT(Container);

  ASSERT(LUGA2_MACGetRank(Container) == 3);
  ShapePrt = LUGA2_MACGetShape(Container);
  ASSERT(ShapePrt[0] == 1);
  ASSERT(ShapePrt[1] == 2);
  ASSERT(ShapePrt[2] == 3);
  ASSERT(LUGA2_MACGetElementCount(Container) == 1 * 2 * 3);
  ASSERT(LUGA2_MACGetLayout(Container) == LUGA2_COLUMN_MAJOR);

  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);
}

TEST_SUITE(MACStructuralContractSuite,
           FreeMAC_BadInput,
           FreeMAC_Nominal,
           NewMAC_BadInput,
           NewMAC_Nominal);

TEST_SUITE(MACStructuralAllocationSuite,
           NewMAC_OverflowFail,
           NewMAC_ShapeSizeMulOverflowFail,
           NewMAC_MainAllocFail,
           NewMAC_ShapeAllocFail);

TEST(MACNullFunctionReturn_Nominal) {
  ASSERT(LUGA2_MACGetRank(NULL) == 0);
  ASSERT(LUGA2_MACGetShape(NULL) == NULL);
  ASSERT(LUGA2_MACGetElementCount(NULL) == 0);
  ASSERT(LUGA2_MACGetLayout(NULL) == 0);
}

TEST(MACFlatToMultidimensionalReturn_Nominal) {
  LUGA2_MAC *Container                = NULL;
  size_t     MultidimensionalIndex[2] = {0x12345678};

  Container = LUGA2_NewMAC(1, (size_t[]){1}, LUGA2_COLUMN_MAJOR);
  ASSERT(Container);

  LUGA2_MACFlatToMultidimensional(NULL, 1, 0, MultidimensionalIndex);
  ASSERT(MultidimensionalIndex[0] == 0x12345678);

  LUGA2_MACFlatToMultidimensional(Container, 2, 0, MultidimensionalIndex);
  ASSERT(MultidimensionalIndex[0] == 0x12345678);

  LUGA2_MACFlatToMultidimensional(Container, 1, 1, MultidimensionalIndex);
  ASSERT(MultidimensionalIndex[0] == 0x12345678);

  LUGA2_MACFlatToMultidimensional(Container, 1, 0, NULL);
  ASSERT(MultidimensionalIndex[0] == 0x12345678);

  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);
}

TEST(MACMultidimensionalToFlatReturn_Nominal) {
  LUGA2_MAC *Container = NULL;
  size_t     FlatIndex = 0x12345678;

  Container = LUGA2_NewMAC(1, (size_t[]){1}, LUGA2_COLUMN_MAJOR);
  ASSERT(Container);

  LUGA2_MACMultidimensionalToFlat(NULL, 1, (size_t[]){0}, &FlatIndex);
  ASSERT(FlatIndex == 0x12345678);

  LUGA2_MACMultidimensionalToFlat(Container, 2, (size_t[]){0, 0}, &FlatIndex);
  ASSERT(FlatIndex == 0x12345678);

  LUGA2_MACMultidimensionalToFlat(Container, 1, NULL, &FlatIndex);
  ASSERT(FlatIndex == 0x12345678);

  LUGA2_MACMultidimensionalToFlat(Container, 1, (size_t[]){1}, &FlatIndex);
  ASSERT(FlatIndex == 0x12345678);

  LUGA2_MACMultidimensionalToFlat(Container, 1, (size_t[]){0}, NULL);
  ASSERT(FlatIndex == 0x12345678);

  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);
}

TEST_SUITE(MACStructuralFunctionReturnSuite,
           MACNullFunctionReturn_Nominal,
           MACFlatToMultidimensionalReturn_Nominal,
           MACMultidimensionalToFlatReturn_Nominal);

TEST(NewMAC_OverrideNominal) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[512];
  LUGA2_MAC                                  *Container = NULL;
  const size_t                               *Shape;
  uintptr_t                                   Base = (uintptr_t)Buffer;
  uintptr_t                                   Address;

  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));

  Container = LUGA2_NewMAC(2, (size_t[]){2, 3}, LUGA2_COLUMN_MAJOR);
  ASSERT_X(Container);
  ASSERT((uintptr_t)Container >= Base);
  ASSERT(((uintptr_t)Container - Base) < sizeof(Buffer));
  ASSERT(((uintptr_t)Container % LUGA2_MemAlignment) == 0);

  Shape = LUGA2_MACGetShape(Container);
  ASSERT_X(Shape);
  Address = (uintptr_t)Shape;
  ASSERT(Address >= Base);
  ASSERT((Address - Base) < sizeof(Buffer));
  ASSERT(Address % LUGA2_MemAlignment == 0);
  ASSERT(Shape[0] == 2);
  ASSERT(Shape[1] == 3);
  ASSERT(LUGA2_MACGetElementCount(Container) == 6);
  ASSERT(LUGA2_MACGetLayout(Container) == LUGA2_COLUMN_MAJOR);

  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);

  LUGA2_AllocatorReset();
}

TEST_SUITE(MACStructuralOverrideSuite,
           NewMAC_OverrideNominal);
