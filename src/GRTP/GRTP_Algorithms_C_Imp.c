#include "src/Core/Core.h"
#include "src/GRTP/GraphUtilities.h"
#include "src/GRTP/PriorityQueues.h"
#include <stdint.h>

struct LUGA2_GraphWorkspace {
  size_t                      VertexCount;
  LUGA2_IndexedMinBinaryHeap *Heap;
  double                     *Distance;
  size_t                     *Parent;
};

void LUGA2_FreeGraphWorkspace(LUGA2_GraphWorkspace **WorkspaceReference) {
  if (!WorkspaceReference) {
    return;
  }
  if (*WorkspaceReference) {
    LUGA2_Core_Free((*WorkspaceReference)->Parent);
    LUGA2_Core_Free((*WorkspaceReference)->Distance);
    LUGA2_FreeIndexedMinBinaryHeap(&((*WorkspaceReference)->Heap));
    LUGA2_Core_Free((*WorkspaceReference));
    *WorkspaceReference = NULL;
  }
}

LUGA2_GraphWorkspace *LUGA2_NewGraphWorkspace(const size_t VertexCount) {
  LUGA2_GraphWorkspace *Workspace = NULL;
  size_t                Size;
  bool                  AllocatedWorkspace = false;
  bool                  AllocatedHeap      = false;
  bool                  AllocatedDistance  = false;

  if (VertexCount == 0) {
    return NULL;
  }
  Workspace =
      (LUGA2_GraphWorkspace *)LUGA2_Core_Malloc(sizeof(LUGA2_GraphWorkspace));
  if (!Workspace) {
    return NULL;
  }
  AllocatedWorkspace     = true;
  Workspace->VertexCount = VertexCount;
  Workspace->Heap        = LUGA2_NewIndexedMinBinaryHeap(VertexCount);
  if (!Workspace->Heap) {
    goto cleanup;
  }
  AllocatedHeap = true;
  if (LUGA2_Core_MulOverflow(VertexCount, sizeof(double), &Size)) {
    goto cleanup;
  }
  Workspace->Distance = (double *)LUGA2_Core_Malloc(Size);
  if (!Workspace->Distance) {
    goto cleanup;
  }
  AllocatedDistance = true;
  if (LUGA2_Core_MulOverflow(VertexCount, sizeof(size_t), &Size)) {
    goto cleanup;
  }
  Workspace->Parent = (size_t *)LUGA2_Core_Malloc(Size);
  if (!Workspace->Parent) {
    goto cleanup;
  }
  return Workspace;
cleanup:
  if (AllocatedDistance)
    LUGA2_Core_Free(Workspace->Distance);
  if (AllocatedHeap)
    LUGA2_FreeIndexedMinBinaryHeap(&(Workspace->Heap));
  if (AllocatedWorkspace)
    LUGA2_Core_Free(Workspace);
  return NULL;
}

const double *
LUGA2_GraphWorkspaceGetDistance(const LUGA2_GraphWorkspace *Workspace) {
  if (!Workspace) {
    return NULL;
  }
  return (const double *)Workspace->Distance;
}

const size_t *
LUGA2_GraphWorkspaceGetParent(const LUGA2_GraphWorkspace *Workspace) {
  if (!Workspace) {
    return NULL;
  }
  return (const size_t *)Workspace->Parent;
}

// The outcome of a frontier expansion: reject is a failure, exhausted is not.
typedef enum {
  FrontierExpanded,
  FrontierExhausted,
  FrontierRejected
} FrontierOutcome;

