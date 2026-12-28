#include "src/Core/Core.h"
#include "src/Core/OverrideAllocators.h"
#include "test/TSD/TSD.h"

#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define BUFFER_SIZE 512

// The buffers are aligned to LUGA2_MemAlignment so the nominal tests start from
// a base that LUGA2_AllocatorOverrideSet adopts without padding. The attribute
// is not a requirement of Set, which aligns any base up itself, and
// CoreAllocatorOverrideMisalignedBaseNominal is the test that hands it one that
// needs aligning.

// True when Ptr falls inside the Size bytes that start at Buffer.
static bool InBuffer(const void  *Ptr,
                     const void  *Buffer,
                     const size_t Size) {
  uintptr_t Address = (uintptr_t)Ptr;
  uintptr_t Base    = (uintptr_t)Buffer;

  return (Address >= Base) && ((Address - Base) < Size);
}

static bool IsAligned(const void *Ptr) {
  return ((uintptr_t)Ptr % LUGA2_MemAlignment) == 0;
}

TEST(CoreAllocatorOverrideNominal) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *First;
  uint8_t                                    *Second;
  size_t                                      i;

  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));

  First  = LUGA2_Core_Malloc(100);
  Second = LUGA2_Core_Malloc(100);
  ASSERT_X(First);
  ASSERT_X(Second);

  ASSERT(First != Second);
  ASSERT(InBuffer(First, Buffer, sizeof(Buffer)));
  ASSERT(InBuffer(Second, Buffer, sizeof(Buffer)));
  ASSERT(IsAligned(First));
  ASSERT(IsAligned(Second));
  ASSERT((uintptr_t)Second >= (uintptr_t)First + 100);

  memset(First, 0xA5, 100);
  memset(Second, 0x5A, 100);
  for (i = 0; i < 100; i++) {
    ASSERT(First[i] == 0xA5);
    ASSERT(Second[i] == 0x5A);
  }

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideReallocInPlaceNominal) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Block;
  uint8_t                                    *Next;
  size_t                                      i;

  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));

  Block = LUGA2_Core_Malloc(16);
  ASSERT_X(Block);
  memset(Block, 0xA5, 16);

  // Growing the newest block keeps the address and the payload.
  ASSERT(LUGA2_Core_Realloc(Block, 448) == Block);
  for (i = 0; i < 16; i++) {
    ASSERT(Block[i] == 0xA5);
  }
  memset(Block, 0x5A, 448);
  for (i = 0; i < 448; i++) {
    ASSERT(Block[i] == 0x5A);
  }

  // Only the delta was spent: had the payload moved, the abandoned block would
  // stand between the base and the new one and this request would not fit.
  Next = LUGA2_Core_Malloc(16);
  ASSERT_X(Next);
  ASSERT(InBuffer(Next, Buffer, sizeof(Buffer)));
  ASSERT((uintptr_t)Next >= (uintptr_t)Block + 448);

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideReallocMoveNominal) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *First;
  uint8_t                                    *Second;
  uint8_t                                    *Grown;
  size_t                                      i;

  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));

  First  = LUGA2_Core_Malloc(64);
  Second = LUGA2_Core_Malloc(64);
  ASSERT_X(First);
  ASSERT_X(Second);
  for (i = 0; i < 64; i++) {
    First[i]  = (uint8_t)(0x80 + i);
    Second[i] = (uint8_t)(0x40 + i);
  }

  // A newer block follows the first one, so its payload has to move, and the
  // fresh block lands above that newest one.
  Grown = LUGA2_Core_Realloc(First, 128);
  ASSERT_X(Grown);
  ASSERT(Grown != First);
  ASSERT(InBuffer(Grown, Buffer, sizeof(Buffer)));
  ASSERT(IsAligned(Grown));
  ASSERT((uintptr_t)Grown >= (uintptr_t)Second + 64);
  for (i = 0; i < 64; i++) {
    ASSERT(Grown[i] == (uint8_t)(0x80 + i));
    ASSERT(Second[i] == (uint8_t)(0x40 + i));
  }
  memset(Grown, 0x11, 128);
  for (i = 0; i < 128; i++) {
    ASSERT(Grown[i] == 0x11);
  }

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideReallocShrinkNominal) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Block;
  uint8_t                                    *Next;
  size_t                                      i;

  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));

  Block = LUGA2_Core_Malloc(128);
  ASSERT_X(Block);
  memset(Block, 0xC3, 128);

  // A smaller request keeps the block where it stands, payload and space alike.
  ASSERT(LUGA2_Core_Realloc(Block, 32) == Block);
  for (i = 0; i < 128; i++) {
    ASSERT(Block[i] == 0xC3);
  }
  Next = LUGA2_Core_Malloc(16);
  ASSERT_X(Next);
  ASSERT((uintptr_t)Next >= (uintptr_t)Block + 128);

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideReallocSourceNominal) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Heap;
  uint8_t                                    *Block;
  uint8_t                                    *Grown;
  size_t                                      i;

  Heap = LUGA2_Core_Malloc(32);
  ASSERT_X(Heap);
  memset(Heap, 0x2D, 32);

  // The registration is not what this test checks, and the block below proves
  // it took: a rejected call would leave the block on the heap.
  (void)LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer));

  // Realloc of nothing takes the block from the region that is active.
  Block = LUGA2_Core_Realloc(NULL, 32);
  ASSERT_X(Block);
  ASSERT(InBuffer(Block, Buffer, sizeof(Buffer)));
  memset(Block, 0x4E, 32);

  // A heap block keeps the heap and its payload.
  Grown = LUGA2_Core_Realloc(Heap, 64);
  ASSERT_X(Grown);
  ASSERT(!InBuffer(Grown, Buffer, sizeof(Buffer)));
  for (i = 0; i < 32; i++) {
    ASSERT(Grown[i] == 0x2D);
  }
  LUGA2_Core_Free(Grown);

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideExhaustionNominal) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Block;
  uint8_t                                    *Previous = NULL;
  size_t                                      Count    = 0;

  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));

  for (;;) {
    Block = LUGA2_Core_Malloc(16);
    if (Block == NULL) {
      break;
    }
    ASSERT(InBuffer(Block, Buffer, sizeof(Buffer)));
    ASSERT(IsAligned(Block));
    ASSERT((Previous == NULL) ||
           ((uintptr_t)Block >= (uintptr_t)Previous + 16));
    memset(Block, 0x77, 16);
    Previous = Block;
    Count++;
  }
  ASSERT(Count > 0);
  // A rejected request leaves the region where the last block left it.
  ASSERT(LUGA2_Core_Malloc(16) == NULL);
  ASSERT(LUGA2_Core_Malloc(1) == NULL);
  ASSERT(Previous != NULL);

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideMisalignedBaseNominal) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *First;
  uint8_t                                    *Second;

  // The base sits one byte into the buffer, so Set has to align it up.
  ASSERT(LUGA2_AllocatorOverrideSet(Buffer + 1, sizeof(Buffer) - 1));

  First  = LUGA2_Core_Malloc(33);
  Second = LUGA2_Core_Malloc(33);
  ASSERT_X(First);
  ASSERT_X(Second);
  ASSERT(IsAligned(First));
  ASSERT(IsAligned(Second));
  ASSERT((uintptr_t)First > (uintptr_t)Buffer);
  ASSERT(InBuffer(First, Buffer, sizeof(Buffer)));
  ASSERT(InBuffer(Second, Buffer, sizeof(Buffer)));
  ASSERT((uintptr_t)Second >= (uintptr_t)First + 33);

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideResetNominal) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Block;
  uint8_t                                    *Reused;
  size_t                                      i;

  // Reset is safe when nothing is registered.
  LUGA2_AllocatorReset();
  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));
  Block = LUGA2_Core_Malloc(64);
  ASSERT_X(Block);
  ASSERT(InBuffer(Block, Buffer, sizeof(Buffer)));
  memset(Block, 0xA5, 64);

  LUGA2_AllocatorReset();
  LUGA2_AllocatorReset();

  // Reset does not touch the buffer: the block it handed out is still there.
  for (i = 0; i < 64; i++) {
    ASSERT(Block[i] == 0xA5);
  }

  // The next block comes from the heap again.
  Block = LUGA2_Core_Malloc(64);
  ASSERT_X(Block);
  ASSERT(!InBuffer(Block, Buffer, sizeof(Buffer)));
  LUGA2_Core_Free(Block);

  // Registrations do not pile up: a Set on the same buffer starts it again
  // from its base, with the space the first round had spent handed back.
  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));
  Reused = LUGA2_Core_Malloc(64);
  ASSERT_X(Reused);
  ASSERT(InBuffer(Reused, Buffer, sizeof(Buffer)));
  ASSERT((uintptr_t)Reused - (uintptr_t)Buffer < 4 * LUGA2_MemAlignment);

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideReplaceNominal) {
  static _Alignas(LUGA2_MemAlignment) uint8_t First[BUFFER_SIZE];
  static _Alignas(LUGA2_MemAlignment) uint8_t Second[BUFFER_SIZE];
  uint8_t                                    *Block;
  uint8_t                                    *Replacement;
  size_t                                      i;

  ASSERT_X(LUGA2_AllocatorOverrideSet(First, sizeof(First)));
  Block = LUGA2_Core_Malloc(64);
  ASSERT_X(Block);
  ASSERT(InBuffer(Block, First, sizeof(First)));
  memset(Block, 0xA5, 64);

  // Set on a thread that already has a buffer replaces the region: the blocks
  // come from the second buffer, from its base, and the block of the first one
  // is still there, untouched, and no longer the caller's to release.
  ASSERT_X(LUGA2_AllocatorOverrideSet(Second, sizeof(Second)));
  Replacement = LUGA2_Core_Malloc(64);
  ASSERT_X(Replacement);
  ASSERT(InBuffer(Replacement, Second, sizeof(Second)));
  ASSERT(IsAligned(Replacement));
  ASSERT((uintptr_t)Replacement - (uintptr_t)Second < 4 * LUGA2_MemAlignment);
  memset(Replacement, 0x5A, 64);
  for (i = 0; i < 64; i++) {
    ASSERT(Replacement[i] == 0x5A);
    ASSERT(Block[i] == 0xA5);
  }

  LUGA2_AllocatorReset();
}

