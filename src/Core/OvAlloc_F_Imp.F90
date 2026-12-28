#include "src/Core/OvAlloc_C_Int.M90"
#include "src/Core/CoreFortran.M90"

submodule (OverrideAllocators:OvAlloc_C_Interfaces) OvAlloc_F_Implementation

  use, intrinsic :: ISO_C_BINDING, only: C_LOC
  use CoreFortran, only: FortranMulOverflow

  implicit none

  integer(C_SIZE_T), parameter :: ByteToBit = 8_C_SIZE_T

  contains

  module procedure AllocatorOverrideSetBuffer
    integer(C_SIZE_T) :: Bytes

    if (.not.associated(Buffer)) then
      Success = .false.
      return
    endif
    if (size(Buffer, KIND = C_SIZE_T) == 0_C_SIZE_T) then
      Success = .false.
      return
    endif
    if (.not.is_contiguous(Buffer)) then
      Success = .false.
      return
    endif
    if (logical(FortranMulOverflow(A   = size(Buffer, KIND = C_SIZE_T), &
                                   B   = int(storage_size(Buffer, KIND = C_SIZE_T) / ByteToBit, C_SIZE_T), &
                                   Res = Bytes))) then
      Success = .false.
      return
    endif
    Success = logical(LUGA2_AllocatorOverrideSet(C_LOC(Buffer), Bytes))
  end procedure AllocatorOverrideSetBuffer

  module procedure AllocatorOverrideSetAddress
    if (Size <= 0_C_SIZE_T) then
      Success = .false.
      return
    endif
    Success = logical(LUGA2_AllocatorOverrideSet(Ptr, Size))
  end procedure AllocatorOverrideSetAddress

  module procedure AllocatorReset
    call LUGA2_AllocatorReset()
  end procedure AllocatorReset

end submodule OvAlloc_F_Implementation