// AdjacencySupport supplies the edges the frontier follows: Support going
// forward, TransposeSupport going backward. WeightingSupport supplies their
// costs and is always the forward Support, because a weighting belongs to the
// graph and not to the direction of the search; ReverseEndpoints swaps the
// endpoints handed to the callback, so that a reverse edge is priced as the
// forward edge it mirrors.
static FrontierOutcome
DijkstraExpandFrontier(const LUGA2_GraphSupport   *AdjacencySupport,
                       const LUGA2_GraphSupport   *WeightingSupport,
                       LUGA2_GraphWeightFunction   WeightFunction,
                       const bool                  ReverseEndpoints,
                       void                       *UserContext,
                       LUGA2_IndexedMinBinaryHeap *Heap,
                       double                     *Distance,
                       size_t                     *Parent,
                       size_t                     *ExpandedVertex) {
  size_t        Vertex, NeighborCount, Neighbor, i;
  double        Priority, Weight, CandidateDistance;
  const size_t *NeighborIndices = NULL;

  Priority = LUGA2_UnreachableDistance;
  LUGA2_IndexedMinBinaryHeapExtractMinimum(Heap, &Vertex, &Priority);
  if (isinf(Priority)) {
    return FrontierExhausted;
  }
  NeighborCount = LUGA2_GraphSupportGetNeighborCount(AdjacencySupport, Vertex);
  NeighborIndices =
      (const size_t *)LUGA2_GraphSupportGetNeighbors(AdjacencySupport, Vertex);
  for (i = 0; i < NeighborCount; i++) {
    Neighbor = NeighborIndices[i];
    if (WeightFunction) {
      if (ReverseEndpoints) {
        Weight =
            WeightFunction(WeightingSupport, Neighbor, Vertex, UserContext);
      } else {
        Weight =
            WeightFunction(WeightingSupport, Vertex, Neighbor, UserContext);
      }
    } else {
      Weight = (double)1.0;
    }
    if (!isfinite(Weight)) {
      continue;
    }
    if (Weight < (double)0.0) {
      return FrontierRejected;
    }
    CandidateDistance = Weight + Priority;
    if (CandidateDistance < Distance[Neighbor]) {
      Distance[Neighbor] = CandidateDistance;
      Parent[Neighbor]   = Vertex;
      LUGA2_IndexedMinBinaryHeapDecreaseKey(Heap, Neighbor, CandidateDistance);
    }
  }
  if (ExpandedVertex) {
    *ExpandedVertex = Vertex;
  }
  return FrontierExpanded;
}

static bool GraphDijkstra_Impl(const LUGA2_GraphSupport   *Support,
                               LUGA2_GraphWeightFunction   WeightFunction,
                               void                       *UserContext,
                               const size_t                SourceCount,
                               const size_t                Source[SourceCount],
                               LUGA2_IndexedMinBinaryHeap *Heap,
                               double                     *Distance,
                               size_t                     *Parent) {
  size_t          VertexCount, i;
  FrontierOutcome Outcome = FrontierExpanded;

  VertexCount = LUGA2_GraphSupportGetVertexCount(Support);
  for (i = 0; i < SourceCount; i++) {
    if (Source[i] >= VertexCount) {
      return false;
    }
  }
  LUGA2_IndexedMinBinaryHeapInitialize(Heap);
  for (i = 0; i < VertexCount; i++) {
    Distance[i] = LUGA2_UnreachableDistance;
    Parent[i]   = LUGA2_UnreachableVertex;
  }
  for (i = 0; i < SourceCount; i++) {
    Distance[Source[i]] = (double)0.0;
    LUGA2_IndexedMinBinaryHeapDecreaseKey(Heap, Source[i], (double)0.0);
  }
  while ((!LUGA2_IndexedMinBinaryHeapIsEmpty(Heap)) &&
         (Outcome == FrontierExpanded)) {
    Outcome = DijkstraExpandFrontier(Support, Support, WeightFunction, false,
                                     UserContext, Heap, Distance, Parent, NULL);
  }
  return (Outcome != FrontierRejected);
}

