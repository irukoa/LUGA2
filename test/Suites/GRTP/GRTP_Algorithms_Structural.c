#include "src/Core/Core.h"
#include "src/GRTP/GraphUtilities.h"
#include "test/CoreSupport/CoreSupport.h"
#include "test/TSD/TSD.h"
#include <float.h>
#include <math.h>

CONTEXT_FN(StructuralSetup) {
  (void)ContextData;
  Core_Malloc = FallibleMalloc;
  ResetFallibleMalloc();
  Core_MulOverflow = FallibleMulOverflow;
  ResetFallibleMulOverflow();
}
CONTEXT_FN(StructuralTeardown) {
  (void)ContextData;
  RESET_FN(Core_Malloc);
  RESET_FN(Core_MulOverflow);
}
CONTEXT(StructuralCtx,
        StructuralSetup,
        StructuralTeardown,
        (size_t)0);

TEST(FreeGraphWorkspace_BadInput) { FreeGraphWorkspace(NULL); }

TEST(FreeGraphWorkspace_Nominal) {
  GraphWorkspace *Workspace = NULL;

  Workspace = NewGraphWorkspace(1);
  ASSERT(Workspace);
  FreeGraphWorkspace(&Workspace);
  ASSERT(!Workspace);
}

TEST(NewGraphWorkspace_BadInput) {
  GraphWorkspace *Workspace = NULL;

  Workspace = NewGraphWorkspace(0);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_MallocFail1) {
  (void)ContextData;
  GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(1);
  Workspace = NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_MallocFail2) {
  (void)ContextData;
  GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(4);
  Workspace = NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_MallocFail3) {
  (void)ContextData;
  GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(6);
  Workspace = NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_MallocFail4) {
  (void)ContextData;
  GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(7);
  Workspace = NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_HeapInstanceMallocFail) {
  (void)ContextData;
  GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(2);
  Workspace = NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_HeapArrayMallocFail) {
  (void)ContextData;
  GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(3);
  Workspace = NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_HeapPriorityMallocFail) {
  (void)ContextData;
  GraphWorkspace *Workspace = NULL;

  SetFallibleMalloc(5);
  Workspace = NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_DistanceMulOverflowFail) {
  (void)ContextData;
  GraphWorkspace *Workspace = NULL;

  SetFallibleMulOverflow(3);
  Workspace = NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST_F(StructuralCtx,
       NewGraphWorkspace_ParentMulOverflowFail) {
  (void)ContextData;
  GraphWorkspace *Workspace = NULL;

  SetFallibleMulOverflow(4);
  Workspace = NewGraphWorkspace(1);
  ASSERT(!Workspace);
}

TEST(GraphWorkspaceGetDistance_BadInput) {
  ASSERT(!GraphWorkspaceGetDistance(NULL));
}

TEST(GraphWorkspaceGetParent_BadInput) {
  ASSERT(!GraphWorkspaceGetParent(NULL));
}

TEST(GraphDijkstra_BadInput) {
  GraphWorkspace      *Workspace = NULL;
  GraphSupport        *Support   = NULL;
  GraphSupportBuilder *Builder   = NULL;
  size_t               SourceCount[1];

  Builder = NewGraphSupportBuilder(1);
  ASSERT_X(Builder);
  Support = NewGraphSupport(Builder);
  ASSERT_X(Support);
  FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = NewGraphWorkspace(1);
  ASSERT(Workspace);

  ASSERT(!GraphDijkstra(NULL, Support, 1, SourceCount, NULL, NULL));
  ASSERT(!GraphDijkstra(Workspace, NULL, 1, SourceCount, NULL, NULL));
  ASSERT(!GraphDijkstra(Workspace, Support, 0, SourceCount, NULL, NULL));
  ASSERT(!GraphDijkstra(Workspace, Support, 1, NULL, NULL, NULL));

  FreeGraphWorkspace(&Workspace);
  ASSERT(!Workspace);

  FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphBidirectionalDijkstra_BadInput) {
  GraphWorkspace      *WorkspaceA = NULL;
  GraphWorkspace      *WorkspaceB = NULL;
  GraphSupport        *SupportA   = NULL;
  GraphSupport        *SupportB   = NULL;
  GraphSupportBuilder *BuilderA   = NULL;
  GraphSupportBuilder *BuilderB   = NULL;

  BuilderA = NewGraphSupportBuilder(1);
  ASSERT_X(BuilderA);
  SupportA = NewGraphSupport(BuilderA);
  ASSERT_X(SupportA);
  FreeGraphSupportBuilder(&BuilderA);
  ASSERT_X(!BuilderA);
  WorkspaceA = NewGraphWorkspace(1);
  ASSERT(WorkspaceA);

  ASSERT(!GraphBidirectionalDijkstra(NULL, SupportA, WorkspaceA, SupportA, 0, 0,
                                     NULL, NULL, NULL, NULL, NULL));
  ASSERT(!GraphBidirectionalDijkstra(WorkspaceA, NULL, WorkspaceA, SupportA, 0,
                                     0, NULL, NULL, NULL, NULL, NULL));
  ASSERT(!GraphBidirectionalDijkstra(WorkspaceA, SupportA, NULL, SupportA, 0, 0,
                                     NULL, NULL, NULL, NULL, NULL));
  ASSERT(!GraphBidirectionalDijkstra(WorkspaceA, SupportA, WorkspaceA, NULL, 0,
                                     0, NULL, NULL, NULL, NULL, NULL));
  ASSERT(!GraphBidirectionalDijkstra(WorkspaceA, SupportA, WorkspaceA, SupportA,
                                     0, 0, NULL, NULL, NULL, NULL, NULL));

  BuilderB = NewGraphSupportBuilder(2);
  ASSERT_X(BuilderB);

  SupportB = NewGraphSupport(BuilderB);
  ASSERT_X(SupportB);
  FreeGraphSupportBuilder(&BuilderB);
  ASSERT_X(!BuilderB);
  WorkspaceB = NewGraphWorkspace(2);
  ASSERT(WorkspaceB);

  ASSERT(!GraphBidirectionalDijkstra(WorkspaceA, SupportA, WorkspaceB, SupportB,
                                     0, 0, NULL, NULL, NULL, NULL, NULL));

  FreeGraphWorkspace(&WorkspaceB);
  ASSERT(!WorkspaceB);
  FreeGraphSupport(&SupportB);
  ASSERT_X(!SupportB);
  BuilderB = NewGraphSupportBuilder(1);
  ASSERT_X(BuilderB);
  ASSERT_X(GraphSupportBuilderAddEdge(BuilderB, 0, 0));
  SupportB = NewGraphSupport(BuilderB);
  ASSERT_X(SupportB);
  FreeGraphSupportBuilder(&BuilderB);
  ASSERT_X(!BuilderB);
  WorkspaceB = NewGraphWorkspace(1);
  ASSERT(WorkspaceB);

  ASSERT(!GraphBidirectionalDijkstra(WorkspaceA, SupportA, WorkspaceB, SupportB,
                                     0, 0, NULL, NULL, NULL, NULL, NULL));

  FreeGraphWorkspace(&WorkspaceA);
  ASSERT(!WorkspaceA);
  FreeGraphWorkspace(&WorkspaceB);
  ASSERT(!WorkspaceB);

  FreeGraphSupport(&SupportA);
  ASSERT_X(!SupportA);
  FreeGraphSupport(&SupportB);
  ASSERT_X(!SupportB);
}

TEST(GraphBellmanFord_BadInput) {
  GraphWorkspace      *Workspace = NULL;
  GraphSupport        *Support   = NULL;
  GraphSupportBuilder *Builder   = NULL;
  size_t               SourceCount[1];

  Builder = NewGraphSupportBuilder(1);
  ASSERT_X(Builder);
  Support = NewGraphSupport(Builder);
  ASSERT_X(Support);
  FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = NewGraphWorkspace(1);
  ASSERT(Workspace);

  ASSERT(!GraphBellmanFord(NULL, Support, 1, SourceCount, NULL, NULL, NULL));
  ASSERT(!GraphBellmanFord(Workspace, NULL, 1, SourceCount, NULL, NULL, NULL));
  ASSERT(
      !GraphBellmanFord(Workspace, Support, 0, SourceCount, NULL, NULL, NULL));
  ASSERT(!GraphBellmanFord(Workspace, Support, 1, NULL, NULL, NULL, NULL));

  FreeGraphWorkspace(&Workspace);
  ASSERT(!Workspace);

  FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphDijkstra_RejectedSourceLeavesWorkspace) {
  GraphWorkspace      *Workspace        = NULL;
  GraphSupport        *Support          = NULL;
  GraphSupportBuilder *Builder          = NULL;
  size_t               ValidSource[1]   = {0};
  size_t               InvalidSource[1] = {2};
  const double        *Distance         = NULL;
  const size_t        *Parent           = NULL;

  // Two vertices, one edge: a valid run fills the workspace with 0 and 1.
  Builder = NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = NewGraphSupport(Builder);
  ASSERT_X(Support);
  FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = NewGraphWorkspace(2);
  ASSERT_X(Workspace);
  ASSERT_X(GraphDijkstra(Workspace, Support, 1, ValidSource, NULL, NULL));

  // A source outside the graph is rejected before the workspace is touched.
  ASSERT(!GraphDijkstra(Workspace, Support, 1, InvalidSource, NULL, NULL));

  Distance = (const double *)GraphWorkspaceGetDistance(Workspace);
  ASSERT_X(Distance);
  ASSERT(Distance[0] == 0.0);
  ASSERT(Distance[1] == 1.0);
  Parent = (const size_t *)GraphWorkspaceGetParent(Workspace);
  ASSERT_X(Parent);
  ASSERT(Parent[0] == UnreachableVertex);
  ASSERT(Parent[1] == 0);

  FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphBellmanFord_RejectedSourceLeavesWorkspace) {
  GraphWorkspace      *Workspace        = NULL;
  GraphSupport        *Support          = NULL;
  GraphSupportBuilder *Builder          = NULL;
  size_t               ValidSource[1]   = {0};
  size_t               InvalidSource[1] = {2};
  const double        *Distance         = NULL;
  const size_t        *Parent           = NULL;

  // Two vertices, one edge: a valid run fills the workspace with 0 and 1.
  Builder = NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = NewGraphSupport(Builder);
  ASSERT_X(Support);
  FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = NewGraphWorkspace(2);
  ASSERT_X(Workspace);
  ASSERT_X(
      GraphBellmanFord(Workspace, Support, 1, ValidSource, NULL, NULL, NULL));

  // A source outside the graph is rejected before the workspace is touched.
  ASSERT(!GraphBellmanFord(Workspace, Support, 1, InvalidSource, NULL, NULL,
                           NULL));

  Distance = (const double *)GraphWorkspaceGetDistance(Workspace);
  ASSERT_X(Distance);
  ASSERT(Distance[0] == 0.0);
  ASSERT(Distance[1] == 1.0);
  Parent = (const size_t *)GraphWorkspaceGetParent(Workspace);
  ASSERT_X(Parent);
  ASSERT(Parent[0] == UnreachableVertex);
  ASSERT(Parent[1] == 0);

  FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphDijkstra_WorkspaceTooSmall) {
  GraphWorkspace      *Workspace = NULL;
  GraphSupport        *Support   = NULL;
  GraphSupportBuilder *Builder   = NULL;
  size_t               Source[1] = {0};
  const double        *Distance  = NULL;

  // Two vertices, one edge: the first workspace holds a single vertex.
  Builder = NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = NewGraphSupport(Builder);
  ASSERT_X(Support);
  FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = NewGraphWorkspace(1);
  ASSERT_X(Workspace);
  ASSERT(!GraphDijkstra(Workspace, Support, 1, Source, NULL, NULL));

  // The same call with a workspace that covers the support succeeds.
  FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  Workspace = NewGraphWorkspace(2);
  ASSERT_X(Workspace);
  ASSERT(GraphDijkstra(Workspace, Support, 1, Source, NULL, NULL));
  ASSERT(Distance = (const double *)GraphWorkspaceGetDistance(Workspace));
  ASSERT(fabs(Distance[1] - (double)1.0) < 10 * DBL_EPSILON);

  FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphBellmanFord_WorkspaceTooSmall) {
  GraphWorkspace      *Workspace = NULL;
  GraphSupport        *Support   = NULL;
  GraphSupportBuilder *Builder   = NULL;
  size_t               Source[1] = {0};
  bool                 NegativeCycles;
  const double        *Distance = NULL;

  // Two vertices, one edge: the first workspace holds a single vertex.
  Builder = NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = NewGraphSupport(Builder);
  ASSERT_X(Support);
  FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = NewGraphWorkspace(1);
  ASSERT_X(Workspace);
  ASSERT(!GraphBellmanFord(Workspace, Support, 1, Source, NULL, NULL,
                           &NegativeCycles));

  // The same call with a workspace that covers the support succeeds.
  FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  Workspace = NewGraphWorkspace(2);
  ASSERT_X(Workspace);
  ASSERT(GraphBellmanFord(Workspace, Support, 1, Source, NULL, NULL,
                          &NegativeCycles));
  ASSERT(!NegativeCycles);
  ASSERT(Distance = (const double *)GraphWorkspaceGetDistance(Workspace));
  ASSERT(fabs(Distance[1] - (double)1.0) < 10 * DBL_EPSILON);

  FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GraphBidirectionalDijkstra_WorkspaceTooSmall) {
  GraphWorkspace      *Forward          = NULL;
  GraphWorkspace      *Backward         = NULL;
  GraphWorkspace      *Small            = NULL;
  GraphSupport        *Support          = NULL;
  GraphSupportBuilder *Builder          = NULL;
  double               ShortestDistance = -1.0;

  // Two vertices, one edge: Small holds a single vertex.
  Builder = NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(GraphSupportBuilderAddEdge(Builder, 0, 1));
  Support = NewGraphSupport(Builder);
  ASSERT_X(Support);
  FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Forward = NewGraphWorkspace(2);
  ASSERT_X(Forward);
  Backward = NewGraphWorkspace(2);
  ASSERT_X(Backward);
  Small = NewGraphWorkspace(1);
  ASSERT_X(Small);

  // Each side is checked against the support it is handed.
  ASSERT(!GraphBidirectionalDijkstra(Small, Support, Backward, Support, 0, 1,
                                     NULL, NULL, NULL, NULL, NULL));
  ASSERT(!GraphBidirectionalDijkstra(Forward, Support, Small, Support, 0, 1,
                                     NULL, NULL, NULL, NULL, NULL));

  // Two workspaces that cover the support agree on the answer.
  ASSERT(GraphBidirectionalDijkstra(Forward, Support, Backward, Support, 0, 1,
                                    NULL, NULL, NULL, NULL, &ShortestDistance));
  ASSERT(fabs(ShortestDistance - (double)1.0) < 10 * DBL_EPSILON);

  FreeGraphWorkspace(&Small);
  ASSERT_X(!Small);
  FreeGraphWorkspace(&Backward);
  ASSERT_X(!Backward);
  FreeGraphWorkspace(&Forward);
  ASSERT_X(!Forward);
  FreeGraphSupport(&Support);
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
