#include "src/GRTP/GraphUtilities.h"
#include "test/TSD/TSD.h"

typedef struct {
  size_t   VertexCount;
  size_t  *VertexEdgeCount; // VertexEdgeCount[i] = N_i. Number of connections
                            // from vertex #i = [0, VertexCount - 1].
  size_t **VertexConnectivity; // VertexConnectivity[i][j] = V_ij. The vertex
                               // that vertex #i connects to with connection
                               // label #j = [0, N_i - 1].
} GraphSupportBuilderClone;

TEST(GRTPSupportBuilder_New) {
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);
  GraphSupportBuilderClone *Clone = (GraphSupportBuilderClone *)Builder;

  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 0);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] == NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GRTPSupportBuilder_AddEdge1) {
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);
  GraphSupportBuilderClone *Clone = (GraphSupportBuilderClone *)Builder;

  ASSERT(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 1);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] != NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);
  ASSERT(Clone->VertexConnectivity[0][0] == 1);

  ASSERT(!LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 1);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] != NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);
  ASSERT(Clone->VertexConnectivity[0][0] == 1);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GRTPSupportBuilder_AddEdge2) {
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);
  GraphSupportBuilderClone *Clone = (GraphSupportBuilderClone *)Builder;

  ASSERT(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 1);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] != NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);
  ASSERT(Clone->VertexConnectivity[0][0] == 1);

  ASSERT(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 2);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] != NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);
  ASSERT(Clone->VertexConnectivity[0][0] == 1);
  ASSERT(Clone->VertexConnectivity[0][1] == 0);

  ASSERT(!LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 2);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] != NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);
  ASSERT(Clone->VertexConnectivity[0][0] == 1);
  ASSERT(Clone->VertexConnectivity[0][1] == 0);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GRTPSupportBuilder_RemoveEdge1) {
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);
  GraphSupportBuilderClone *Clone = (GraphSupportBuilderClone *)Builder;

  ASSERT(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 1);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] != NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);
  ASSERT(Clone->VertexConnectivity[0][0] == 1);

  ASSERT(LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 1));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 0);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] == NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);

  ASSERT(!LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 1));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 0);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] == NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GRTPSupportBuilder_RemoveEdge2) {
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);
  GraphSupportBuilderClone *Clone = (GraphSupportBuilderClone *)Builder;

  ASSERT(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 1);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] != NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);
  ASSERT(Clone->VertexConnectivity[0][0] == 1);

  ASSERT(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 2);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] != NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);
  ASSERT(Clone->VertexConnectivity[0][0] == 1);
  ASSERT(Clone->VertexConnectivity[0][1] == 0);

  ASSERT(LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 0));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 1);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] != NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);
  ASSERT(Clone->VertexConnectivity[0][0] == 1);

  ASSERT(!LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 0));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 1);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] != NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);
  ASSERT(Clone->VertexConnectivity[0][0] == 1);

  ASSERT(LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 1));
  ASSERT(Clone->VertexCount == 2);
  ASSERT(Clone->VertexEdgeCount[0] == 0);
  ASSERT(Clone->VertexEdgeCount[1] == 0);
  ASSERT(Clone->VertexConnectivity[0] == NULL);
  ASSERT(Clone->VertexConnectivity[1] == NULL);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GRTPSupportBuilder_GetVertexCount) {
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT(Builder);

  ASSERT(LUGA2_GraphSupportBuilderGetVertexCount(Builder) == 3);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GRTPSupportBuilder_GetEdgeCount) {
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);

  ASSERT(LUGA2_GraphSupportBuilderGetEdgeCount(Builder) == 0);

  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT(LUGA2_GraphSupportBuilderGetEdgeCount(Builder) == 1);

  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT(LUGA2_GraphSupportBuilderGetEdgeCount(Builder) == 2);

  ASSERT_X(LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 1));
  ASSERT(LUGA2_GraphSupportBuilderGetEdgeCount(Builder) == 1);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GRTPSupportBuilder_GetNeighborCount) {
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);

  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(Builder, 0) == 0);
  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(Builder, 1) == 0);

  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(Builder, 0) == 1);
  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(Builder, 1) == 0);

  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(Builder, 0) == 2);
  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(Builder, 1) == 0);
  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(Builder, 2) == 0);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GRTPSupportBuilder_GetNeighbors) {
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);
  const size_t *Neighbors = NULL;

  Neighbors = (const size_t *)LUGA2_GraphSupportBuilderGetNeighbors(Builder, 0);
  ASSERT(!Neighbors);

  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Neighbors = (const size_t *)LUGA2_GraphSupportBuilderGetNeighbors(Builder, 0);
  ASSERT(Neighbors);
  ASSERT(Neighbors[0] == 1);

  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  Neighbors = (const size_t *)LUGA2_GraphSupportBuilderGetNeighbors(Builder, 0);
  ASSERT(Neighbors);
  ASSERT(Neighbors[0] == 1);
  ASSERT(Neighbors[1] == 0);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GRTPSupportBuilder_HasEdge) {
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);

  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 1));
  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 1, 0));

  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT(LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 1));
  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 1, 0));

  ASSERT_X(LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 1));
  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 1));

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST_SUITE(GRTPSupportBuilderSuite,
           GRTPSupportBuilder_New,
           GRTPSupportBuilder_AddEdge1,
           GRTPSupportBuilder_AddEdge2,
           GRTPSupportBuilder_RemoveEdge1,
           GRTPSupportBuilder_RemoveEdge2,
           GRTPSupportBuilder_GetVertexCount,
           GRTPSupportBuilder_GetEdgeCount,
           GRTPSupportBuilder_GetNeighborCount,
           GRTPSupportBuilder_GetNeighbors,
           GRTPSupportBuilder_HasEdge);

