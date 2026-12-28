#include "src/Core/Core.h"
#include "src/GRTP/GraphUtilities.h"
#include "test/CoreSupport/CoreSupport.h"
#include "test/TSD/TSD.h"

CONTEXT_FN(StructuralSetup) {
  (void)ContextData;
  LUGA2_Core_Malloc = FallibleMalloc;
  ResetFallibleMalloc();
  LUGA2_Core_Realloc = FallibleRealloc;
  ResetFallibleRealloc();
  LUGA2_Core_AddOverflow = FallibleAddOverflow;
  ResetFallibleAddOverflow();
  LUGA2_Core_MulOverflow = FallibleMulOverflow;
  ResetFallibleMulOverflow();
}
CONTEXT_FN(StructuralTeardown) {
  (void)ContextData;
  RESET_FN(LUGA2_Core_Malloc);
  RESET_FN(LUGA2_Core_Realloc);
  RESET_FN(LUGA2_Core_AddOverflow);
  RESET_FN(LUGA2_Core_MulOverflow);
}
CONTEXT(StructuralCtx,
        StructuralSetup,
        StructuralTeardown,
        (size_t)0);

TEST(FreeGraphSupportBuilder_BadInput) { LUGA2_FreeGraphSupportBuilder(NULL); }

TEST(FreeGraphSupportBuilder_Nominal) {
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(NewGraphSupportBuilder_BadInput) {
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(0);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       NewGraphSupportBuilder_MallocFail1) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  SetFallibleMalloc(1);
  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       NewGraphSupportBuilder_MallocFail2) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  SetFallibleMalloc(2);
  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       NewGraphSupportBuilder_MallocFail3) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  SetFallibleMalloc(3);
  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(!Builder);
}

TEST(GraphSupportBuilderAddEdge_BadInput) {
  LUGA2_GraphSupportBuilder *Builder = NULL;

  ASSERT(!LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(Builder);

  ASSERT(!LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT(!LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       GraphSupportBuilderAddEdge_ReallocFail) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(Builder);

  SetFallibleRealloc(1);
  ASSERT(!LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GraphSupportBuilderRemoveEdge_BadInput) {
  LUGA2_GraphSupportBuilder *Builder = NULL;

  ASSERT(!LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 0));

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(Builder);

  ASSERT(!LUGA2_GraphSupportBuilderRemoveEdge(Builder, 1, 0));
  ASSERT(!LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 1));

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       GraphSupportBuilderRemoveEdge_ReallocFail) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));

  SetFallibleRealloc(1);
  ASSERT(!LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 0));

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GraphSupportBuilderGetVertexCount_BadInput) {
  ASSERT(LUGA2_GraphSupportBuilderGetVertexCount(NULL) == 0);
}

TEST(GraphSupportBuilderGetEdgeCount_BadInput) {
  ASSERT(LUGA2_GraphSupportBuilderGetEdgeCount(NULL) == 0);
}

TEST(GraphSupportBuilderGetNeighborCount_BadInput) {
  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(NULL, 0) == 0);
}

TEST(GraphSupportBuilderGetNeighbors_BadInput) {
  ASSERT(!LUGA2_GraphSupportBuilderGetNeighbors(NULL, 0));
}

TEST(GraphSupportBuilderHasEdge_BadInput) {
  LUGA2_GraphSupportBuilder *Builder = NULL;

  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 0));

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(Builder);

  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 1, 0));
  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 1));

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GraphSupportBuilderGetNeighborCount_OutOfRange) {
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(Builder);

  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(Builder, 1) == 0);
  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(Builder, 100) == 0);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GraphSupportBuilderGetNeighbors_OutOfRange) {
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(Builder);

  ASSERT(!LUGA2_GraphSupportBuilderGetNeighbors(Builder, 1));
  ASSERT(!LUGA2_GraphSupportBuilderGetNeighbors(Builder, 100));

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST(GraphSupportBuilderHasEdge_OutOfRange) {
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(Builder);

  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 1, 0));
  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 1));
  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 100, 0));
  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 100));

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       NewGraphSupportBuilder_MulOverflowFail1) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  SetFallibleMulOverflow(1);
  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       NewGraphSupportBuilder_MulOverflowFail2) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  SetFallibleMulOverflow(2);
  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       GraphSupportBuilderAddEdge_AddOverflowFail) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(Builder);

  SetFallibleAddOverflow(1);
  ASSERT(!LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT(LUGA2_GraphSupportBuilderGetEdgeCount(Builder) == 0);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       GraphSupportBuilderAddEdge_MulOverflowFail) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(Builder);

  SetFallibleMulOverflow(1);
  ASSERT(!LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT(LUGA2_GraphSupportBuilderGetEdgeCount(Builder) == 0);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       GraphSupportBuilderAddEdge_ReallocFailPreservesState) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT(Builder);

  SetFallibleRealloc(1);
  ASSERT(!LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));

  ASSERT(LUGA2_GraphSupportBuilderGetEdgeCount(Builder) == 0);
  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(Builder, 0) == 0);
  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 0));

  ASSERT(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT(LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 0));

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       GraphSupportBuilderRemoveEdge_ReallocFailPreservesState) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));

  SetFallibleRealloc(1);
  ASSERT(!LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 0));

  ASSERT(LUGA2_GraphSupportBuilderGetEdgeCount(Builder) == 2);
  ASSERT(LUGA2_GraphSupportBuilderGetNeighborCount(Builder, 0) == 2);
  ASSERT(LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 0));
  ASSERT(LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 1));

  ASSERT(LUGA2_GraphSupportBuilderRemoveEdge(Builder, 0, 0));
  ASSERT(!LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 0));
  ASSERT(LUGA2_GraphSupportBuilderHasEdge(Builder, 0, 1));

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST_F(StructuralCtx,
       GraphSupportBuilderGetEdgeCount_AddOverflowFail) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 1));

  SetFallibleAddOverflow(1);
  ASSERT(LUGA2_GraphSupportBuilderGetEdgeCount(Builder) == 0);

  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT(!Builder);
}