typedef struct ThreadRun {
  _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  size_t Iterations;
  bool   UseOverride;
  bool   Failed;
} ThreadRun;

// Runs outside the test framework, so the outcome is reported through Failed:
// the calling thread is the one that asserts.
static void *ThreadBody(void *Data) {
  ThreadRun *Run = Data;
  uint8_t   *Block;
  uint8_t   *Grown;
  size_t     i;
  size_t     Round;

  if (!Run->UseOverride) {
    // A thread that never called Set allocates from the heap.
    for (Round = 0; Round < Run->Iterations; Round++) {
      Block = LUGA2_Core_Malloc(64);
      if ((Block == NULL) ||
          (InBuffer(Block, Run->Buffer, sizeof(Run->Buffer)))) {
        Run->Failed = true;
        return NULL;
      }
      memset(Block, 0x5A, 64);
      LUGA2_Core_Free(Block);
    }
    return NULL;
  }
  for (Round = 0; Round < Run->Iterations; Round++) {
    // A rejected registration fails the check below, which is the outcome this
    // thread reports.
    (void)LUGA2_AllocatorOverrideSet(Run->Buffer, sizeof(Run->Buffer));
    Block = LUGA2_Core_Malloc(64);
    if ((Block == NULL) ||
        (!InBuffer(Block, Run->Buffer, sizeof(Run->Buffer))) ||
        (!IsAligned(Block))) {
      Run->Failed = true;
      break;
    }
    memset(Block, 0x3C, 64);
    // The block is the newest one of its thread, so it must grow in place.
    Grown = LUGA2_Core_Realloc(Block, 128);
    if ((Grown == NULL) ||
        (!InBuffer(Grown, Run->Buffer, sizeof(Run->Buffer)))) {
      Run->Failed = true;
      break;
    }
    for (i = 0; i < 64; i++) {
      if (Grown[i] != 0x3C) {
        Run->Failed = true;
        break;
      }
    }
    LUGA2_AllocatorReset();
  }
  LUGA2_AllocatorReset();
  return NULL;
}

