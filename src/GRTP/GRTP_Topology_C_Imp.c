#include "src/Core/Core.h"
#include "src/GRTP/GraphUtilities.h"

const double LUGA2_C_INFINITY = INFINITY;
const size_t LUGA2_C_SIZE_MAX = SIZE_MAX;

static int CompareSizeT(const void *Lhs,
                        const void *Rhs) {
  const size_t x = *(const size_t *)Lhs;
  const size_t y = *(const size_t *)Rhs;

  return (x > y) - (x < y);
}

struct LUGA2_GraphSupportBuilder {
  size_t   VertexCount;
  size_t  *VertexEdgeCount; // VertexEdgeCount[i] = N_i. Number of connections
                            // from vertex #i = [0, VertexCount - 1].
  size_t **VertexConnectivity; // VertexConnectivity[i][j] = V_ij. The vertex
                               // that vertex #i connects to with connection
                               // label #j = [0, N_i - 1].
};

void LUGA2_FreeGraphSupportBuilder(
    LUGA2_GraphSupportBuilder **BuilderReference) {
  size_t i;
  if (!BuilderReference) {
    return;
  }
  if (*BuilderReference) {
    for (i = 0; i < (*BuilderReference)->VertexCount; i++) {
      LUGA2_Core_Free((*BuilderReference)->VertexConnectivity[i]);
    }
    LUGA2_Core_Free((*BuilderReference)->VertexConnectivity);
    LUGA2_Core_Free((*BuilderReference)->VertexEdgeCount);
    LUGA2_Core_Free((*BuilderReference));
    *BuilderReference = NULL;
  }
}

LUGA2_GraphSupportBuilder *
LUGA2_NewGraphSupportBuilder(const size_t VertexCount) {
  LUGA2_GraphSupportBuilder *Builder = NULL;
  size_t                     i, Size;
  bool                       AllocatedBuilder         = false;
  bool                       AllocatedVertexEdgeCount = false;

  if (VertexCount == 0) {
    return NULL;
  }
  Builder = (LUGA2_GraphSupportBuilder *)LUGA2_Core_Malloc(
      sizeof(LUGA2_GraphSupportBuilder));
  if (!Builder) {
    return NULL;
  }
  AllocatedBuilder     = true;
  Builder->VertexCount = VertexCount;
  if (LUGA2_Core_MulOverflow(VertexCount, sizeof(size_t), &Size)) {
    goto cleanup;
  }
  Builder->VertexEdgeCount = (size_t *)LUGA2_Core_Malloc(Size);
  if (!Builder->VertexEdgeCount) {
    goto cleanup;
  }
  AllocatedVertexEdgeCount = true;
  for (i = 0; i < VertexCount; i++) {
    Builder->VertexEdgeCount[i] = 0;
  }
  if (LUGA2_Core_MulOverflow(VertexCount, sizeof(size_t *), &Size)) {
    goto cleanup;
  }
  Builder->VertexConnectivity = (size_t **)LUGA2_Core_Malloc(Size);
  if (!Builder->VertexConnectivity) {
    goto cleanup;
  }
  for (i = 0; i < VertexCount; i++) {
    Builder->VertexConnectivity[i] = NULL;
  }
  return Builder;
cleanup:
  if (AllocatedVertexEdgeCount)
    LUGA2_Core_Free(Builder->VertexEdgeCount);
  if (AllocatedBuilder)
    LUGA2_Core_Free(Builder);
  return NULL;
}