TEST_SUITE(GraphSupportBuilderContractSuite,
           FreeGraphSupportBuilder_BadInput,
           FreeGraphSupportBuilder_Nominal,
           NewGraphSupportBuilder_BadInput,
           GraphSupportBuilderAddEdge_BadInput,
           GraphSupportBuilderRemoveEdge_BadInput,
           GraphSupportBuilderGetVertexCount_BadInput,
           GraphSupportBuilderGetEdgeCount_BadInput,
           GraphSupportBuilderGetNeighborCount_BadInput,
           GraphSupportBuilderGetNeighbors_BadInput,
           GraphSupportBuilderHasEdge_BadInput,
           GraphSupportBuilderGetNeighborCount_OutOfRange,
           GraphSupportBuilderGetNeighbors_OutOfRange,
           GraphSupportBuilderHasEdge_OutOfRange);

TEST_SUITE(GraphSupportBuilderAllocationSuite,
           NewGraphSupportBuilder_MallocFail1,
           NewGraphSupportBuilder_MallocFail2,
           NewGraphSupportBuilder_MallocFail3,
           NewGraphSupportBuilder_MulOverflowFail1,
           NewGraphSupportBuilder_MulOverflowFail2,
           GraphSupportBuilderAddEdge_ReallocFail,
           GraphSupportBuilderRemoveEdge_ReallocFail,
           GraphSupportBuilderAddEdge_AddOverflowFail,
           GraphSupportBuilderAddEdge_MulOverflowFail,
           GraphSupportBuilderAddEdge_ReallocFailPreservesState,
           GraphSupportBuilderRemoveEdge_ReallocFailPreservesState,
           GraphSupportBuilderGetEdgeCount_AddOverflowFail);

TEST(FreeGraphSupport_BadInput) { LUGA2_FreeGraphSupport(NULL); }

TEST(FreeGraphSupport_Nominal) {
  LUGA2_GraphSupportBuilder *Builder = NULL;
  LUGA2_GraphSupport        *Support = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(NewGraphSupport_BadInput) {
  LUGA2_GraphSupport *Support = NULL;

  Support = LUGA2_NewGraphSupport(NULL);
  ASSERT(!Support);
}

TEST(NewGraphSupportTranspose_BadInput) {
  LUGA2_GraphSupport *Transpose = NULL;

  Transpose = LUGA2_NewGraphSupportTranspose(NULL);
  ASSERT(!Transpose);
}

TEST_F(StructuralCtx,
       NewGraphSupport_MallocFail1) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;
  LUGA2_GraphSupport        *Support = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  SetFallibleMalloc(1);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT(!Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);
}

TEST_F(StructuralCtx,
       NewGraphSupport_MallocFail2) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;
  LUGA2_GraphSupport        *Support = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  SetFallibleMalloc(2);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT(!Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);
}

TEST_F(StructuralCtx,
       NewGraphSupport_MallocFail3) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;
  LUGA2_GraphSupport        *Support = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  ASSERT_X(Builder);
  SetFallibleMalloc(3);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT(!Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);
}

TEST(GraphSupportGetVertexCount_BadInput) {
  ASSERT(LUGA2_GraphSupportGetVertexCount(NULL) == 0);
}

TEST(GraphSupportGetEdgeCount_BadInput) {
  ASSERT(LUGA2_GraphSupportGetEdgeCount(NULL) == 0);
}

TEST(GraphSupportGetNeighborCount_BadInput) {
  ASSERT(LUGA2_GraphSupportGetNeighborCount(NULL, 0) == 0);
}

TEST(GraphSupportGetNeighbors_BadInput) {
  ASSERT(!LUGA2_GraphSupportGetNeighbors(NULL, 0));
}