typedef struct {
  size_t  VertexCount;
  size_t  EdgeCount;
  size_t *VertexOffsets;
  size_t *FlatVertexConnectivity;
} GraphSupportClone;

TEST(GRTPSupport_New) {
  LUGA2_GraphSupport        *Support = NULL;
  GraphSupportClone         *Clone   = NULL;
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));
  // Notice: next edges added unsorted.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT(Support);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Clone = (GraphSupportClone *)Support;
  ASSERT(Clone->VertexCount == 3);
  ASSERT(Clone->EdgeCount == 5);
  ASSERT(Clone->VertexOffsets[0] == 0);
  ASSERT(Clone->VertexOffsets[1] == 2);
  ASSERT(Clone->VertexOffsets[2] == 3);
  ASSERT(Clone->FlatVertexConnectivity[0] == 0);
  ASSERT(Clone->FlatVertexConnectivity[1] == 1);
  ASSERT(Clone->FlatVertexConnectivity[2] == 2);
  // Notice: next edges are sorted.
  ASSERT(Clone->FlatVertexConnectivity[3] == 0);
  ASSERT(Clone->FlatVertexConnectivity[4] == 1);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

static void CreateExampleGraph(LUGA2_GraphSupport **SupportReference) {
  ASSERT_X(SupportReference);
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 1));
  (*SupportReference) = LUGA2_NewGraphSupport(Builder);
  ASSERT_X((*SupportReference));
  LUGA2_FreeGraphSupportBuilder(&Builder);
}

