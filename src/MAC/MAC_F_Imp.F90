#include "src/MAC/MAC_C_Int.M90"

submodule (MultidimensionalArrayContainers:MAC_C_Interfaces) MAC_F_Implementation

  use, intrinsic :: ISO_C_BINDING, only: C_ASSOCIATED, C_F_POINTER

  implicit none

  contains

  module procedure FortranCopyMAC
    if (C_ASSOCIATED(Copy%OpaqueHandle, Original%OpaqueHandle)) return
    if (C_ASSOCIATED(Copy%OpaqueHandle)) call FortranFreeMAC(Copy)
    Copy%OpaqueHandle = Original%OpaqueHandle
    Copy%Init         = Original%Init
    Copy%Owner        = .false.
  end procedure FortranCopyMAC

  module procedure FortranFreeMAC
    if (Container%Owner) then
      call FreeMAC(Container%OpaqueHandle)
    else
      Container%OpaqueHandle = C_NULL_PTR
    endif
    Container%Init = .false.
  end procedure FortranFreeMAC

  module procedure FortranFreeMAC_Final
    if (Container%Owner) then
      call FreeMAC(Container%OpaqueHandle)
    else
      Container%OpaqueHandle = C_NULL_PTR
    endif
    Container%Init = .false.
  end procedure FortranFreeMAC_Final

  module procedure FortranNewMAC
    integer(MACLayout) :: LocalLayout
    type(C_PTR)        :: NewHandle

    if (present(Layout)) then
      if ((Layout == COLUMN_MAJOR) .or. &
          (Layout == ROW_MAJOR)) then
        LocalLayout = Layout
      else
        LocalLayout = COLUMN_MAJOR
      endif
    else
      LocalLayout = COLUMN_MAJOR
    endif

    if (any(Shape < 0_C_SIZE_T)) return

    NewHandle = NewMAC(Rank   = size(Shape, KIND = C_SIZE_T), &
                       Shape  = Shape, &
                       Layout = LocalLayout)

    !The previous container is released only once the new handle exists, so
    !a rejected call leaves the object as it was.
    if (.not.C_ASSOCIATED(NewHandle)) return

    if (C_ASSOCIATED(Container%OpaqueHandle)) call FortranFreeMAC(Container)
    Container%OpaqueHandle = NewHandle
    Container%Init         = .true.
    Container%Owner        = .true.
  end procedure FortranNewMAC

  module procedure FortranInitialized
    Initialized = Container%Init
  end procedure FortranInitialized

  module procedure FortranMACGetRank
    Rank = MACGetRank(Container%OpaqueHandle)
  end procedure FortranMACGetRank

  module procedure FortranMACGetShape
    type(C_PTR)                :: ShapeCPtr
    integer(C_SIZE_T), pointer :: ShapeFPtr(:)

    ShapeCPtr = MACGetShape(Container%OpaqueHandle)
    call C_F_POINTER(ShapeCPtr, &
                     ShapeFPtr, &
                     [MACGetRank(Container%OpaqueHandle)])
    Shape = ShapeFPtr
  end procedure FortranMACGetShape

  module procedure FortranMACGetElementCount
    ElementCount = MACGetElementCount(Container%OpaqueHandle)
  end procedure FortranMACGetElementCount

  module procedure FortranMACGetLayout
    Layout = MACGetLayout(Container%OpaqueHandle)
  end procedure FortranMACGetLayout

  module procedure FortranMACFlatToMultidimensional
    call MACFlatToMultidimensional(OpaqueHandle          = Container%OpaqueHandle, &
                                   Rank                  = MACGetRank(Container%OpaqueHandle), &
                                   FlatIndex             = FlatIndex, &
                                   MultidimensionalIndex = MultidimensionalIndex)
  end procedure FortranMACFlatToMultidimensional

  module procedure FortranMACMultidimensionalToFlat
    call MACMultidimensionalToFlat(OpaqueHandle          = Container%OpaqueHandle, &
                                   Rank                  = MACGetRank(Container%OpaqueHandle), &
                                   MultidimensionalIndex = MultidimensionalIndex, &
                                   FlatIndex             = FlatIndex)
  end procedure FortranMACMultidimensionalToFlat

end submodule MAC_F_Implementation
