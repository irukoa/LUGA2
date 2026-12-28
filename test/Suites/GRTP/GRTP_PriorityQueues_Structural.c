#include "src/Core/Core.h"
#include "src/GRTP/PriorityQueues.h"
#include "test/CoreSupport/CoreSupport.h"
#include "test/TSD/TSD.h"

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

TEST(FreeIndexedMinBinaryHeap_BadInput) {
  LUGA2_FreeIndexedMinBinaryHeap(NULL);
}

TEST(FreeIndexedMinBinaryHeap_NullHeap) {
  LUGA2_IndexedMinBinaryHeap *Heap = NULL;

  // A handle that already holds nothing is left as it is.
  LUGA2_FreeIndexedMinBinaryHeap(&Heap);
  ASSERT(!Heap);
}

TEST(FreeIndexedMinBinaryHeap_Nominal) {
  LUGA2_IndexedMinBinaryHeap *Heap = NULL;

  Heap = LUGA2_NewIndexedMinBinaryHeap(1);
  ASSERT(Heap);
  LUGA2_FreeIndexedMinBinaryHeap(&Heap);
  ASSERT(!Heap);
}

TEST(NewIndexedMinBinaryHeap_BadInput) {
  LUGA2_IndexedMinBinaryHeap *Heap = NULL;

  Heap = LUGA2_NewIndexedMinBinaryHeap(0);
  ASSERT(!Heap);
}

TEST_F(StructuralCtx,
       NewIndexedMinBinaryHeap_MallocFail1) {
  (void)ContextData;
  LUGA2_IndexedMinBinaryHeap *Heap = NULL;

  SetFallibleMalloc(1);
  Heap = LUGA2_NewIndexedMinBinaryHeap(1);
  ASSERT(!Heap);
}

TEST_F(StructuralCtx,
       NewIndexedMinBinaryHeap_MallocFail2) {
  (void)ContextData;
  LUGA2_IndexedMinBinaryHeap *Heap = NULL;

  SetFallibleMalloc(2);
  Heap = LUGA2_NewIndexedMinBinaryHeap(1);
  ASSERT(!Heap);
}

TEST_F(StructuralCtx,
       NewIndexedMinBinaryHeap_MallocFail3) {
  (void)ContextData;
  LUGA2_IndexedMinBinaryHeap *Heap = NULL;

  SetFallibleMalloc(3);
  Heap = LUGA2_NewIndexedMinBinaryHeap(1);
  ASSERT(!Heap);
}

TEST_F(StructuralCtx,
       NewIndexedMinBinaryHeap_MallocFail4) {
  (void)ContextData;
  LUGA2_IndexedMinBinaryHeap *Heap = NULL;

  SetFallibleMalloc(4);
  Heap = LUGA2_NewIndexedMinBinaryHeap(1);
  ASSERT(!Heap);
}

TEST_F(StructuralCtx,
       NewIndexedMinBinaryHeap_HeapSizeMulOverflowFail) {
  (void)ContextData;
  LUGA2_IndexedMinBinaryHeap *Heap = NULL;

  SetFallibleMulOverflow(1);
  Heap = LUGA2_NewIndexedMinBinaryHeap(1);
  ASSERT(!Heap);
}

TEST_F(StructuralCtx,
       NewIndexedMinBinaryHeap_PrioritySizeMulOverflowFail) {
  (void)ContextData;
  LUGA2_IndexedMinBinaryHeap *Heap = NULL;

  SetFallibleMulOverflow(2);
  Heap = LUGA2_NewIndexedMinBinaryHeap(1);
  ASSERT(!Heap);
}

TEST(IndexedMinBinaryHeapInitialize_BadInput) {
  LUGA2_IndexedMinBinaryHeapInitialize(NULL);
}

TEST(IndexedMinBinaryHeapIsEmpty_BadInput) {
  ASSERT(LUGA2_IndexedMinBinaryHeapIsEmpty(NULL));
}

TEST(IndexedMinBinaryHeapContains_BadInput) {
  ASSERT(!LUGA2_IndexedMinBinaryHeapContains(NULL, 0));
}

TEST(IndexedMinBinaryHeapDecreaseKey_BadInput) {
  ASSERT(!LUGA2_IndexedMinBinaryHeapDecreaseKey(NULL, 0, (double)0.0));
}

TEST(IndexedMinBinaryHeapExtractMinimum_BadInput) {
  ASSERT(!LUGA2_IndexedMinBinaryHeapExtractMinimum(NULL, NULL, NULL));
}

TEST(IndexedMinBinaryHeapPeekMinimum_BadInput) {
  ASSERT(!LUGA2_IndexedMinBinaryHeapPeekMinimum(NULL, NULL, NULL));
}

TEST_SUITE(IndexedMinBinaryHeapContractSuite,
           FreeIndexedMinBinaryHeap_BadInput,
           FreeIndexedMinBinaryHeap_NullHeap,
           FreeIndexedMinBinaryHeap_Nominal,
           NewIndexedMinBinaryHeap_BadInput,
           IndexedMinBinaryHeapInitialize_BadInput,
           IndexedMinBinaryHeapIsEmpty_BadInput,
           IndexedMinBinaryHeapContains_BadInput,
           IndexedMinBinaryHeapDecreaseKey_BadInput,
           IndexedMinBinaryHeapExtractMinimum_BadInput,
           IndexedMinBinaryHeapPeekMinimum_BadInput);

TEST_SUITE(IndexedMinBinaryHeapAllocationSuite,
           NewIndexedMinBinaryHeap_MallocFail1,
           NewIndexedMinBinaryHeap_MallocFail2,
           NewIndexedMinBinaryHeap_MallocFail3,
           NewIndexedMinBinaryHeap_MallocFail4,
           NewIndexedMinBinaryHeap_HeapSizeMulOverflowFail,
           NewIndexedMinBinaryHeap_PrioritySizeMulOverflowFail);
