#ifndef LUGA2_Core_CH
#define LUGA2_Core_CH

#include "src/Core/FunctionMacros.h"
#include <stdbool.h>
#include <stdlib.h>

void Core_Free(void *Ptr);

APIDEC(void *,
       Core_Malloc,
       const size_t Size);

APIDEC(void *,
       Core_Realloc,
       void        *Ptr,
       const size_t NewSize);

APIDEC(bool,
       Core_AddOverflow,
       const size_t A,
       const size_t B,
       size_t      *Res);

APIDEC(bool,
       Core_MulOverflow,
       const size_t A,
       const size_t B,
       size_t      *Res);

#endif
