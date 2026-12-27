#include "src/Core/Core.h"
#include "src/GRTP/GraphUtilities.h"
#include "src/GRTP/PriorityQueues.h"
#include <stdint.h>

struct GraphWorkspace {
  size_t                VertexCount;
  IndexedMinBinaryHeap *Heap;
  double               *Distance;
  size_t               *Parent;
};

void FreeGraphWorkspace(GraphWorkspace **WorkspaceReference) {
  if (!WorkspaceReference) {
    return;
  }
  if (*WorkspaceReference) {
    Core_Free((*WorkspaceReference)->Parent);
    Core_Free((*WorkspaceReference)->Distance);
    FreeIndexedMinBinaryHeap(&((*WorkspaceReference)->Heap));
    Core_Free((*WorkspaceReference));
    *WorkspaceReference = NULL;
  }
}

GraphWorkspace *NewGraphWorkspace(const size_t VertexCount) {
  GraphWorkspace *Workspace = NULL;
  size_t          Size;
  bool            AllocatedWorkspace = false;
  bool            AllocatedHeap      = false;
  bool            AllocatedDistance  = false;

  if (VertexCount == 0) {
    return NULL;
  }
  Workspace = (GraphWorkspace *)Core_Malloc(sizeof(GraphWorkspace));
  if (!Workspace) {
    return NULL;
  }
  AllocatedWorkspace     = true;
  Workspace->VertexCount = VertexCount;
  Workspace->Heap        = NewIndexedMinBinaryHeap(VertexCount);
  if (!Workspace->Heap) {
    goto cleanup;
  }
  AllocatedHeap = true;
  if (Core_MulOverflow(VertexCount, sizeof(double), &Size)) {
    goto cleanup;
  }
  Workspace->Distance = (double *)Core_Malloc(Size);
  if (!Workspace->Distance) {
    goto cleanup;
  }
  AllocatedDistance = true;
  if (Core_MulOverflow(VertexCount, sizeof(size_t), &Size)) {
    goto cleanup;
  }
  Workspace->Parent = (size_t *)Core_Malloc(Size);
  if (!Workspace->Parent) {
    goto cleanup;
  }
  return Workspace;
cleanup:
  if (AllocatedDistance)
    Core_Free(Workspace->Distance);
  if (AllocatedHeap)
    FreeIndexedMinBinaryHeap(&(Workspace->Heap));
  if (AllocatedWorkspace)
    Core_Free(Workspace);
  return NULL;
}

const double *GraphWorkspaceGetDistance(const GraphWorkspace *Workspace) {
  if (!Workspace) {
    return NULL;
  }
  return (const double *)Workspace->Distance;
}

const size_t *GraphWorkspaceGetParent(const GraphWorkspace *Workspace) {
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
DijkstraExpandFrontier(const GraphSupport   *AdjacencySupport,
                       const GraphSupport   *WeightingSupport,
                       GraphWeightFunction   WeightFunction,
                       const bool            ReverseEndpoints,
                       void                 *UserContext,
                       IndexedMinBinaryHeap *Heap,
                       double               *Distance,
                       size_t               *Parent,
                       size_t               *ExpandedVertex) {
  size_t        Vertex, NeighborCount, Neighbor, i;
  double        Priority, Weight, CandidateDistance;
  const size_t *NeighborIndices = NULL;

  Priority = UnreachableDistance;
  IndexedMinBinaryHeapExtractMinimum(Heap, &Vertex, &Priority);
  if (isinf(Priority)) {
    return FrontierExhausted;
  }
  NeighborCount = GraphSupportGetNeighborCount(AdjacencySupport, Vertex);
  NeighborIndices =
      (const size_t *)GraphSupportGetNeighbors(AdjacencySupport, Vertex);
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
      IndexedMinBinaryHeapDecreaseKey(Heap, Neighbor, CandidateDistance);
    }
  }
  if (ExpandedVertex) {
    *ExpandedVertex = Vertex;
  }
  return FrontierExpanded;
}