bool LUGA2_GraphSupportBuilderAddEdge(LUGA2_GraphSupportBuilder *Builder,
                                      const size_t               Origin,
                                      const size_t               Destination) {
  size_t i, NewElementCount, NewSize;
  void  *TmpConnectivity = NULL;

  if (!Builder) {
    return false;
  }
  if ((Origin >= Builder->VertexCount) ||
      (Destination >= Builder->VertexCount)) {
    return false;
  }
  for (i = 0; i < Builder->VertexEdgeCount[Origin]; i++) {
    if (Builder->VertexConnectivity[Origin][i] == Destination) {
      return false;
    }
  }
  if (LUGA2_Core_AddOverflow(Builder->VertexEdgeCount[Origin], (size_t)1,
                             &NewElementCount)) {
    return false;
  }
  if (LUGA2_Core_MulOverflow(sizeof(size_t), NewElementCount, &NewSize)) {
    return false;
  }
  TmpConnectivity =
      LUGA2_Core_Realloc((void *)Builder->VertexConnectivity[Origin], NewSize);
  if (!TmpConnectivity) {
    return false;
  }
  Builder->VertexConnectivity[Origin] = (size_t *)TmpConnectivity;
  Builder->VertexConnectivity[Origin][Builder->VertexEdgeCount[Origin]] =
      Destination;
  Builder->VertexEdgeCount[Origin] = NewElementCount;
  return true;
}

bool LUGA2_GraphSupportBuilderRemoveEdge(LUGA2_GraphSupportBuilder *Builder,
                                         const size_t               Origin,
                                         const size_t Destination) {
  size_t i, TmpIndex;
  void  *TmpConnectivity = NULL;
  bool   Match           = false;

  if (!Builder) {
    return false;
  }
  if ((Origin >= Builder->VertexCount) ||
      (Destination >= Builder->VertexCount)) {
    return false;
  }
  if (Builder->VertexEdgeCount[Origin] == 0) {
    return false;
  }
  for (i = 0; i < Builder->VertexEdgeCount[Origin]; i++) {
    if (Builder->VertexConnectivity[Origin][i] == Destination) {
      Match = true;
      break;
    }
  }
  if (!Match) {
    return false;
  }
  TmpIndex =
      Builder->VertexConnectivity[Origin][Builder->VertexEdgeCount[Origin] - 1];
  Builder->VertexConnectivity[Origin][Builder->VertexEdgeCount[Origin] - 1] =
      Builder->VertexConnectivity[Origin][i];
  Builder->VertexConnectivity[Origin][i] = TmpIndex;

  if (Builder->VertexEdgeCount[Origin] - 1 == 0) {
    LUGA2_Core_Free(Builder->VertexConnectivity[Origin]);
    Builder->VertexConnectivity[Origin] = NULL;
  } else {
    TmpConnectivity = LUGA2_Core_Realloc(
        (void *)Builder->VertexConnectivity[Origin],
        sizeof(size_t) * (Builder->VertexEdgeCount[Origin] - 1));
    if (!TmpConnectivity) {
      return false;
    }
    Builder->VertexConnectivity[Origin] = (size_t *)TmpConnectivity;
  }
  Builder->VertexEdgeCount[Origin] = Builder->VertexEdgeCount[Origin] - 1;
  return true;
}

size_t LUGA2_GraphSupportBuilderGetVertexCount(
    const LUGA2_GraphSupportBuilder *Builder) {
  if (!Builder) {
    return 0;
  }
  return Builder->VertexCount;
}

size_t LUGA2_GraphSupportBuilderGetEdgeCount(
    const LUGA2_GraphSupportBuilder *Builder) {
  size_t i, Count;

  if (!Builder) {
    return 0;
  }
  Count = 0;
  for (i = 0; i < Builder->VertexCount; i++) {
    if (LUGA2_Core_AddOverflow(Count, Builder->VertexEdgeCount[i], &Count)) {
      return 0;
    }
  }
  return Count;
}

size_t LUGA2_GraphSupportBuilderGetNeighborCount(
    const LUGA2_GraphSupportBuilder *Builder,
    const size_t                     Vertex) {
  if (!Builder) {
    return 0;
  }
  if (Vertex >= Builder->VertexCount) {
    return 0;
  }
  return Builder->VertexEdgeCount[Vertex];
}