TEST(CoreAllocatorOverrideThreadIsolationNominal) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  ThreadRun OverrideRun = {.Iterations  = 64,
                           .UseOverride = true,
                           .Failed      = false};
  ThreadRun HeapRun = {.Iterations = 64, .UseOverride = false, .Failed = false};
  pthread_t OverrideThread;
  pthread_t HeapThread;
  uint8_t  *Block;
  uint8_t  *Grown;
  size_t    i;

  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));
  Block = LUGA2_Core_Malloc(64);
  ASSERT_X(Block);
  memset(Block, 0x6B, 64);
  ASSERT(InBuffer(Block, Buffer, sizeof(Buffer)));

  ASSERT_X(pthread_create(&OverrideThread, NULL, ThreadBody, &OverrideRun) ==
           0);
  ASSERT_X(pthread_create(&HeapThread, NULL, ThreadBody, &HeapRun) == 0);
  ASSERT(pthread_join(OverrideThread, NULL) == 0);
  ASSERT(pthread_join(HeapThread, NULL) == 0);

  ASSERT(!OverrideRun.Failed);
  ASSERT(!HeapRun.Failed);

  // The main thread keeps its own region across the calls of the workers.
  Grown = LUGA2_Core_Realloc(Block, 128);
  ASSERT_X(Grown);
  ASSERT(InBuffer(Grown, Buffer, sizeof(Buffer)));
  for (i = 0; i < 64; i++) {
    ASSERT(Grown[i] == 0x6B);
  }

  LUGA2_AllocatorReset();
  Block = LUGA2_Core_Malloc(64);
  ASSERT_X(Block);
  ASSERT(!InBuffer(Block, Buffer, sizeof(Buffer)));
  LUGA2_Core_Free(Block);
}