TEST(GRTPSupport_GetVertexCount) {
  LUGA2_GraphSupport *Support = NULL;

  CreateExampleGraph(&Support);
  ASSERT(LUGA2_GraphSupportGetVertexCount(Support) == 3);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_GetEdgeCount) {
  LUGA2_GraphSupport *Support = NULL;

  CreateExampleGraph(&Support);
  ASSERT(LUGA2_GraphSupportGetEdgeCount(Support) == 5);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_GetNeighborCount) {
  LUGA2_GraphSupport *Support = NULL;

  CreateExampleGraph(&Support);
  ASSERT(LUGA2_GraphSupportGetNeighborCount(Support, 0) == 2);
  ASSERT(LUGA2_GraphSupportGetNeighborCount(Support, 1) == 1);
  ASSERT(LUGA2_GraphSupportGetNeighborCount(Support, 2) == 2);
  ASSERT(LUGA2_GraphSupportGetNeighborCount(Support, 3) == 0);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_GetNeighbors) {
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  const size_t              *Neighbors = NULL;

  CreateExampleGraph(&Support);
  Neighbors = (const size_t *)LUGA2_GraphSupportGetNeighbors(Support, 0);
  ASSERT(Neighbors[0] == 0);
  ASSERT(Neighbors[1] == 1);
  Neighbors = (const size_t *)LUGA2_GraphSupportGetNeighbors(Support, 1);
  ASSERT(Neighbors[0] == 2);
  Neighbors = (const size_t *)LUGA2_GraphSupportGetNeighbors(Support, 2);
  ASSERT(Neighbors[0] == 0);
  ASSERT(Neighbors[1] == 1);
  Neighbors = (const size_t *)LUGA2_GraphSupportGetNeighbors(Support, 3);
  ASSERT(!Neighbors);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);

  // One edge 1 -> 2 in four vertices: vertex 0 is an empty row before a
  // populated one and vertex 3 is an empty trailing row. Neither may return
  // the neighbors of another vertex or a pointer past the flat buffer.
  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);

  ASSERT(!LUGA2_GraphSupportGetNeighbors(Support, 0));
  Neighbors = LUGA2_GraphSupportGetNeighbors(Support, 1);
  ASSERT(Neighbors);
  ASSERT(Neighbors[0] == 2);
  ASSERT(!LUGA2_GraphSupportGetNeighbors(Support, 2));
  ASSERT(!LUGA2_GraphSupportGetNeighbors(Support, 3));

  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_GetEdgeIndex) {
  LUGA2_GraphSupport *Support = NULL;
  size_t              EdgeIndex;

  CreateExampleGraph(&Support);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 0, &EdgeIndex));
  ASSERT(EdgeIndex == 0);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  ASSERT(EdgeIndex == 1);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 2, &EdgeIndex));
  ASSERT(EdgeIndex == 2);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 0, &EdgeIndex));
  ASSERT(EdgeIndex == 3);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 1, &EdgeIndex));
  ASSERT(EdgeIndex == 4);
  ASSERT(!LUGA2_GraphSupportGetEdgeIndex(Support, 3, 0, &EdgeIndex));
  ASSERT(EdgeIndex == 4);
  ASSERT(!LUGA2_GraphSupportGetEdgeIndex(Support, 0, 3, &EdgeIndex));
  ASSERT(EdgeIndex == 4);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_GetEdgeVertices) {
  LUGA2_GraphSupport *Support = NULL;
  size_t              Origin, Destination;

  CreateExampleGraph(&Support);
  ASSERT(LUGA2_GraphSupportGetEdgeVertices(Support, 0, &Origin, &Destination));
  ASSERT(Origin == 0);
  ASSERT(Destination == 0);
  ASSERT(LUGA2_GraphSupportGetEdgeVertices(Support, 1, &Origin, &Destination));
  ASSERT(Origin == 0);
  ASSERT(Destination == 1);
  ASSERT(LUGA2_GraphSupportGetEdgeVertices(Support, 2, &Origin, &Destination));
  ASSERT(Origin == 1);
  ASSERT(Destination == 2);
  ASSERT(LUGA2_GraphSupportGetEdgeVertices(Support, 3, &Origin, &Destination));
  ASSERT(Origin == 2);
  ASSERT(Destination == 0);
  ASSERT(LUGA2_GraphSupportGetEdgeVertices(Support, 4, &Origin, &Destination));
  ASSERT(Origin == 2);
  ASSERT(Destination == 1);
  ASSERT(!LUGA2_GraphSupportGetEdgeVertices(Support, 5, &Origin, &Destination));
  ASSERT(Origin == 2);
  ASSERT(Destination == 1);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_HasEdge) {
  LUGA2_GraphSupport *Support = NULL;

  CreateExampleGraph(&Support);
  ASSERT(LUGA2_GraphSupportHasEdge(Support, 0, 0));
  ASSERT(LUGA2_GraphSupportHasEdge(Support, 0, 1));
  ASSERT(LUGA2_GraphSupportHasEdge(Support, 1, 2));
  ASSERT(LUGA2_GraphSupportHasEdge(Support, 2, 0));
  ASSERT(LUGA2_GraphSupportHasEdge(Support, 2, 1));
  ASSERT(!LUGA2_GraphSupportHasEdge(Support, 3, 0));
  ASSERT(!LUGA2_GraphSupportHasEdge(Support, 0, 3));
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_GetEdgeIndex_LargerGraph) {
  LUGA2_GraphSupport *Support = NULL;
  size_t              EdgeIndex;

  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 3));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);

  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 0, &EdgeIndex));
  ASSERT(EdgeIndex == 0);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  ASSERT(EdgeIndex == 1);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 2, &EdgeIndex));
  ASSERT(EdgeIndex == 2);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 0, &EdgeIndex));
  ASSERT(EdgeIndex == 3);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 1, &EdgeIndex));
  ASSERT(EdgeIndex == 4);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 2, &EdgeIndex));
  ASSERT(EdgeIndex == 5);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 3, &EdgeIndex));
  ASSERT(EdgeIndex == 6);
  ASSERT(!LUGA2_GraphSupportGetEdgeIndex(Support, 3, 0, &EdgeIndex));
  ASSERT(EdgeIndex == 6);
  ASSERT(!LUGA2_GraphSupportGetEdgeIndex(Support, 0, 3, &EdgeIndex));
  ASSERT(EdgeIndex == 6);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_NeighborSorting) {
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  const size_t              *Neighbors = NULL;
  size_t                     i;

  // Build a graph whose vertex 0 connects to every other vertex, added in
  // descending order. LUGA2_NewGraphSupport sorts each neighbor slice with
  // qsort/CompareSizeT, so the finalized slice must be strictly ascending.
  Builder = LUGA2_NewGraphSupportBuilder(7);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 6));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 5));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 4));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 3));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  ASSERT(LUGA2_GraphSupportGetNeighborCount(Support, 0) == 7);
  Neighbors = LUGA2_GraphSupportGetNeighbors(Support, 0);
  ASSERT(Neighbors);
  ASSERT(Neighbors[0] == 0);
  ASSERT(Neighbors[6] == 6);
  for (i = 1; i < 7; i++) {
    ASSERT(Neighbors[i - 1] < Neighbors[i]);
  }

  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_NoEdges) {
  LUGA2_GraphSupport        *Support = NULL;
  size_t                     EdgeIndex, Origin, Destination;
  LUGA2_GraphSupportBuilder *Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);

  ASSERT(LUGA2_GraphSupportGetVertexCount(Support) == 2);
  ASSERT(LUGA2_GraphSupportGetEdgeCount(Support) == 0);
  ASSERT(LUGA2_GraphSupportGetNeighborCount(Support, 0) == 0);
  ASSERT(LUGA2_GraphSupportGetNeighborCount(Support, 1) == 0);
  ASSERT(!LUGA2_GraphSupportGetNeighbors(Support, 0));
  ASSERT(!LUGA2_GraphSupportGetNeighbors(Support, 1));
  ASSERT(!LUGA2_GraphSupportGetEdgeIndex(Support, 0, 0, &EdgeIndex));
  ASSERT(!LUGA2_GraphSupportGetEdgeVertices(Support, 0, &Origin, &Destination));
  ASSERT(!LUGA2_GraphSupportHasEdge(Support, 0, 0));

  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_Transpose) {
  LUGA2_GraphSupport *Support   = NULL;
  LUGA2_GraphSupport *Transpose = NULL;
  GraphSupportClone  *Clone     = NULL;
  size_t              EdgeIndex;

  // The example graph: 0 -> 0, 0 -> 1, 1 -> 2, 2 -> 0, 2 -> 1.
  CreateExampleGraph(&Support);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT_X(Transpose);
  ASSERT(Transpose != Support);

  Clone = (GraphSupportClone *)Transpose;
  ASSERT(Clone->VertexCount == 3);
  ASSERT(Clone->EdgeCount == 5);
  ASSERT(Clone->VertexOffsets[0] == 0);
  ASSERT(Clone->VertexOffsets[1] == 2);
  ASSERT(Clone->VertexOffsets[2] == 4);
  ASSERT(Clone->VertexOffsets[3] == 5);
  // The transposed rows are 0 <- {0, 2}, 1 <- {0, 2}, 2 <- {1}.
  ASSERT(Clone->FlatVertexConnectivity[0] == 0);
  ASSERT(Clone->FlatVertexConnectivity[1] == 2);
  ASSERT(Clone->FlatVertexConnectivity[2] == 0);
  ASSERT(Clone->FlatVertexConnectivity[3] == 2);
  ASSERT(Clone->FlatVertexConnectivity[4] == 1);

  ASSERT(LUGA2_GraphSupportHasEdge(Transpose, 0, 0));
  ASSERT(LUGA2_GraphSupportHasEdge(Transpose, 1, 0));
  ASSERT(LUGA2_GraphSupportHasEdge(Transpose, 2, 1));
  ASSERT(LUGA2_GraphSupportHasEdge(Transpose, 0, 2));
  ASSERT(LUGA2_GraphSupportHasEdge(Transpose, 1, 2));
  ASSERT(!LUGA2_GraphSupportHasEdge(Transpose, 0, 1));
  ASSERT(!LUGA2_GraphSupportHasEdge(Transpose, 2, 0));

  // The identifiers index the transposed layout, not the original one: the edge
  // 1 -> 0 sits where 0 -> 1 sat before the transpose.
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Transpose, 1, 0, &EdgeIndex));
  ASSERT(EdgeIndex == 2);
  ASSERT(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  ASSERT(EdgeIndex == 1);

  // The two supports share nothing: freeing the source leaves the result whole.
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
  ASSERT(LUGA2_GraphSupportGetEdgeCount(Transpose) == 5);
  ASSERT(LUGA2_GraphSupportHasEdge(Transpose, 2, 1));

  LUGA2_FreeGraphSupport(&Transpose);
  ASSERT(!Transpose);
}