TEST(GraphSupportGetEdgeIndex_BadInput) {
  size_t                     EdgeIndex;
  LUGA2_GraphSupportBuilder *Builder = NULL;
  LUGA2_GraphSupport        *Support = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);
  ASSERT(!LUGA2_GraphSupportGetEdgeIndex(NULL, 0, 0, &EdgeIndex));
  ASSERT(!LUGA2_GraphSupportGetEdgeIndex(Support, 0, 0, NULL));
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GraphSupportGetEdgeVertices_BadInput) {
  size_t                     Origin, Destination;
  LUGA2_GraphSupportBuilder *Builder = NULL;
  LUGA2_GraphSupport        *Support = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);
  ASSERT(!LUGA2_GraphSupportGetEdgeVertices(NULL, 0, &Origin, &Destination));
  ASSERT(!LUGA2_GraphSupportGetEdgeVertices(Support, 0, NULL, &Destination));
  ASSERT(!LUGA2_GraphSupportGetEdgeVertices(Support, 0, &Origin, NULL));
  LUGA2_FreeGraphSupport(&Support);
  ASSERT(!Support);
}

TEST(GraphSupportHasEdge_BadInput) {
  ASSERT(!LUGA2_GraphSupportHasEdge(NULL, 0, 0));
}

TEST_F(StructuralCtx,
       NewGraphSupport_AddOverflowFail1) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;
  LUGA2_GraphSupport        *Support = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  SetFallibleAddOverflow(1);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT(!Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);
}

TEST_F(StructuralCtx,
       NewGraphSupport_MulOverflowFail1) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;
  LUGA2_GraphSupport        *Support = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  SetFallibleMulOverflow(1);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT(!Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);
}

TEST_F(StructuralCtx,
       NewGraphSupport_AddOverflowFail2) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;
  LUGA2_GraphSupport        *Support = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  SetFallibleAddOverflow(2);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT(!Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);
}

TEST_F(StructuralCtx,
       NewGraphSupport_MulOverflowFail2) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder = NULL;
  LUGA2_GraphSupport        *Support = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 0));
  SetFallibleMulOverflow(2);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT(!Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);
}

TEST_F(StructuralCtx,
       NewGraphSupportTranspose_MallocFail1) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  SetFallibleMalloc(1);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT(!Transpose);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_F(StructuralCtx,
       NewGraphSupportTranspose_MallocFail2) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  SetFallibleMalloc(2);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT(!Transpose);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_F(StructuralCtx,
       NewGraphSupportTranspose_MallocFail3) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  SetFallibleMalloc(3);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT(!Transpose);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_F(StructuralCtx,
       NewGraphSupportTranspose_MallocFail4) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  SetFallibleMalloc(4);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT(!Transpose);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_F(StructuralCtx,
       NewGraphSupportTranspose_AddOverflowFail1) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  SetFallibleAddOverflow(1);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT(!Transpose);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_F(StructuralCtx,
       NewGraphSupportTranspose_AddOverflowFail2) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  SetFallibleAddOverflow(2);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT(!Transpose);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_F(StructuralCtx,
       NewGraphSupportTranspose_AddOverflowFail3) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  // The third addition is the first step of the prefix sum: the count of the
  // single edge is added to the offset of vertex 0.
  SetFallibleAddOverflow(3);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT(!Transpose);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_F(StructuralCtx,
       NewGraphSupportTranspose_MulOverflowFail1) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  SetFallibleMulOverflow(1);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT(!Transpose);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_F(StructuralCtx,
       NewGraphSupportTranspose_MulOverflowFail2) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  SetFallibleMulOverflow(2);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT(!Transpose);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_F(StructuralCtx,
       NewGraphSupportTranspose_MulOverflowFail3) {
  (void)ContextData;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  SetFallibleMulOverflow(3);
  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT(!Transpose);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_SUITE(GraphSupportContractSuite,
           FreeGraphSupport_BadInput,
           FreeGraphSupport_Nominal,
           NewGraphSupport_BadInput,
           NewGraphSupportTranspose_BadInput,
           GraphSupportGetVertexCount_BadInput,
           GraphSupportGetEdgeCount_BadInput,
           GraphSupportGetNeighborCount_BadInput,
           GraphSupportGetNeighbors_BadInput,
           GraphSupportGetEdgeIndex_BadInput,
           GraphSupportGetEdgeVertices_BadInput,
           GraphSupportHasEdge_BadInput);

TEST_SUITE(GraphSupportAllocationSuite,
           NewGraphSupport_MallocFail1,
           NewGraphSupport_MallocFail2,
           NewGraphSupport_MallocFail3,
           NewGraphSupport_AddOverflowFail1,
           NewGraphSupport_MulOverflowFail1,
           NewGraphSupport_AddOverflowFail2,
           NewGraphSupport_MulOverflowFail2,
           NewGraphSupportTranspose_MallocFail1,
           NewGraphSupportTranspose_MallocFail2,
           NewGraphSupportTranspose_MallocFail3,
           NewGraphSupportTranspose_MallocFail4,
           NewGraphSupportTranspose_AddOverflowFail1,
           NewGraphSupportTranspose_AddOverflowFail2,
           NewGraphSupportTranspose_AddOverflowFail3,
           NewGraphSupportTranspose_MulOverflowFail1,
           NewGraphSupportTranspose_MulOverflowFail2,
           NewGraphSupportTranspose_MulOverflowFail3);