TEST(CoreAllocatorOverrideSetRejected) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Block;

  // Without a buffer the heap is the only source.
  ASSERT(!LUGA2_AllocatorOverrideSet(NULL, sizeof(Buffer)));
  Block = LUGA2_Core_Malloc(64);
  ASSERT_X(Block);
  ASSERT(!InBuffer(Block, Buffer, sizeof(Buffer)));
  LUGA2_Core_Free(Block);

  ASSERT(!LUGA2_AllocatorOverrideSet(Buffer, 0));
  Block = LUGA2_Core_Malloc(64);
  ASSERT_X(Block);
  ASSERT(!InBuffer(Block, Buffer, sizeof(Buffer)));
  LUGA2_Core_Free(Block);

  // A buffer that cannot hold its own alignment padding is rejected.
  ASSERT(!LUGA2_AllocatorOverrideSet(Buffer + 1, 1));
  Block = LUGA2_Core_Malloc(64);
  ASSERT_X(Block);
  ASSERT(!InBuffer(Block, Buffer, sizeof(Buffer)));
  LUGA2_Core_Free(Block);

  // A rejected call leaves the region that is already registered in force.
  ASSERT(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));
  ASSERT(!LUGA2_AllocatorOverrideSet(NULL, sizeof(Buffer)));
  ASSERT(!LUGA2_AllocatorOverrideSet(Buffer, 0));
  ASSERT(!LUGA2_AllocatorOverrideSet(Buffer + 1, 1));
  Block = LUGA2_Core_Malloc(64);
  ASSERT_X(Block);
  ASSERT(InBuffer(Block, Buffer, sizeof(Buffer)));

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverridePaddingBoundary) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Block;

  // A base one byte into an aligned buffer costs LUGA2_MemAlignment - 1 bytes
  // of padding, so a Size equal to it is all padding and is refused, and the
  // heap is still the source afterwards.
  ASSERT(!LUGA2_AllocatorOverrideSet(Buffer + 1, LUGA2_MemAlignment - 1));
  Block = LUGA2_Core_Malloc(64);
  ASSERT_X(Block);
  ASSERT(!InBuffer(Block, Buffer, sizeof(Buffer)));
  LUGA2_Core_Free(Block);

  // One byte more is accepted and leaves exactly one usable byte, which is
  // less than a block: the region is registered and holds nothing.
  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer + 1, LUGA2_MemAlignment));
  ASSERT(LUGA2_Core_Malloc(1) == NULL);

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideZeroSize) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Block;
  uint8_t                                    *Next;
  size_t                                      i;

  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));

  // A zero request is rejected and spends no space.
  ASSERT(LUGA2_Core_Malloc(0) == NULL);
  Block = LUGA2_Core_Malloc(16);
  ASSERT_X(Block);
  ASSERT(InBuffer(Block, Buffer, sizeof(Buffer)));
  memset(Block, 0xA5, 16);

  // A zero reallocation is rejected as well and leaves the block alone.
  ASSERT(LUGA2_Core_Realloc(Block, 0) == NULL);
  ASSERT(LUGA2_Core_Realloc(NULL, 0) == NULL);
  for (i = 0; i < 16; i++) {
    ASSERT(Block[i] == 0xA5);
  }
  Next = LUGA2_Core_Malloc(16);
  ASSERT_X(Next);
  ASSERT((uintptr_t)Next >= (uintptr_t)Block + 16);

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideReallocFailureKeepsBlock) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Older;
  uint8_t                                    *Filler;
  size_t                                      i;

  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));

  Older = LUGA2_Core_Malloc(64);
  ASSERT_X(Older);
  memset(Older, 0xA5, 64);

  // A growth the region cannot hold fails, keeps the block, and leaves the
  // offset where it was: the filler would not fit past a spent block.
  ASSERT(LUGA2_Core_Realloc(Older, sizeof(Buffer) * 2) == NULL);
  for (i = 0; i < 64; i++) {
    ASSERT(Older[i] == 0xA5);
  }
  Filler = LUGA2_Core_Malloc(400);
  ASSERT_X(Filler);
  ASSERT(InBuffer(Filler, Buffer, sizeof(Buffer)));

  // With a later block in the way the payload has to move, and the move fails
  // for want of room without touching the original.
  ASSERT(LUGA2_Core_Realloc(Older, 128) == NULL);
  for (i = 0; i < 64; i++) {
    ASSERT(Older[i] == 0xA5);
  }
  ASSERT(LUGA2_Core_Malloc(1) == NULL);

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideFreeClassification) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Heap;
  uint8_t                                    *Block;
  uint8_t                                    *Next;
  size_t                                      i;

  Heap = LUGA2_Core_Malloc(64);
  ASSERT_X(Heap);
  memset(Heap, 0x5A, 64);

  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));
  LUGA2_Core_Free(NULL);
  // The heap block allocated before Set is still the caller's to release.
  for (i = 0; i < 64; i++) {
    ASSERT(Heap[i] == 0x5A);
  }
  LUGA2_Core_Free(Heap);

  // A block from the buffer is not released: Free is a no-op and the next one
  // is taken above it.
  Block = LUGA2_Core_Malloc(64);
  ASSERT_X(Block);
  LUGA2_Core_Free(Block);
  Next = LUGA2_Core_Malloc(64);
  ASSERT_X(Next);
  ASSERT(InBuffer(Next, Buffer, sizeof(Buffer)));
  ASSERT((uintptr_t)Next >= (uintptr_t)Block + 64);

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideOverflowGuard) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Block;

  // A region that claims the whole address space must not wrap the checked
  // arithmetic that sizes a block.
  ASSERT(LUGA2_AllocatorOverrideSet(Buffer, SIZE_MAX));

  // The request that cannot be rounded up to the alignment is rejected.
  ASSERT(LUGA2_Core_Malloc(SIZE_MAX) == NULL);
  // One that fits is granted, and the one that would carry the offset past
  // SIZE_MAX is rejected instead of wrapping to a low address.
  Block = LUGA2_Core_Malloc(SIZE_MAX / 4);
  ASSERT_X(Block);
  ASSERT(InBuffer(Block, Buffer, sizeof(Buffer)));
  ASSERT(IsAligned(Block));
  ASSERT(LUGA2_Core_Malloc(3 * (SIZE_MAX / 4)) == NULL);

  LUGA2_AllocatorReset();
}