static bool GraphDijkstra_Impl(const GraphSupport   *Support,
                               GraphWeightFunction   WeightFunction,
                               void                 *UserContext,
                               const size_t          SourceCount,
                               const size_t          Source[SourceCount],
                               IndexedMinBinaryHeap *Heap,
                               double               *Distance,
                               size_t               *Parent) {
  size_t          VertexCount, i;
  FrontierOutcome Outcome = FrontierExpanded;

  VertexCount = GraphSupportGetVertexCount(Support);
  for (i = 0; i < SourceCount; i++) {
    if (Source[i] >= VertexCount) {
      return false;
    }
  }
  IndexedMinBinaryHeapInitialize(Heap);
  for (i = 0; i < VertexCount; i++) {
    Distance[i] = UnreachableDistance;
    Parent[i]   = UnreachableVertex;
  }
  for (i = 0; i < SourceCount; i++) {
    Distance[Source[i]] = (double)0.0;
    IndexedMinBinaryHeapDecreaseKey(Heap, Source[i], (double)0.0);
  }
  while ((!IndexedMinBinaryHeapIsEmpty(Heap)) &&
         (Outcome == FrontierExpanded)) {
    Outcome = DijkstraExpandFrontier(Support, Support, WeightFunction, false,
                                     UserContext, Heap, Distance, Parent, NULL);
  }
  return (Outcome != FrontierRejected);
}