static bool
GraphBidirectionalDijkstra_Impl(const LUGA2_GraphSupport   *Support,
                                const LUGA2_GraphSupport   *TransposeSupport,
                                LUGA2_GraphWeightFunction   WeightFunction,
                                void                       *UserContext,
                                const size_t                Source,
                                const size_t                Target,
                                LUGA2_IndexedMinBinaryHeap *ForwardHeap,
                                double                     *ForwardDistance,
                                size_t                     *ForwardParent,
                                LUGA2_IndexedMinBinaryHeap *BackwardHeap,
                                double                     *BackwardDistance,
                                size_t                     *BackwardParent,
                                double                     *Distance,
                                size_t                     *Meeting) {
  size_t VertexCount, ExpandedVertex, BestMeeting, i;
  double ForwardPriority, BackwardPriority, TotalDistance, BestDistance;
  FrontierOutcome Outcome = FrontierExpanded;

  VertexCount = LUGA2_GraphSupportGetVertexCount(Support);
  if ((Source >= VertexCount) || (Target >= VertexCount)) {
    return false;
  }
  BestDistance = LUGA2_UnreachableDistance;
  BestMeeting  = LUGA2_UnreachableVertex;
  LUGA2_IndexedMinBinaryHeapInitialize(ForwardHeap);
  LUGA2_IndexedMinBinaryHeapInitialize(BackwardHeap);
  for (i = 0; i < VertexCount; i++) {
    ForwardDistance[i]  = LUGA2_UnreachableDistance;
    ForwardParent[i]    = LUGA2_UnreachableVertex;
    BackwardDistance[i] = LUGA2_UnreachableDistance;
    BackwardParent[i]   = LUGA2_UnreachableVertex;
  }
  ForwardDistance[Source] = (double)0.0;
  LUGA2_IndexedMinBinaryHeapDecreaseKey(ForwardHeap, Source, (double)0.0);
  BackwardDistance[Target] = (double)0.0;
  LUGA2_IndexedMinBinaryHeapDecreaseKey(BackwardHeap, Target, (double)0.0);
  while ((!LUGA2_IndexedMinBinaryHeapIsEmpty(ForwardHeap)) &&
         (!LUGA2_IndexedMinBinaryHeapIsEmpty(BackwardHeap))) {
    LUGA2_IndexedMinBinaryHeapPeekMinimum(ForwardHeap, NULL, &ForwardPriority);
    LUGA2_IndexedMinBinaryHeapPeekMinimum(BackwardHeap, NULL,
                                          &BackwardPriority);
    if ((isinf(ForwardPriority)) || (isinf(BackwardPriority))) {
      break;
    }
    if ((!isinf(BestDistance)) &&
        (ForwardPriority + BackwardPriority >= BestDistance)) {
      break;
    }
    if (ForwardPriority <= BackwardPriority) {
      Outcome = DijkstraExpandFrontier(
          Support, Support, WeightFunction, false, UserContext, ForwardHeap,
          ForwardDistance, ForwardParent, &ExpandedVertex);
    } else {
      // Walk the transpose, price with the forward graph.
      Outcome = DijkstraExpandFrontier(
          TransposeSupport, Support, WeightFunction, true, UserContext,
          BackwardHeap, BackwardDistance, BackwardParent, &ExpandedVertex);
    }
    if (Outcome != FrontierExpanded) {
      break;
    }
    if ((!isinf(ForwardDistance[ExpandedVertex])) &&
        (!isinf(BackwardDistance[ExpandedVertex]))) {
      TotalDistance =
          ForwardDistance[ExpandedVertex] + BackwardDistance[ExpandedVertex];
      if (TotalDistance < BestDistance) {
        BestDistance = TotalDistance;
        BestMeeting  = ExpandedVertex;
      }
    }
  }
  if (Outcome == FrontierRejected) {
    return false;
  }
  *Distance = BestDistance;
  *Meeting  = BestMeeting;
  return true;
}

