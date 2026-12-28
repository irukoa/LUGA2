#include "src/Core/Core.h"
#include "src/MAC/MultidimensionalArrayContainers.h"

struct LUGA2_MAC {
  size_t          Rank;
  size_t         *Shape;
  size_t          ElementCount;
  LUGA2_MACLayout Layout;
};

void LUGA2_FreeMAC(LUGA2_MAC **ContainerReference) {
  if (!ContainerReference) {
    return;
  }
  if (*ContainerReference) {
    LUGA2_Core_Free((*ContainerReference)->Shape);
    LUGA2_Core_Free(*ContainerReference);
    *ContainerReference = NULL;
  }
}

LUGA2_MAC *LUGA2_NewMAC(const size_t          Rank,
                        const size_t          Shape[Rank],
                        const LUGA2_MACLayout Layout) {
  LUGA2_MAC *Container = NULL;
  size_t     i;
  size_t     ShapeSize;

  size_t ElementCount = (size_t)1;
  size_t Reference;

  if (Rank == 0) {
    return NULL;
  }
  if (!Shape) {
    return NULL;
  }
  if ((Layout != LUGA2_COLUMN_MAJOR) && (Layout != LUGA2_ROW_MAJOR)) {
    return NULL;
  }
  for (i = 0; i < Rank; i++) {
    if (Shape[i] == (size_t)0) {
      ElementCount = (size_t)0;
      break;
    }
  }
  for (i = 0; i < Rank; i++) {
    Reference = ElementCount;
    // Note: Shape[i] = 0 allowed.
    if (LUGA2_Core_MulOverflow(Reference, Shape[i], &ElementCount)) {
      return NULL;
    }
  }
  Container = (LUGA2_MAC *)LUGA2_Core_Malloc(sizeof(LUGA2_MAC));
  if (!Container) {
    return NULL;
  }
  Container->Shape = NULL;
  if (LUGA2_Core_MulOverflow(Rank, sizeof(size_t), &ShapeSize)) {
    LUGA2_Core_Free(Container);
    return NULL;
  }
  Container->Shape = (size_t *)LUGA2_Core_Malloc(ShapeSize);
  if (!Container->Shape) {
    LUGA2_Core_Free(Container);
    return NULL;
  }
  Container->Rank = Rank;
  for (i = 0; i < Rank; i++) {
    Container->Shape[i] = Shape[i];
  }
  Container->ElementCount = ElementCount;
  Container->Layout       = Layout;
  return Container;
}

size_t LUGA2_MACGetRank(const LUGA2_MAC *Container) {
  if (Container) {
    return Container->Rank;
  }
  return (size_t)0;
}

const size_t *LUGA2_MACGetShape(const LUGA2_MAC *Container) {
  if (Container) {
    return Container->Shape;
  }
  return (size_t *)NULL;
}

size_t LUGA2_MACGetElementCount(const LUGA2_MAC *Container) {
  if (Container) {
    return Container->ElementCount;
  }
  return (size_t)0;
}

LUGA2_MACLayout LUGA2_MACGetLayout(const LUGA2_MAC *Container) {
  if (Container) {
    return Container->Layout;
  }
  return (LUGA2_MACLayout)0;
}

void LUGA2_MACFlatToMultidimensional(const LUGA2_MAC *Container,
                                     const size_t     Rank,
                                     const size_t     FlatIndex,
                                     size_t MultidimensionalIndex[Rank]) {
  size_t i;
  size_t Counter;
  if (!Container) {
    return;
  }
  if (Container->Rank != Rank) {
    return;
  }
  if (FlatIndex >= Container->ElementCount) {
    return;
  }
  if (!MultidimensionalIndex) {
    return;
  }
  Counter = FlatIndex;
  switch (Container->Layout) {
  case LUGA2_COLUMN_MAJOR:
    for (i = 0; i < Container->Rank; i++) {
      MultidimensionalIndex[i] = Counter % Container->Shape[i];
      Counter = (Counter - MultidimensionalIndex[i]) / Container->Shape[i];
    }
    break;
  case LUGA2_ROW_MAJOR:
    for (i = Container->Rank; i-- > 0;) {
      MultidimensionalIndex[i] = Counter % Container->Shape[i];
      Counter = (Counter - MultidimensionalIndex[i]) / Container->Shape[i];
    }
    break;
  }
}

void LUGA2_MACMultidimensionalToFlat(const LUGA2_MAC *Container,
                                     const size_t     Rank,
                                     const size_t MultidimensionalIndex[Rank],
                                     size_t      *FlatIndex) {
  size_t i;
  size_t Counter;
  if (!Container) {
    return;
  }
  if (Container->Rank != Rank) {
    return;
  }
  if (!MultidimensionalIndex) {
    return;
  }
  for (i = 0; i < Rank; i++) {
    if (MultidimensionalIndex[i] >= Container->Shape[i]) {
      return;
    }
  }
  if (!FlatIndex) {
    return;
  }
  Counter = 0;
  switch (Container->Layout) {
  case LUGA2_COLUMN_MAJOR:
    for (i = Container->Rank; i-- > 0;) {
      Counter = Counter * Container->Shape[i] + MultidimensionalIndex[i];
    }
    break;
  case LUGA2_ROW_MAJOR:
    for (i = 0; i < Container->Rank; i++) {
      Counter = Counter * Container->Shape[i] + MultidimensionalIndex[i];
    }
    break;
  }
  *FlatIndex = Counter;
}