const size_t *
LUGA2_GraphSupportBuilderGetNeighbors(const LUGA2_GraphSupportBuilder *Builder,
                                      const size_t                     Vertex) {
  if (!Builder) {
    return NULL;
  }
  if (Vertex >= Builder->VertexCount) {
    return NULL;
  }
  return Builder->VertexConnectivity[Vertex];
}

bool LUGA2_GraphSupportBuilderHasEdge(const LUGA2_GraphSupportBuilder *Builder,
                                      const size_t                     Origin,
                                      const size_t Destination) {
  bool   Match = false;
  size_t i;

  if (!Builder) {
    return Match;
  }
  if ((Origin >= Builder->VertexCount) ||
      (Destination >= Builder->VertexCount)) {
    return Match;
  }
  for (i = 0; i < Builder->VertexEdgeCount[Origin]; i++) {
    if (Builder->VertexConnectivity[Origin][i] == Destination) {
      Match = true;
      break;
    }
  }
  return Match;
}

struct LUGA2_GraphSupport {
  size_t  VertexCount;
  size_t  EdgeCount;
  size_t *VertexOffsets;
  size_t *FlatVertexConnectivity;
};

void LUGA2_FreeGraphSupport(LUGA2_GraphSupport **SupportReference) {
  if (!SupportReference) {
    return;
  }
  if (*SupportReference) {
    LUGA2_Core_Free((*SupportReference)->VertexOffsets);
    LUGA2_Core_Free((*SupportReference)->FlatVertexConnectivity);
    LUGA2_Core_Free((*SupportReference));
    *SupportReference = NULL;
  }
}

LUGA2_GraphSupport *
LUGA2_NewGraphSupport(const LUGA2_GraphSupportBuilder *Builder) {
  LUGA2_GraphSupport *Support = NULL;
  size_t              i, j, Counter, Size, EdgeCount;
  bool                AllocatedSupport       = false;
  bool                AllocatedVertexOffsets = false;

  if (!Builder) {
    return NULL;
  }
  Support = (LUGA2_GraphSupport *)LUGA2_Core_Malloc(sizeof(LUGA2_GraphSupport));
  if (!Support) {
    return NULL;
  }
  AllocatedSupport     = true;
  Support->VertexCount = Builder->VertexCount;
  if (LUGA2_Core_AddOverflow(Support->VertexCount, 1, &Size)) {
    goto cleanup;
  }
  if (LUGA2_Core_MulOverflow(Size, sizeof(size_t), &Size)) {
    goto cleanup;
  }
  Support->VertexOffsets = (size_t *)LUGA2_Core_Malloc(Size);
  if (!Support->VertexOffsets) {
    goto cleanup;
  }
  AllocatedVertexOffsets = true;
  EdgeCount              = 0;
  for (i = 0; i < Builder->VertexCount; i++) {
    Support->VertexOffsets[i] = EdgeCount;
    if (LUGA2_Core_AddOverflow(EdgeCount, Builder->VertexEdgeCount[i],
                               &EdgeCount)) {
      goto cleanup;
    }
  }
  Support->EdgeCount                           = EdgeCount;
  Support->VertexOffsets[Builder->VertexCount] = Support->EdgeCount;
  if (Support->EdgeCount > 0) {
    if (LUGA2_Core_MulOverflow(Support->EdgeCount, sizeof(size_t), &Size)) {
      goto cleanup;
    }
    Support->FlatVertexConnectivity = (size_t *)LUGA2_Core_Malloc(Size);
    if (!Support->FlatVertexConnectivity) {
      goto cleanup;
    }
  } else {
    Support->FlatVertexConnectivity = NULL;
  }
  Counter = 0;
  for (i = 0; i < Builder->VertexCount; i++) {
    for (j = 0; j < Builder->VertexEdgeCount[i]; j++) {
      Support->FlatVertexConnectivity[Counter] =
          Builder->VertexConnectivity[i][j];
      Counter++;
    }
    if (Builder->VertexEdgeCount[i] > 1) {
      qsort(&(Support->FlatVertexConnectivity[Support->VertexOffsets[i]]),
            Builder->VertexEdgeCount[i], sizeof(size_t), CompareSizeT);
    }
  }
  return Support;
cleanup:
  if (AllocatedVertexOffsets)
    LUGA2_Core_Free(Support->VertexOffsets);
  if (AllocatedSupport)
    LUGA2_Core_Free(Support);
  return NULL;
}