bool LUGA2_GraphDijkstra(LUGA2_GraphWorkspace     *Workspace,
                         const LUGA2_GraphSupport *Support,
                         const size_t              SourceCount,
                         const size_t              Source[SourceCount],
                         LUGA2_GraphWeightFunction WeightFunction,
                         void                     *UserContext) {
  if (!Workspace) {
    return false;
  }
  if (!Support) {
    return false;
  }
  if (SourceCount == 0) {
    return false;
  }
  if (!Source) {
    return false;
  }
  if (Workspace->VertexCount < LUGA2_GraphSupportGetVertexCount(Support)) {
    return false;
  }
  return GraphDijkstra_Impl(Support, WeightFunction, UserContext, SourceCount,
                            Source, Workspace->Heap, Workspace->Distance,
                            Workspace->Parent);
}

bool LUGA2_GraphBidirectionalDijkstra(
    LUGA2_GraphWorkspace     *ForwardWorkspace,
    const LUGA2_GraphSupport *Support,
    LUGA2_GraphWorkspace     *BackwardWorkspace,
    const LUGA2_GraphSupport *TransposeSupport,
    const size_t              Source,
    const size_t              Target,
    LUGA2_GraphWeightFunction WeightFunction,
    void                     *UserContext,
    size_t                   *ShortestPath,
    size_t                   *ShortestPathVertexCount,
    double                   *ShortestDistance) {
  bool   Status = false;
  double Distance;
  size_t Meeting, Current, ForwardSteps, BackwardSteps, i;

  if (!ForwardWorkspace) {
    return Status;
  }
  if (!Support) {
    return Status;
  }
  if (!BackwardWorkspace) {
    return Status;
  }
  if (!TransposeSupport) {
    return Status;
  }
  if (ForwardWorkspace == BackwardWorkspace) {
    return Status;
  }
  if (ForwardWorkspace->VertexCount <
      LUGA2_GraphSupportGetVertexCount(Support)) {
    return Status;
  }
  if (BackwardWorkspace->VertexCount <
      LUGA2_GraphSupportGetVertexCount(TransposeSupport)) {
    return Status;
  }
  if (LUGA2_GraphSupportGetVertexCount(Support) !=
      LUGA2_GraphSupportGetVertexCount(TransposeSupport)) {
    return Status;
  }
  if (LUGA2_GraphSupportGetEdgeCount(Support) !=
      LUGA2_GraphSupportGetEdgeCount(TransposeSupport)) {
    return Status;
  }
  Status = GraphBidirectionalDijkstra_Impl(
      Support, TransposeSupport, WeightFunction, UserContext, Source, Target,
      ForwardWorkspace->Heap, ForwardWorkspace->Distance,
      ForwardWorkspace->Parent, BackwardWorkspace->Heap,
      BackwardWorkspace->Distance, BackwardWorkspace->Parent, &Distance,
      &Meeting);
  if (Status) {
    if (Meeting != LUGA2_UnreachableVertex) {
      ForwardSteps = 0;
      Current      = Meeting;
      while (Current != Source) {
        Current = ForwardWorkspace->Parent[Current];
        ForwardSteps++;
      }
      BackwardSteps = 0;
      Current       = Meeting;
      while (Current != Target) {
        Current = BackwardWorkspace->Parent[Current];
        BackwardSteps++;
      }
    }
  }
  if ((Status) && (ShortestPath)) {
    if (Meeting != LUGA2_UnreachableVertex) {
      ShortestPath[ForwardSteps] = Meeting;
      for (i = 0; i < ForwardSteps; i++) {
        ShortestPath[ForwardSteps - (i + 1)] =
            ForwardWorkspace->Parent[ShortestPath[ForwardSteps - i]];
      }
      for (i = 0; i < BackwardSteps; i++) {
        ShortestPath[ForwardSteps + (i + 1)] =
            BackwardWorkspace->Parent[ShortestPath[ForwardSteps + i]];
      }
    }
  }
  if ((Status) && (ShortestPathVertexCount)) {
    if (Meeting != LUGA2_UnreachableVertex) {
      *ShortestPathVertexCount = ForwardSteps + BackwardSteps + 1;
    } else {
      *ShortestPathVertexCount = 0;
    }
  }
  if ((Status) && (ShortestDistance)) {
    *ShortestDistance = Distance;
  }
  return Status;
}

