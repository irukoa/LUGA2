#include "src/MAC/MultidimensionalArrayContainers.h"
#include "test/TSD/TSD.h"
#include <stdint.h>

TEST(MACFlatToMultidimensionalColumnMajor) {
  LUGA2_MAC *Container = NULL;
  size_t     Arr[3];

  Container = LUGA2_NewMAC(3, (size_t[]){1, 2, 3}, LUGA2_COLUMN_MAJOR);
  ASSERT(Container);

  LUGA2_MACFlatToMultidimensional(Container, 3, 0, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 0);
  ASSERT(Arr[2] == 0);
  LUGA2_MACFlatToMultidimensional(Container, 3, 1, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 1);
  ASSERT(Arr[2] == 0);
  LUGA2_MACFlatToMultidimensional(Container, 3, 2, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 0);
  ASSERT(Arr[2] == 1);
  LUGA2_MACFlatToMultidimensional(Container, 3, 3, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 1);
  ASSERT(Arr[2] == 1);
  LUGA2_MACFlatToMultidimensional(Container, 3, 4, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 0);
  ASSERT(Arr[2] == 2);
  LUGA2_MACFlatToMultidimensional(Container, 3, 5, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 1);
  ASSERT(Arr[2] == 2);

  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);
}

TEST(MACFlatToMultidimensionalRowMajor) {
  LUGA2_MAC *Container = NULL;
  size_t     Arr[3];

  Container = LUGA2_NewMAC(3, (size_t[]){1, 2, 3}, LUGA2_ROW_MAJOR);
  ASSERT(Container);

  LUGA2_MACFlatToMultidimensional(Container, 3, 0, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 0);
  ASSERT(Arr[2] == 0);
  LUGA2_MACFlatToMultidimensional(Container, 3, 1, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 0);
  ASSERT(Arr[2] == 1);
  LUGA2_MACFlatToMultidimensional(Container, 3, 2, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 0);
  ASSERT(Arr[2] == 2);
  LUGA2_MACFlatToMultidimensional(Container, 3, 3, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 1);
  ASSERT(Arr[2] == 0);
  LUGA2_MACFlatToMultidimensional(Container, 3, 4, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 1);
  ASSERT(Arr[2] == 1);
  LUGA2_MACFlatToMultidimensional(Container, 3, 5, Arr);
  ASSERT(Arr[0] == 0);
  ASSERT(Arr[1] == 1);
  ASSERT(Arr[2] == 2);

  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);
}

TEST_SUITE(MACFunctionalFlatToMultidimensionalSuite,
           MACFlatToMultidimensionalColumnMajor,
           MACFlatToMultidimensionalRowMajor);

TEST(MACMultidimensionalToFlatColumnMajor) {
  LUGA2_MAC *Container = NULL;
  size_t     Mem;

  Container = LUGA2_NewMAC(3, (size_t[]){1, 2, 3}, LUGA2_COLUMN_MAJOR);
  ASSERT(Container);

  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 0, 0}, &Mem);
  ASSERT(Mem == 0);
  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 1, 0}, &Mem);
  ASSERT(Mem == 1);
  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 0, 1}, &Mem);
  ASSERT(Mem == 2);
  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 1, 1}, &Mem);
  ASSERT(Mem == 3);
  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 0, 2}, &Mem);
  ASSERT(Mem == 4);
  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 1, 2}, &Mem);
  ASSERT(Mem == 5);

  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);
}

TEST(MACMultidimensionalToFlatRowMajor) {
  LUGA2_MAC *Container = NULL;
  size_t     Mem;

  Container = LUGA2_NewMAC(3, (size_t[]){1, 2, 3}, LUGA2_ROW_MAJOR);
  ASSERT(Container);

  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 0, 0}, &Mem);
  ASSERT(Mem == 0);
  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 0, 1}, &Mem);
  ASSERT(Mem == 1);
  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 0, 2}, &Mem);
  ASSERT(Mem == 2);
  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 1, 0}, &Mem);
  ASSERT(Mem == 3);
  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 1, 1}, &Mem);
  ASSERT(Mem == 4);
  LUGA2_MACMultidimensionalToFlat(Container, 3, (size_t[]){0, 1, 2}, &Mem);
  ASSERT(Mem == 5);

  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);
}

TEST_SUITE(MACFunctionalMultidimensionalToFlatSuite,
           MACMultidimensionalToFlatColumnMajor,
           MACMultidimensionalToFlatRowMajor);

size_t ipow2(unsigned int exp) {
  if (exp >= SIZE_WIDTH)
    return 0;
  return (size_t)1 << exp;
}

TEST(MACMulOverflowWithCero) {
  LUGA2_MAC *Container = NULL;

  Container =
      LUGA2_NewMAC(3, (size_t[]){0, SIZE_MAX, SIZE_MAX}, LUGA2_ROW_MAJOR);
  ASSERT(Container);
  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);

  Container =
      LUGA2_NewMAC(3, (size_t[]){SIZE_MAX, SIZE_MAX, 0}, LUGA2_ROW_MAJOR);
  ASSERT(Container);
  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);
}

TEST(MACMulOverflow) {
  LUGA2_MAC *Container = NULL;
  size_t     SqrtSizeMaxPlusOne;

  SqrtSizeMaxPlusOne = ipow2(SIZE_WIDTH / 2); // 2^(32) on 64-bit ststems

  // SqrtSizeMaxPlusOne*SqrtSizeMaxPlusOne is 0 in size_t arithmetic.
  Container = LUGA2_NewMAC(
      2, (size_t[]){SqrtSizeMaxPlusOne, SqrtSizeMaxPlusOne}, LUGA2_ROW_MAJOR);
  ASSERT(!Container);
  LUGA2_FreeMAC(&Container);
  ASSERT(!Container);
}

TEST_SUITE(MACFunctionalMulOverflowSuite,
           MACMulOverflow,
           MACMulOverflowWithCero);