TEST(GRTPSupport_TransposeInvolution) {
  LUGA2_GraphSupport *Support    = NULL;
  LUGA2_GraphSupport *Transpose  = NULL;
  LUGA2_GraphSupport *Involution = NULL;
  GraphSupportClone  *Original   = NULL;
  GraphSupportClone  *RoundTrip  = NULL;
  size_t              i;

  CreateExampleGraph(&Support);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT_X(Transpose);
  Involution = LUGA2_NewGraphSupportTranspose(Transpose);
  ASSERT_X(Involution);
  ASSERT(Involution != Support);
  ASSERT(Involution != Transpose);

  // Transposing twice restores the CSR layout of the source exactly: the same
  // counts, the same offsets and the same ascending rows.
  Original  = (GraphSupportClone *)Support;
  RoundTrip = (GraphSupportClone *)Involution;
  ASSERT(RoundTrip->VertexCount == Original->VertexCount);
  ASSERT(RoundTrip->EdgeCount == Original->EdgeCount);
  for (i = 0; i <= Original->VertexCount; i++) {
    ASSERT(RoundTrip->VertexOffsets[i] == Original->VertexOffsets[i]);
  }
  for (i = 0; i < Original->EdgeCount; i++) {
    ASSERT(RoundTrip->FlatVertexConnectivity[i] ==
           Original->FlatVertexConnectivity[i]);
  }

  LUGA2_FreeGraphSupport(&Involution);
  ASSERT(!Involution);
  LUGA2_FreeGraphSupport(&Transpose);
  ASSERT(!Transpose);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_TransposeEmptyRows) {
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;
  LUGA2_GraphSupportBuilder *Builder   = LUGA2_NewGraphSupportBuilder(3);
  const size_t              *Neighbors = NULL;
  ASSERT_X(Builder);
  // Only vertex 0 receives edges, so the transposed row 0 is the crowded one
  // while the rows of vertices 1 and 2 are empty.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT_X(Transpose);

  ASSERT(LUGA2_GraphSupportGetVertexCount(Transpose) == 3);
  ASSERT(LUGA2_GraphSupportGetEdgeCount(Transpose) == 2);
  ASSERT(LUGA2_GraphSupportGetNeighborCount(Transpose, 0) == 2);
  ASSERT(LUGA2_GraphSupportGetNeighborCount(Transpose, 1) == 0);
  ASSERT(LUGA2_GraphSupportGetNeighborCount(Transpose, 2) == 0);
  Neighbors = LUGA2_GraphSupportGetNeighbors(Transpose, 0);
  ASSERT(Neighbors);
  ASSERT(Neighbors[0] == 1);
  ASSERT(Neighbors[1] == 2);
  ASSERT(LUGA2_GraphSupportHasEdge(Transpose, 0, 1));
  ASSERT(LUGA2_GraphSupportHasEdge(Transpose, 0, 2));
  ASSERT(!LUGA2_GraphSupportHasEdge(Transpose, 1, 0));
  ASSERT(!LUGA2_GraphSupportHasEdge(Transpose, 2, 0));

  LUGA2_FreeGraphSupport(&Transpose);
  ASSERT(!Transpose);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GRTPSupport_TransposeNoEdges) {
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;
  LUGA2_GraphSupportBuilder *Builder   = LUGA2_NewGraphSupportBuilder(2);
  size_t                     EdgeIndex, Origin, Destination;
  ASSERT_X(Builder);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  // An edgeless graph transposes to an edgeless graph of the same size.
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT_X(Transpose);
  ASSERT(LUGA2_GraphSupportGetVertexCount(Transpose) == 2);
  ASSERT(LUGA2_GraphSupportGetEdgeCount(Transpose) == 0);
  ASSERT(LUGA2_GraphSupportGetNeighborCount(Transpose, 0) == 0);
  ASSERT(LUGA2_GraphSupportGetNeighborCount(Transpose, 1) == 0);
  ASSERT(!LUGA2_GraphSupportGetNeighbors(Transpose, 0));
  ASSERT(!LUGA2_GraphSupportGetNeighbors(Transpose, 1));
  ASSERT(!LUGA2_GraphSupportGetEdgeIndex(Transpose, 0, 0, &EdgeIndex));
  ASSERT(
      !LUGA2_GraphSupportGetEdgeVertices(Transpose, 0, &Origin, &Destination));
  ASSERT(!LUGA2_GraphSupportHasEdge(Transpose, 0, 0));

  LUGA2_FreeGraphSupport(&Transpose);
  ASSERT(!Transpose);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST_SUITE(GRTPSupportSuite,
           GRTPSupport_New,
           GRTPSupport_GetVertexCount,
           GRTPSupport_GetEdgeCount,
           GRTPSupport_GetNeighborCount,
           GRTPSupport_GetNeighbors,
           GRTPSupport_GetEdgeIndex,
           GRTPSupport_GetEdgeVertices,
           GRTPSupport_HasEdge,
           GRTPSupport_GetEdgeIndex_LargerGraph,
           GRTPSupport_NoEdges,
           GRTPSupport_NeighborSorting,
           GRTPSupport_Transpose,
           GRTPSupport_TransposeInvolution,
           GRTPSupport_TransposeEmptyRows,
           GRTPSupport_TransposeNoEdges);