static bool GraphBellmanFord_Impl(const LUGA2_GraphSupport *Support,
                                  LUGA2_GraphWeightFunction WeightFunction,
                                  void                     *UserContext,
                                  const size_t              SourceCount,
                                  const size_t              Source[SourceCount],
                                  double                   *Distance,
                                  size_t                   *Parent,
                                  bool                     *NegativeCycles) {
  size_t VertexCount, EdgeCount, Edge, Origin, Destination, i;
  double Weight, CandidateDistance;
  bool   Changed;

  VertexCount = LUGA2_GraphSupportGetVertexCount(Support);
  EdgeCount   = LUGA2_GraphSupportGetEdgeCount(Support);
  for (i = 0; i < SourceCount; i++) {
    if (Source[i] >= VertexCount) {
      return false;
    }
  }
  for (i = 0; i < VertexCount; i++) {
    Distance[i] = LUGA2_UnreachableDistance;
    Parent[i]   = LUGA2_UnreachableVertex;
  }
  for (i = 0; i < SourceCount; i++) {
    Distance[Source[i]] = (double)0.0;
  }
  for (i = 0; i < VertexCount - 1; i++) {
    Changed = false;
    for (Edge = 0; Edge < EdgeCount; Edge++) {
      LUGA2_GraphSupportGetEdgeVertices(Support, Edge, &Origin, &Destination);
      if (isinf(Distance[Origin])) {
        continue;
      }
      if (WeightFunction) {
        Weight = WeightFunction(Support, Origin, Destination, UserContext);
      } else {
        Weight = (double)1.0;
      }
      if (!isfinite(Weight)) {
        continue;
      }
      CandidateDistance = Distance[Origin] + Weight;
      if (!isfinite(CandidateDistance)) {
        continue;
      }
      if (CandidateDistance < Distance[Destination]) {
        Distance[Destination] = CandidateDistance;
        Parent[Destination]   = Origin;
        Changed               = true;
      }
    }
    if (!Changed) {
      break;
    }
  }
  // Negative-cycle detection.
  if (NegativeCycles) {
    *NegativeCycles = false;
    for (Edge = 0; Edge < EdgeCount; Edge++) {
      LUGA2_GraphSupportGetEdgeVertices(Support, Edge, &Origin, &Destination);
      if (isinf(Distance[Origin])) {
        continue;
      }
      if (WeightFunction) {
        Weight = WeightFunction(Support, Origin, Destination, UserContext);
      } else {
        Weight = (double)1.0;
      }
      if (!isfinite(Weight)) {
        continue;
      }
      CandidateDistance = Distance[Origin] + Weight;
      if (!isfinite(CandidateDistance)) {
        continue;
      }
      if (CandidateDistance < Distance[Destination]) {
        *NegativeCycles = true;
        break;
      }
    }
  }
  return true;
}

bool LUGA2_GraphBellmanFord(LUGA2_GraphWorkspace     *Workspace,
                            const LUGA2_GraphSupport *Support,
                            const size_t              SourceCount,
                            const size_t              Source[SourceCount],
                            LUGA2_GraphWeightFunction WeightFunction,
                            void                     *UserContext,
                            bool                     *NegativeCycles) {
  if (!Workspace) {
    return false;
  }
  if (!Support) {
    return false;
  }
  if (SourceCount == 0) {
    return false;
  }
  if (!Source) {
    return false;
  }
  if (Workspace->VertexCount < LUGA2_GraphSupportGetVertexCount(Support)) {
    return false;
  }
  return GraphBellmanFord_Impl(Support, WeightFunction, UserContext,
                               SourceCount, Source, Workspace->Distance,
                               Workspace->Parent, NegativeCycles);
}