TEST(CoreAllocatorOverrideReallocOverflowGuard) {
  static _Alignas(LUGA2_MemAlignment) uint8_t Buffer[BUFFER_SIZE];
  uint8_t                                    *Anchor;
  uint8_t                                    *Guest;
  size_t                                      i;

  // A resident block below the newest one: the base offset is no longer zero,
  // so the rounded end of a growth has an offset to overflow into.
  ASSERT_X(LUGA2_AllocatorOverrideSet(Buffer, sizeof(Buffer)));
  Anchor = LUGA2_Core_Malloc(8);
  ASSERT_X(Anchor);
  Guest = LUGA2_Core_Malloc(8);
  ASSERT_X(Guest);
  memset(Guest, 0x5A, 8);

  // A growth is rejected when its size cannot be rounded up, when the rounded
  // payload does not leave room for the header, and when the rounded block
  // would carry the base offset past SIZE_MAX.
  ASSERT(LUGA2_Core_Realloc(Guest, SIZE_MAX) == NULL);
  ASSERT(LUGA2_Core_Realloc(Guest, SIZE_MAX - 20) == NULL);
  ASSERT(LUGA2_Core_Realloc(Guest, SIZE_MAX - 40) == NULL);

  // Every refusal leaves the block and its neighbours as they were.
  for (i = 0; i < 8; i++) {
    ASSERT(Guest[i] == 0x5A);
  }
  ASSERT(InBuffer(Anchor, Buffer, sizeof(Buffer)));
  ASSERT(InBuffer(Guest, Buffer, sizeof(Buffer)));

  LUGA2_AllocatorReset();
}

TEST_SUITE(CoreAllocatorOverrideNominalSuite,
           CoreAllocatorOverrideNominal,
           CoreAllocatorOverrideReallocInPlaceNominal,
           CoreAllocatorOverrideReallocMoveNominal,
           CoreAllocatorOverrideReallocShrinkNominal,
           CoreAllocatorOverrideReallocSourceNominal,
           CoreAllocatorOverrideExhaustionNominal,
           CoreAllocatorOverrideMisalignedBaseNominal,
           CoreAllocatorOverrideResetNominal,
           CoreAllocatorOverrideReplaceNominal,
           CoreAllocatorOverrideThreadIsolationNominal);

TEST_SUITE(CoreAllocatorOverrideContractSuite,
           CoreAllocatorOverrideSetRejected,
           CoreAllocatorOverridePaddingBoundary,
           CoreAllocatorOverrideZeroSize,
           CoreAllocatorOverrideReallocFailureKeepsBlock,
           CoreAllocatorOverrideFreeClassification,
           CoreAllocatorOverrideOverflowGuard,
           CoreAllocatorOverrideReallocOverflowGuard);