LUGA2_GraphSupport *
LUGA2_NewGraphSupportTranspose(const LUGA2_GraphSupport *Support) {
  LUGA2_GraphSupport *Transpose = NULL;
  size_t             *Cursor    = NULL;
  size_t              i, j, Origin, Destination, Count, Offset, Size;

  if (!Support) {
    return NULL;
  }
  Transpose =
      (LUGA2_GraphSupport *)LUGA2_Core_Malloc(sizeof(LUGA2_GraphSupport));
  if (!Transpose) {
    return NULL;
  }
  Transpose->VertexCount            = Support->VertexCount;
  Transpose->EdgeCount              = Support->EdgeCount;
  Transpose->VertexOffsets          = NULL;
  Transpose->FlatVertexConnectivity = NULL;
  if (LUGA2_Core_AddOverflow(Transpose->VertexCount, 1, &Size)) {
    goto cleanup;
  }
  if (LUGA2_Core_MulOverflow(Size, sizeof(size_t), &Size)) {
    goto cleanup;
  }
  Transpose->VertexOffsets = (size_t *)LUGA2_Core_Malloc(Size);
  if (!Transpose->VertexOffsets) {
    goto cleanup;
  }
  for (i = 0; i <= Transpose->VertexCount; i++) {
    Transpose->VertexOffsets[i] = 0;
  }
  // Pass 1: the in-degree of every vertex, held one slot up so that the prefix
  // sum below turns the counts into offsets in place.
  for (i = 0; i < Transpose->EdgeCount; i++) {
    Destination = Support->FlatVertexConnectivity[i];
    if (LUGA2_Core_AddOverflow(Transpose->VertexOffsets[Destination + 1], 1,
                               &Count)) {
      goto cleanup;
    }
    Transpose->VertexOffsets[Destination + 1] = Count;
  }
  for (i = 1; i <= Transpose->VertexCount; i++) {
    if (LUGA2_Core_AddOverflow(Transpose->VertexOffsets[i],
                               Transpose->VertexOffsets[i - 1], &Count)) {
      goto cleanup;
    }
    Transpose->VertexOffsets[i] = Count;
  }
  if (Transpose->EdgeCount > 0) {
    if (LUGA2_Core_MulOverflow(Transpose->EdgeCount, sizeof(size_t), &Size)) {
      goto cleanup;
    }
    Transpose->FlatVertexConnectivity = (size_t *)LUGA2_Core_Malloc(Size);
    if (!Transpose->FlatVertexConnectivity) {
      goto cleanup;
    }
  }
  if (LUGA2_Core_MulOverflow(Transpose->VertexCount, sizeof(size_t), &Size)) {
    goto cleanup;
  }
  Cursor = (size_t *)LUGA2_Core_Malloc(Size);
  if (!Cursor) {
    goto cleanup;
  }
  for (i = 0; i < Transpose->VertexCount; i++) {
    Cursor[i] = Transpose->VertexOffsets[i];
  }
  // Pass 2: a scatter that writes each edge where its destination row expects
  // it. The origins ascend and the rows of Support are sorted, so every row of
  // the result comes out sorted and needs no sort of its own.
  for (Origin = 0; Origin < Transpose->VertexCount; Origin++) {
    for (j = Support->VertexOffsets[Origin];
         j < Support->VertexOffsets[Origin + 1]; j++) {
      Destination = Support->FlatVertexConnectivity[j];
      Offset      = Cursor[Destination];
      Transpose->FlatVertexConnectivity[Offset] = Origin;
      Cursor[Destination]                       = Offset + 1;
    }
  }
  LUGA2_Core_Free(Cursor);
  return Transpose;
cleanup:
  LUGA2_Core_Free(Cursor);
  LUGA2_Core_Free(Transpose->VertexOffsets);
  LUGA2_Core_Free(Transpose->FlatVertexConnectivity);
  LUGA2_Core_Free(Transpose);
  return NULL;
}

