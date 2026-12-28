#include "src/Core/Core.h"
#include "src/Core/OverrideAllocators.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static _Thread_local bool     OverrideAllocations      = false;
static _Thread_local uint8_t *OverridedAllocator       = NULL;
static _Thread_local size_t   OverridedAllocatorSize   = 0;
static _Thread_local size_t   OverridedAllocatorOffset = 0;

typedef struct _OverrideBlockHeader {
  _Alignas(max_align_t) size_t Size;
} OverrideBlockHeader;

static bool IsOverrideBlock(const void *Ptr) {
  uintptr_t Address;
  uintptr_t Base;

  if ((!OverrideAllocations) || (Ptr == NULL)) {
    return false;
  }
  Address = (uintptr_t)Ptr;
  Base    = (uintptr_t)OverridedAllocator;
  return (Address >= Base) && ((Address - Base) < OverridedAllocatorSize);
}

// Round a request up to the alignment; true when the rounding overflows.
static bool AlignOverrideSize(const size_t Size,
                              size_t      *Result) {
  size_t Padded;

  if (LUGA2_Core_AddOverflow(Size, LUGA2_MemAlignment - 1, &Padded)) {
    return true;
  }
  *Result = (Padded / LUGA2_MemAlignment) * LUGA2_MemAlignment;
  return false;
}

bool LUGA2_AllocatorOverrideSet(const void  *Ptr,
                                const size_t Size) {
  uintptr_t Raw;
  size_t    Padding;

  if ((Ptr == NULL) || (Size == 0)) {
    return false;
  }
  // The base is aligned up so every block inherits the alignment; the padding
  // comes out of Size, so at most LUGA2_MemAlignment - 1 usable bytes are lost.
  Raw = (uintptr_t)Ptr;
  Padding =
      (LUGA2_MemAlignment - (Raw % LUGA2_MemAlignment)) % LUGA2_MemAlignment;
  if (Padding >= Size) {
    return false;
  }
  OverrideAllocations      = true;
  OverridedAllocator       = (uint8_t *)(Raw + Padding);
  OverridedAllocatorSize   = Size - Padding;
  OverridedAllocatorOffset = 0;
  return true;
}

void LUGA2_AllocatorReset(void) {
  OverrideAllocations      = false;
  OverridedAllocator       = NULL;
  OverridedAllocatorSize   = 0;
  OverridedAllocatorOffset = 0;
}

void LUGA2_Core_Free(void *Ptr) {
  if (!IsOverrideBlock(Ptr)) {
    free(Ptr);
  }
}

APIDEF(void *,
       LUGA2_Core_Malloc,
       const size_t Size) {
  const size_t         HeaderSize = sizeof(OverrideBlockHeader);
  OverrideBlockHeader *Header;
  size_t               AlignedSize;
  size_t               BlockSize;
  size_t               NewOffset;

  if (Size == 0) {
    return NULL;
  }
  if (!OverrideAllocations) {
    return (void *)malloc(Size);
  }
  // The block carries a header and rounds its payload up to the alignment;
  // every term is checked before a byte of the buffer is committed.
  if ((Size > OverridedAllocatorSize) ||
      AlignOverrideSize(Size, &AlignedSize) ||
      LUGA2_Core_AddOverflow(HeaderSize, AlignedSize, &BlockSize) ||
      (BlockSize > OverridedAllocatorSize) ||
      LUGA2_Core_AddOverflow(OverridedAllocatorOffset, BlockSize, &NewOffset) ||
      (NewOffset > OverridedAllocatorSize)) {
    return NULL;
  }
  Header =
      (OverrideBlockHeader *)(OverridedAllocator + OverridedAllocatorOffset);
  Header->Size             = Size;
  OverridedAllocatorOffset = NewOffset;
  return Header + 1;
}

APIDEF(void *,
       LUGA2_Core_Realloc,
       void        *Ptr,
       const size_t NewSize) {
  const size_t         HeaderSize = sizeof(OverrideBlockHeader);
  OverrideBlockHeader *Header;
  void                *New;
  size_t               OldSize;
  size_t               OldAligned;
  size_t               NewAligned;
  size_t               BlockSize;
  size_t               BlockEnd;
  size_t               BlockOffset;
  size_t               NewOffset;

  if (NewSize == 0) {
    return NULL;
  }
  if (Ptr == NULL) {
    return LUGA2_Core_Malloc(NewSize);
  }
  if (!IsOverrideBlock(Ptr)) {
    return (void *)realloc(Ptr, NewSize);
  }
  Header  = ((OverrideBlockHeader *)Ptr) - 1;
  OldSize = Header->Size;
  // The block already holds every requested byte.
  if (NewSize <= OldSize) {
    return Ptr;
  }
  // Grow the newest block where it stands.
  BlockOffset = (size_t)((uint8_t *)Header - OverridedAllocator);
  if ((!AlignOverrideSize(OldSize, &OldAligned)) &&
      (!LUGA2_Core_AddOverflow(HeaderSize, OldAligned, &BlockSize)) &&
      (!LUGA2_Core_AddOverflow(BlockOffset, BlockSize, &BlockEnd)) &&
      (BlockEnd == OverridedAllocatorOffset)) {
    if ((!AlignOverrideSize(NewSize, &NewAligned)) &&
        (!LUGA2_Core_AddOverflow(HeaderSize, NewAligned, &BlockSize)) &&
        (!LUGA2_Core_AddOverflow(BlockOffset, BlockSize, &NewOffset)) &&
        (NewOffset <= OverridedAllocatorSize)) {
      Header->Size             = NewSize;
      OverridedAllocatorOffset = NewOffset;
      return Ptr;
    }
    return NULL;
  }
  New = LUGA2_Core_Malloc(NewSize);
  if (New == NULL) {
    return NULL;
  }
  memcpy(New, Ptr, OldSize);
  return New;
}

APIDEF(bool,
       LUGA2_Core_AddOverflow,
       const size_t A,
       const size_t B,
       size_t      *Res) {
  return __builtin_add_overflow(A, B, Res);
}

APIDEF(bool,
       LUGA2_Core_MulOverflow,
       const size_t A,
       const size_t B,
       size_t      *Res) {
  return __builtin_mul_overflow(A, B, Res);
}

// Fortran-side wrappers.

void LUGA2_FortranFree(void *Ptr) { LUGA2_Core_Free(Ptr); }

void *LUGA2_FortranMalloc(const size_t Size) { return LUGA2_Core_Malloc(Size); }

bool LUGA2_FortranAddOverflow(const size_t A,
                              const size_t B,
                              size_t      *Res) {
  return LUGA2_Core_AddOverflow(A, B, Res);
}

bool LUGA2_FortranMulOverflow(const size_t A,
                              const size_t B,
                              size_t      *Res) {
  return LUGA2_Core_MulOverflow(A, B, Res);
}
