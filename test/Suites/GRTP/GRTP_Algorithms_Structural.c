#include "src/Core/Core.h"
#include "src/GRTP/GraphUtilities.h"
#include "test/CoreSupport/CoreSupport.h"
#include "test/TSD/TSD.h"
#include <float.h>
#include <math.h>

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

TEST(FreeGraphWorkspace_BadInput) { LUGA2_FreeGraphWorkspace(NULL); }

TEST(FreeGraphWorkspace_Nominal) {
  LUGA2_GraphWorkspace *Workspace = NULL;

  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(Workspace);
  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT(!Workspace);
}

TEST(NewGraphWorkspace_BadInput) {
  LUGA2_GraphWorkspace *Workspace = NULL;

  Workspace = LUGA2_NewGraphWorkspace(0);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_MallocFail1) {
  (void)ContextData;
  LUGA2_GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(1);
  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_MallocFail2) {
  (void)ContextData;
  LUGA2_GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(4);
  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_MallocFail3) {
  (void)ContextData;
  LUGA2_GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(6);
  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_MallocFail4) {
  (void)ContextData;
  LUGA2_GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(7);
  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_HeapInstanceMallocFail) {
  (void)ContextData;
  LUGA2_GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(2);
  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_HeapArrayMallocFail) {
  (void)ContextData;
  LUGA2_GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(3);
  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_HeapPriorityMallocFail) {
  (void)ContextData;
  LUGA2_GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(5);
  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_DistanceMulOverflowFail) {
  (void)ContextData;
  LUGA2_GraphWorkspace *Workspace = NULL;

  SetFallibleMulOverflow(3);
  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_ParentMulOverflowFail) {
  (void)ContextData;
  LUGA2_GraphWorkspace *Workspace = NULL;

  SetFallibleMulOverflow(4);
  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST(GraphWorkspaceGetDistance_BadInput) {
  ASSERT(!LUGA2_GraphWorkspaceGetDistance(NULL));
}

TEST(GraphWorkspaceGetParent_BadInput) {
  ASSERT(!LUGA2_GraphWorkspaceGetParent(NULL));
}

TEST(GraphDijkstra_BadInput) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  size_t                     SourceCount[1];

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT_X(Builder);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(Workspace);

  ASSERT(!LUGA2_GraphDijkstra(NULL, Support, 1, SourceCount, NULL, NULL));
  ASSERT(!LUGA2_GraphDijkstra(Workspace, NULL, 1, SourceCount, NULL, NULL));
  ASSERT(!LUGA2_GraphDijkstra(Workspace, Support, 0, SourceCount, NULL, NULL));
  ASSERT(!LUGA2_GraphDijkstra(Workspace, Support, 1, NULL, NULL, NULL));

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT(!Workspace);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphBidirectionalDijkstra_BadInput) {
  LUGA2_GraphWorkspace      *WorkspaceA = NULL;
  LUGA2_GraphWorkspace      *WorkspaceB = NULL;
  LUGA2_GraphSupport        *SupportA   = NULL;
  LUGA2_GraphSupport        *SupportB   = NULL;
  LUGA2_GraphSupportBuilder *BuilderA   = NULL;
  LUGA2_GraphSupportBuilder *BuilderB   = NULL;

  BuilderA = LUGA2_NewGraphSupportBuilder(1);
  ASSERT_X(BuilderA);
  SupportA = LUGA2_NewGraphSupport(BuilderA);
  ASSERT_X(SupportA);
  LUGA2_FreeGraphSupportBuilder(&BuilderA);
  ASSERT_X(!BuilderA);
  WorkspaceA = LUGA2_NewGraphWorkspace(1);
  ASSERT(WorkspaceA);

  ASSERT(!LUGA2_GraphBidirectionalDijkstra(NULL, SupportA, WorkspaceA, SupportA,
                                           0, 0, NULL, NULL, NULL, NULL, NULL));
  ASSERT(!LUGA2_GraphBidirectionalDijkstra(WorkspaceA, NULL, WorkspaceA,
                                           SupportA, 0, 0, NULL, NULL, NULL,
                                           NULL, NULL));
  ASSERT(!LUGA2_GraphBidirectionalDijkstra(WorkspaceA, SupportA, NULL, SupportA,
                                           0, 0, NULL, NULL, NULL, NULL, NULL));
  ASSERT(!LUGA2_GraphBidirectionalDijkstra(WorkspaceA, SupportA, WorkspaceA,
                                           NULL, 0, 0, NULL, NULL, NULL, NULL,
                                           NULL));
  ASSERT(!LUGA2_GraphBidirectionalDijkstra(WorkspaceA, SupportA, WorkspaceA,
                                           SupportA, 0, 0, NULL, NULL, NULL,
                                           NULL, NULL));

  BuilderB = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(BuilderB);

  SupportB = LUGA2_NewGraphSupport(BuilderB);
  ASSERT_X(SupportB);
  LUGA2_FreeGraphSupportBuilder(&BuilderB);
  ASSERT_X(!BuilderB);
  WorkspaceB = LUGA2_NewGraphWorkspace(2);
  ASSERT(WorkspaceB);

  ASSERT(!LUGA2_GraphBidirectionalDijkstra(WorkspaceA, SupportA, WorkspaceB,
                                           SupportB, 0, 0, NULL, NULL, NULL,
                                           NULL, NULL));

  LUGA2_FreeGraphWorkspace(&WorkspaceB);
  ASSERT(!WorkspaceB);
  LUGA2_FreeGraphSupport(&SupportB);
  ASSERT_X(!SupportB);
  BuilderB = LUGA2_NewGraphSupportBuilder(1);
  ASSERT_X(BuilderB);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(BuilderB, 0, 0));
  SupportB = LUGA2_NewGraphSupport(BuilderB);
  ASSERT_X(SupportB);
  LUGA2_FreeGraphSupportBuilder(&BuilderB);
  ASSERT_X(!BuilderB);
  WorkspaceB = LUGA2_NewGraphWorkspace(1);
  ASSERT(WorkspaceB);

  ASSERT(!LUGA2_GraphBidirectionalDijkstra(WorkspaceA, SupportA, WorkspaceB,
                                           SupportB, 0, 0, NULL, NULL, NULL,
                                           NULL, NULL));

  LUGA2_FreeGraphWorkspace(&WorkspaceA);
  ASSERT(!WorkspaceA);
  LUGA2_FreeGraphWorkspace(&WorkspaceB);
  ASSERT(!WorkspaceB);

  LUGA2_FreeGraphSupport(&SupportA);
  ASSERT_X(!SupportA);
  LUGA2_FreeGraphSupport(&SupportB);
  ASSERT_X(!SupportB);
}