size_t LUGA2_GraphSupportGetVertexCount(const LUGA2_GraphSupport *Support) {
  if (!Support) {
    return 0;
  }
  return Support->VertexCount;
}

size_t LUGA2_GraphSupportGetEdgeCount(const LUGA2_GraphSupport *Support) {
  if (!Support) {
    return 0;
  }
  return Support->EdgeCount;
}

size_t LUGA2_GraphSupportGetNeighborCount(const LUGA2_GraphSupport *Support,
                                          const size_t              Vertex) {
  if (!Support) {
    return 0;
  }
  if (Vertex >= Support->VertexCount) {
    return 0;
  }
  return Support->VertexOffsets[Vertex + 1] - Support->VertexOffsets[Vertex];
}

const size_t *LUGA2_GraphSupportGetNeighbors(const LUGA2_GraphSupport *Support,
                                             const size_t              Vertex) {
  if (!Support) {
    return NULL;
  }
  if (Vertex >= Support->VertexCount) {
    return NULL;
  }
  if (Support->VertexOffsets[Vertex] == Support->VertexOffsets[Vertex + 1]) {
    return NULL;
  }
  return &(Support->FlatVertexConnectivity[Support->VertexOffsets[Vertex]]);
}

bool LUGA2_GraphSupportGetEdgeIndex(const LUGA2_GraphSupport *Support,
                                    const size_t              Origin,
                                    const size_t              Destination,
                                    size_t                   *EdgeIndex) {
  size_t NeighborCount;
  size_t Left, Right, Middle;
  size_t Offset;

  if (!Support) {
    return false;
  }
  if (!EdgeIndex) {
    return false;
  }
  if ((Origin >= Support->VertexCount) ||
      (Destination >= Support->VertexCount)) {
    return false;
  }
  NeighborCount = LUGA2_GraphSupportGetNeighborCount(Support, Origin);
  Left          = 0;
  Right         = NeighborCount;
  while (Left < Right) {
    Middle = Left + (Right - Left) / 2;
    Offset = Support->VertexOffsets[Origin] + Middle;
    if (Support->FlatVertexConnectivity[Offset] < Destination) {
      Left = Middle + 1;
    } else if (Support->FlatVertexConnectivity[Offset] > Destination) {
      Right = Middle;
    } else {
      *EdgeIndex = Offset;
      return true;
    }
  }
  return false;
}

bool LUGA2_GraphSupportGetEdgeVertices(const LUGA2_GraphSupport *Support,
                                       const size_t              EdgeIndex,
                                       size_t                   *Origin,
                                       size_t                   *Destination) {
  size_t Left, Right, Middle;

  if (!Support) {
    return false;
  }
  if ((!Origin) || (!Destination)) {
    return false;
  }
  if (EdgeIndex >= Support->EdgeCount) {
    return false;
  }
  Left  = 0;
  Right = Support->VertexCount;
  while (Left + 1 < Right) {
    Middle = Left + (Right - Left) / 2;
    if (Support->VertexOffsets[Middle] <= EdgeIndex) {
      Left = Middle;
    } else {
      Right = Middle;
    }
  }
  *Origin      = Left;
  *Destination = Support->FlatVertexConnectivity[EdgeIndex];
  return true;
}

bool LUGA2_GraphSupportHasEdge(const LUGA2_GraphSupport *Support,
                               const size_t              Origin,
                               const size_t              Destination) {
  size_t EdgeIndex;

  return LUGA2_GraphSupportGetEdgeIndex(Support, Origin, Destination,
                                        &EdgeIndex);
}