static bool
GraphBidirectionalDijkstra_Impl(const GraphSupport   *Support,
                                const GraphSupport   *TransposeSupport,
                                GraphWeightFunction   WeightFunction,
                                void                 *UserContext,
                                const size_t          Source,
                                const size_t          Target,
                                IndexedMinBinaryHeap *ForwardHeap,
                                double               *ForwardDistance,
                                size_t               *ForwardParent,
                                IndexedMinBinaryHeap *BackwardHeap,
                                double               *BackwardDistance,
                                size_t               *BackwardParent,
                                double               *Distance,
                                size_t               *Meeting) {
  size_t VertexCount, ExpandedVertex, BestMeeting, i;
  double ForwardPriority, BackwardPriority, TotalDistance, BestDistance;
  FrontierOutcome Outcome = FrontierExpanded;

  VertexCount = GraphSupportGetVertexCount(Support);
  if ((Source >= VertexCount) || (Target >= VertexCount)) {
    return false;
  }
  BestDistance = UnreachableDistance;
  BestMeeting  = UnreachableVertex;
  IndexedMinBinaryHeapInitialize(ForwardHeap);
  IndexedMinBinaryHeapInitialize(BackwardHeap);
  for (i = 0; i < VertexCount; i++) {
    ForwardDistance[i]  = UnreachableDistance;
    ForwardParent[i]    = UnreachableVertex;
    BackwardDistance[i] = UnreachableDistance;
    BackwardParent[i]   = UnreachableVertex;
  }
  ForwardDistance[Source] = (double)0.0;
  IndexedMinBinaryHeapDecreaseKey(ForwardHeap, Source, (double)0.0);
  BackwardDistance[Target] = (double)0.0;
  IndexedMinBinaryHeapDecreaseKey(BackwardHeap, Target, (double)0.0);
  while ((!IndexedMinBinaryHeapIsEmpty(ForwardHeap)) &&
         (!IndexedMinBinaryHeapIsEmpty(BackwardHeap))) {
    IndexedMinBinaryHeapPeekMinimum(ForwardHeap, NULL, &ForwardPriority);
    IndexedMinBinaryHeapPeekMinimum(BackwardHeap, NULL, &BackwardPriority);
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

bool GraphDijkstra(GraphWorkspace     *Workspace,
                   const GraphSupport *Support,
                   const size_t        SourceCount,
                   const size_t        Source[SourceCount],
                   GraphWeightFunction WeightFunction,
                   void               *UserContext) {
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
  if (Workspace->VertexCount < GraphSupportGetVertexCount(Support)) {
    return false;
  }
  return GraphDijkstra_Impl(Support, WeightFunction, UserContext, SourceCount,
                            Source, Workspace->Heap, Workspace->Distance,
                            Workspace->Parent);
}

bool GraphBidirectionalDijkstra(GraphWorkspace     *ForwardWorkspace,
                                const GraphSupport *Support,
                                GraphWorkspace     *BackwardWorkspace,
                                const GraphSupport *TransposeSupport,
                                const size_t        Source,
                                const size_t        Target,
                                GraphWeightFunction WeightFunction,
                                void               *UserContext,
                                size_t             *ShortestPath,
                                size_t             *ShortestPathVertexCount,
                                double             *ShortestDistance) {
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
  if (ForwardWorkspace->VertexCount < GraphSupportGetVertexCount(Support)) {
    return Status;
  }
  if (BackwardWorkspace->VertexCount <
      GraphSupportGetVertexCount(TransposeSupport)) {
    return Status;
  }
  if (GraphSupportGetVertexCount(Support) !=
      GraphSupportGetVertexCount(TransposeSupport)) {
    return Status;
  }
  if (GraphSupportGetEdgeCount(Support) !=
      GraphSupportGetEdgeCount(TransposeSupport)) {
    return Status;
  }
  Status = GraphBidirectionalDijkstra_Impl(
      Support, TransposeSupport, WeightFunction, UserContext, Source, Target,
      ForwardWorkspace->Heap, ForwardWorkspace->Distance,
      ForwardWorkspace->Parent, BackwardWorkspace->Heap,
      BackwardWorkspace->Distance, BackwardWorkspace->Parent, &Distance,
      &Meeting);
  if (Status) {
    if (Meeting != UnreachableVertex) {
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
    if (Meeting != UnreachableVertex) {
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
    if (Meeting != UnreachableVertex) {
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

static bool GraphBellmanFord_Impl(const GraphSupport *Support,
                                  GraphWeightFunction WeightFunction,
                                  void               *UserContext,
                                  const size_t        SourceCount,
                                  const size_t        Source[SourceCount],
                                  double             *Distance,
                                  size_t             *Parent,
                                  bool               *NegativeCycles) {
  size_t VertexCount, EdgeCount, Edge, Origin, Destination, i;
  double Weight, CandidateDistance;
  bool   Changed;

  VertexCount = GraphSupportGetVertexCount(Support);
  EdgeCount   = GraphSupportGetEdgeCount(Support);
  for (i = 0; i < SourceCount; i++) {
    if (Source[i] >= VertexCount) {
      return false;
    }
  }
  for (i = 0; i < VertexCount; i++) {
    Distance[i] = UnreachableDistance;
    Parent[i]   = UnreachableVertex;
  }
  for (i = 0; i < SourceCount; i++) {
    Distance[Source[i]] = (double)0.0;
  }
  for (i = 0; i < VertexCount - 1; i++) {
    Changed = false;
    for (Edge = 0; Edge < EdgeCount; Edge++) {
      GraphSupportGetEdgeVertices(Support, Edge, &Origin, &Destination);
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
      GraphSupportGetEdgeVertices(Support, Edge, &Origin, &Destination);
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

bool GraphBellmanFord(GraphWorkspace     *Workspace,
                      const GraphSupport *Support,
                      const size_t        SourceCount,
                      const size_t        Source[SourceCount],
                      GraphWeightFunction WeightFunction,
                      void               *UserContext,
                      bool               *NegativeCycles) {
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
  if (Workspace->VertexCount < GraphSupportGetVertexCount(Support)) {
    return false;
  }
  return GraphBellmanFord_Impl(Support, WeightFunction, UserContext,
                               SourceCount, Source, Workspace->Distance,
                               Workspace->Parent, NegativeCycles);
}