TEST(GraphBellmanFord_BadInput) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  size_t                     SourceCount[1];

  Builder = LUGA2_NewGraphSupportBuilder(1);
  ASSERT_X(Builder);
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT(Workspace);

  ASSERT(
      !LUGA2_GraphBellmanFord(NULL, Support, 1, SourceCount, NULL, NULL, NULL));
  ASSERT(!LUGA2_GraphBellmanFord(Workspace, NULL, 1, SourceCount, NULL, NULL,
                                 NULL));
  ASSERT(!LUGA2_GraphBellmanFord(Workspace, Support, 0, SourceCount, NULL, NULL,
                                 NULL));
  ASSERT(
      !LUGA2_GraphBellmanFord(Workspace, Support, 1, NULL, NULL, NULL, NULL));

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT(!Workspace);

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphDijkstra_RejectedSourceLeavesWorkspace) {
  LUGA2_GraphWorkspace      *Workspace        = NULL;
  LUGA2_GraphSupport        *Support          = NULL;
  LUGA2_GraphSupportBuilder *Builder          = NULL;
  size_t                     ValidSource[1]   = {0};
  size_t                     InvalidSource[1] = {2};
  const double              *Distance         = NULL;
  const size_t              *Parent           = NULL;

  // Two vertices, one edge: a valid run fills the workspace with 0 and 1.
  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = LUGA2_NewGraphWorkspace(2);
  ASSERT_X(Workspace);
  ASSERT_X(LUGA2_GraphDijkstra(Workspace, Support, 1, ValidSource, NULL, NULL));

  // A source outside the graph is rejected before the workspace is touched.
  ASSERT(
      !LUGA2_GraphDijkstra(Workspace, Support, 1, InvalidSource, NULL, NULL));

  Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace);
  ASSERT_X(Distance);
  ASSERT(Distance[0] == 0.0);
  ASSERT(Distance[1] == 1.0);
  Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace);
  ASSERT_X(Parent);
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 0);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphBellmanFord_RejectedSourceLeavesWorkspace) {
  LUGA2_GraphWorkspace      *Workspace        = NULL;
  LUGA2_GraphSupport        *Support          = NULL;
  LUGA2_GraphSupportBuilder *Builder          = NULL;
  size_t                     ValidSource[1]   = {0};
  size_t                     InvalidSource[1] = {2};
  const double              *Distance         = NULL;
  const size_t              *Parent           = NULL;

  // Two vertices, one edge: a valid run fills the workspace with 0 and 1.
  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = LUGA2_NewGraphWorkspace(2);
  ASSERT_X(Workspace);
  ASSERT_X(LUGA2_GraphBellmanFord(Workspace, Support, 1, ValidSource, NULL,
                                  NULL, NULL));

  // A source outside the graph is rejected before the workspace is touched.
  ASSERT(!LUGA2_GraphBellmanFord(Workspace, Support, 1, InvalidSource, NULL,
                                 NULL, NULL));

  Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace);
  ASSERT_X(Distance);
  ASSERT(Distance[0] == 0.0);
  ASSERT(Distance[1] == 1.0);
  Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace);
  ASSERT_X(Parent);
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 0);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphDijkstra_WorkspaceTooSmall) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  size_t                     Source[1] = {0};
  const double              *Distance  = NULL;

  // Two vertices, one edge: the first workspace holds a single vertex.
  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT_X(Workspace);
  ASSERT(!LUGA2_GraphDijkstra(Workspace, Support, 1, Source, NULL, NULL));

  // The same call with a workspace that covers the support succeeds.
  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  Workspace = LUGA2_NewGraphWorkspace(2);
  ASSERT_X(Workspace);
  ASSERT(LUGA2_GraphDijkstra(Workspace, Support, 1, Source, NULL, NULL));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(fabs(Distance[1] - (double)1.0) < 10 * DBL_EPSILON);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphBellmanFord_WorkspaceTooSmall) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  size_t                     Source[1] = {0};
  bool                       NegativeCycles;
  const double              *Distance = NULL;

  // Two vertices, one edge: the first workspace holds a single vertex.
  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = LUGA2_NewGraphWorkspace(1);
  ASSERT_X(Workspace);
  ASSERT(!LUGA2_GraphBellmanFord(Workspace, Support, 1, Source, NULL, NULL,
                                 &NegativeCycles));

  // The same call with a workspace that covers the support succeeds.
  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  Workspace = LUGA2_NewGraphWorkspace(2);
  ASSERT_X(Workspace);
  ASSERT(LUGA2_GraphBellmanFord(Workspace, Support, 1, Source, NULL, NULL,
                                &NegativeCycles));
  ASSERT(!NegativeCycles);
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(fabs(Distance[1] - (double)1.0) < 10 * DBL_EPSILON);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphBidirectionalDijkstra_WorkspaceTooSmall) {
  LUGA2_GraphWorkspace      *Forward          = NULL;
  LUGA2_GraphWorkspace      *Backward         = NULL;
  LUGA2_GraphWorkspace      *Small            = NULL;
  LUGA2_GraphSupport        *Support          = NULL;
  LUGA2_GraphSupportBuilder *Builder          = NULL;
  double                     ShortestDistance = -1.0;

  // Two vertices, one edge: Small holds a single vertex.
  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Forward = LUGA2_NewGraphWorkspace(2);
  ASSERT_X(Forward);
  Backward = LUGA2_NewGraphWorkspace(2);
  ASSERT_X(Backward);
  Small = LUGA2_NewGraphWorkspace(1);
  ASSERT_X(Small);

  // Each side is checked against the support it is handed.
  ASSERT(!LUGA2_GraphBidirectionalDijkstra(Small, Support, Backward, Support, 0,
                                           1, NULL, NULL, NULL, NULL, NULL));
  ASSERT(!LUGA2_GraphBidirectionalDijkstra(Forward, Support, Small, Support, 0,
                                           1, NULL, NULL, NULL, NULL, NULL));

  // Two workspaces that cover the support agree on the answer.
  ASSERT(LUGA2_GraphBidirectionalDijkstra(Forward, Support, Backward, Support,
                                          0, 1, NULL, NULL, NULL, NULL,
                                          &ShortestDistance));
  ASSERT(fabs(ShortestDistance - (double)1.0) < 10 * DBL_EPSILON);

  LUGA2_FreeGraphWorkspace(&Small);
  ASSERT_X(!Small);
  LUGA2_FreeGraphWorkspace(&Backward);
  ASSERT_X(!Backward);
  LUGA2_FreeGraphWorkspace(&Forward);
  ASSERT_X(!Forward);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_SUITE(GraphWorkspaceContractSuite,
           FreeGraphWorkspace_BadInput,
           FreeGraphWorkspace_Nominal,
           NewGraphWorkspace_BadInput,
           GraphWorkspaceGetDistance_BadInput,
           GraphWorkspaceGetParent_BadInput,
           GraphDijkstra_BadInput,
           GraphDijkstra_RejectedSourceLeavesWorkspace,
           GraphDijkstra_WorkspaceTooSmall,
           GraphBidirectionalDijkstra_BadInput,
           GraphBidirectionalDijkstra_WorkspaceTooSmall,
           GraphBellmanFord_BadInput,
           GraphBellmanFord_RejectedSourceLeavesWorkspace,
           GraphBellmanFord_WorkspaceTooSmall);

TEST_SUITE(GraphWorkspaceAllocationSuite,
           NewGraphWorkspace_MallocFail1,
           NewGraphWorkspace_MallocFail2,
           NewGraphWorkspace_MallocFail3,
           NewGraphWorkspace_MallocFail4,
           NewGraphWorkspace_HeapInstanceMallocFail,
           NewGraphWorkspace_HeapArrayMallocFail,
           NewGraphWorkspace_HeapPriorityMallocFail,
           NewGraphWorkspace_DistanceMulOverflowFail,
           NewGraphWorkspace_ParentMulOverflowFail);
