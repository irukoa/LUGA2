#include "src/GRTP/GraphUtilities.h"
#include "test/TSD/TSD.h"
#include <float.h>
#include <math.h>
#include <pthread.h>

TEST(GRTPDijkstraIsolatedVertices) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  const double              *Distance  = NULL;
  const size_t              *Parent    = NULL;

  /*

      A      B



      C      D

  */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Workspace);

  ASSERT(!LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){8}, NULL,
                              NULL));
  ASSERT(LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0}, NULL,
                             NULL));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(isinf(Distance[1]));
  ASSERT(isinf(Distance[2]));
  ASSERT(isinf(Distance[3]));

  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);
  ASSERT(Parent[3] == LUGA2_UnreachableVertex);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPDijkstraUnitWeightsCycle) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  const double              *Distance  = NULL;
  const size_t              *Parent    = NULL;

  /*
         1
      A ---- B
      |      |
    1 |      | 1
      |      |
      C ---- D
         1
  */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  // A.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));
  // B.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 3));
  // C.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 3));
  // D.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Workspace);

  ASSERT(LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0}, NULL,
                             NULL));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[2] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[3] - (double)2.0) < 10 * DBL_EPSILON);

  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 0);
  ASSERT(Parent[2] == 0);
  ASSERT((Parent[3] == 1) || (Parent[3] == 2));

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

#define MAX_EDGES 1000

typedef struct {
  size_t EdgeCount;
  double Weights[MAX_EDGES];
} CustomContext;

static double WeightFunction(const LUGA2_GraphSupport *Support,
                             const size_t              Origin,
                             const size_t              Destination,
                             void                     *UserContext) {
  CustomContext *Context = (CustomContext *)UserContext;
  size_t         EdgeIndex;
  ASSERT_X(
      LUGA2_GraphSupportGetEdgeIndex(Support, Origin, Destination, &EdgeIndex));
  if (EdgeIndex < Context->EdgeCount) {
    return Context->Weights[EdgeIndex];
  }
  return (double)1.0;
}

TEST(GRTPDijkstraWeightedCycle) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     EdgeIndex;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;

  /*
         2
      A ---- B
      |      |
    1 |      | 3
      |      |
      C ---- D
         1
  */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  // A.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));
  // B.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 3));
  // C.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 3));
  // D.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);

  // A.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)2.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  // C.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)2.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  // C.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  // D.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 3, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 3, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;

  Workspace = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Workspace);

  ASSERT(LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0},
                             WeightFunction, (void *)&Context));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)2.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[2] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[3] - (double)2.0) < 10 * DBL_EPSILON);

  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 0);
  ASSERT(Parent[2] == 0);
  ASSERT(Parent[3] == 2);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPDijkstraWeightedSingleSource) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     EdgeIndex;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;

  /*
 - A --7-- B --2-- D --3-- F
 | |       |       |
 | 9       6       4
 | |       |       |
 | C --1-- E ------+
 \----12--/
  */

  Builder = LUGA2_NewGraphSupportBuilder(6);
  ASSERT_X(Builder);
  // A.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 4));
  // B.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 3));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 4));
  // C.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 4));
  // D.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 4));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 5));
  // E.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 4, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 4, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 4, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 4, 3));
  // F.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 5, 3));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);

  // A.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)7.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)9.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 4, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)12.0;
  // B.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)7.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)2.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 4, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)6.0;
  // C.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)9.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 4, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  // D.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 3, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)2.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 3, 4, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)4.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 3, 5, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  // E.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 4, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)12.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 4, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)6.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 4, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 4, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)4.0;
  // F.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 5, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;

  Workspace = LUGA2_NewGraphWorkspace(6);
  ASSERT_X(Workspace);

  ASSERT(LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0},
                             WeightFunction, (void *)&Context));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)7.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[2] - (double)9.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[3] - (double)9.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[4] - (double)10.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[5] - (double)12.0) < 10 * DBL_EPSILON);

  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 0);
  ASSERT(Parent[2] == 0);
  ASSERT(Parent[3] == 1);
  ASSERT(Parent[4] == 2);
  ASSERT(Parent[5] == 3);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPDijkstraWeightedMultiSource) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     EdgeIndex;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;

  /*
 - A --7-- B --2-- D --3-- F
 | |       |       |
 | 9       6       4
 | |       |       |
 | C --1-- E ------+
 \----12--/
  */

  Builder = LUGA2_NewGraphSupportBuilder(6);
  ASSERT_X(Builder);
  // A.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 4));
  // B.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 3));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 4));
  // C.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 4));
  // D.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 4));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 5));
  // E.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 4, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 4, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 4, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 4, 3));
  // F.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 5, 3));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);

  // A.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)7.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)9.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 4, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)12.0;
  // B.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)7.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)2.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 4, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)6.0;
  // C.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)9.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 4, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  // D.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 3, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)2.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 3, 4, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)4.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 3, 5, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  // E.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 4, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)12.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 4, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)6.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 4, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 4, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)4.0;
  // F.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 5, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;

  Workspace = LUGA2_NewGraphWorkspace(6);
  ASSERT_X(Workspace);

  ASSERT(LUGA2_GraphDijkstra(Workspace, Support, 2, (const size_t[]){0, 3},
                             WeightFunction, (void *)&Context));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)2.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[2] - (double)5.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[3]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[4] - (double)4.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[5] - (double)3.0) < 10 * DBL_EPSILON);

  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 3);
  ASSERT(Parent[2] == 4);
  ASSERT(Parent[3] == LUGA2_UnreachableVertex);
  ASSERT(Parent[4] == 3);
  ASSERT(Parent[5] == 3);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPDijkstraRejectsNegativeWeight) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     EdgeIndex;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;

  /*
      A ---(-3)---> B

      The sign is not folded away: Dijkstra reads the weight while relaxing
      the source and rejects the run. The same edge with a positive weight
      then runs, because a rejected search leaves the workspace reusable.
  */

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)-3.0;

  Workspace = LUGA2_NewGraphWorkspace(2);
  ASSERT_X(Workspace);

  ASSERT(!LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0},
                              WeightFunction, (void *)&Context));

  Context.Weights[EdgeIndex] = (double)3.0;
  ASSERT_X(LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0},
                               WeightFunction, (void *)&Context));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)3.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 0);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPDijkstraNonFiniteWeights) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     EdgeIndex;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;

  /*
      A ---(?)---> B

      A non-finite weight prices no path: NaN, positive infinity and negative
      infinity all leave the edge unrelaxed, and a finite negative weight
      rejects the run.
  */

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));

  Workspace = LUGA2_NewGraphWorkspace(2);
  ASSERT_X(Workspace);

  Context.Weights[EdgeIndex] = (double)NAN;
  ASSERT_X(LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0},
                               WeightFunction, (void *)&Context));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));
  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(isinf(Distance[1]));
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);

  Context.Weights[EdgeIndex] = (double)INFINITY;
  ASSERT_X(LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0},
                               WeightFunction, (void *)&Context));
  ASSERT(isinf(Distance[1]));
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);

  Context.Weights[EdgeIndex] = (double)-INFINITY;
  ASSERT_X(LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0},
                               WeightFunction, (void *)&Context));
  ASSERT(isinf(Distance[1]));
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);

  Context.Weights[EdgeIndex] = (double)2.0;
  ASSERT_X(LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0},
                               WeightFunction, (void *)&Context));
  ASSERT(fabs(Distance[1] - (double)2.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[1] == 0);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPDijkstraAndBellmanFordOnNegativeWeight) {
  LUGA2_GraphWorkspace      *DijkstraWorkspace = NULL;
  LUGA2_GraphWorkspace      *BellmanWorkspace  = NULL;
  LUGA2_GraphSupport        *Support           = NULL;
  LUGA2_GraphSupportBuilder *Builder           = NULL;
  CustomContext              Context           = {0};
  size_t                     EdgeIndex;
  bool                       NegativeCycles;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;

  /*
      A --(-1)--> B --1--> C
      A -------5----------> C

      The signed edge has no place in Dijkstra, which rejects the run, while
      Bellman-Ford prices it: one context, two answers.
  */

  Builder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)-1.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)5.0;

  DijkstraWorkspace = LUGA2_NewGraphWorkspace(3);
  ASSERT_X(DijkstraWorkspace);
  ASSERT(!LUGA2_GraphDijkstra(DijkstraWorkspace, Support, 1,
                              (const size_t[]){0}, WeightFunction,
                              (void *)&Context));

  BellmanWorkspace = LUGA2_NewGraphWorkspace(3);
  ASSERT_X(BellmanWorkspace);
  ASSERT(LUGA2_GraphBellmanFord(BellmanWorkspace, Support, 1,
                                (const size_t[]){0}, WeightFunction,
                                (void *)&Context, &NegativeCycles));
  ASSERT(!NegativeCycles);
  ASSERT(Distance =
             (const double *)LUGA2_GraphWorkspaceGetDistance(BellmanWorkspace));
  ASSERT(Parent =
             (const size_t *)LUGA2_GraphWorkspaceGetParent(BellmanWorkspace));
  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)-1.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[2]) < 10 * DBL_EPSILON);
  ASSERT(Parent[1] == 0);
  ASSERT(Parent[2] == 1);

  LUGA2_FreeGraphWorkspace(&DijkstraWorkspace);
  ASSERT_X(!DijkstraWorkspace);
  LUGA2_FreeGraphWorkspace(&BellmanWorkspace);
  ASSERT_X(!BellmanWorkspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPDijkstraIgnoresUnreadNegativeWeight) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     EdgeIndex;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;

  /*
      A ---3---> B <---(-3)--- C

      A weight is read only when the search expands the vertex it leaves, and
      nothing reaches C from A: the signed edge is never read, so the run
      succeeds and that edge prices no path.
  */

  Builder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 1));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)-3.0;

  Workspace = LUGA2_NewGraphWorkspace(3);
  ASSERT_X(Workspace);

  ASSERT_X(LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0},
                               WeightFunction, (void *)&Context));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)3.0) < 10 * DBL_EPSILON);
  ASSERT(isinf(Distance[2]));
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 0);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPDijkstraReusesLargerWorkspace) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Chain     = NULL;
  LUGA2_GraphSupport        *Subgraph  = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  const double              *Distance  = NULL;

  /*

      The workspace is created from a vertex count alone, before any graph
      exists, and is then reused for a graph that fits in it.

      0 -> 1 -> 2 -> 3 -> 4 -> 5   (six vertices, distances 0 to 5)
      0 -> 2                       (four vertices)

  */

  Workspace = LUGA2_NewGraphWorkspace(6);
  ASSERT_X(Workspace);

  Builder = LUGA2_NewGraphSupportBuilder(6);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 3));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 4));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 4, 5));
  Chain = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Chain);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  ASSERT(LUGA2_GraphDijkstra(Workspace, Chain, 1, (const size_t[]){0}, NULL,
                             NULL));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(fabs(Distance[4] - (double)4.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[5] - (double)5.0) < 10 * DBL_EPSILON);

  // A smaller graph leaves the surplus entries of the larger run untouched.
  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));
  Subgraph = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Subgraph);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  ASSERT(LUGA2_GraphDijkstra(Workspace, Subgraph, 1, (const size_t[]){0}, NULL,
                             NULL));
  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(isinf(Distance[1]));
  ASSERT(fabs(Distance[2] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(isinf(Distance[3]));
  ASSERT(fabs(Distance[4] - (double)4.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[5] - (double)5.0) < 10 * DBL_EPSILON);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Subgraph);
  ASSERT_X(!Subgraph);
  LUGA2_FreeGraphSupport(&Chain);
  ASSERT_X(!Chain);
}

// Every weight is finite, but the second distance leaves the range of the
// type: the saturated candidate relaxes no edge, so that vertex keeps the
// distance and the parent of an unreachable one.
TEST(GRTPDijkstraSaturatingWeights) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     FirstEdgeIndex, SecondEdgeIndex;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;

  /*

      0 --DBL_MAX--> 1 --DBL_MAX--> 2

  */

  Builder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &FirstEdgeIndex));
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 2, &SecondEdgeIndex));
  Context.Weights[FirstEdgeIndex]  = (double)DBL_MAX;
  Context.Weights[SecondEdgeIndex] = (double)DBL_MAX;

  Workspace = LUGA2_NewGraphWorkspace(3);
  ASSERT_X(Workspace);

  ASSERT(LUGA2_GraphDijkstra(Workspace, Support, 1, (const size_t[]){0},
                             WeightFunction, (void *)&Context));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(Distance[1] == DBL_MAX);
  ASSERT(Distance[2] == INFINITY);
  ASSERT(Parent[1] == 0);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

typedef struct _ConcurrentSearch {
  const LUGA2_GraphSupport *Support;
  const double             *Expected;
  size_t                    VertexCount;
  int                       Iterations;
  bool                      Failed;
} ConcurrentSearch;

static void *ConcurrentSearchBody(void *Argument) {
  ConcurrentSearch     *Work = (ConcurrentSearch *)Argument;
  LUGA2_GraphWorkspace *Workspace;
  const double         *Distance;
  size_t                Source = 0;
  size_t                i;
  int                   Iteration;

  Workspace = LUGA2_NewGraphWorkspace(Work->VertexCount);
  if (!Workspace) {
    Work->Failed = true;
    return NULL;
  }
  for (Iteration = 0; Iteration < Work->Iterations; Iteration++) {
    if (!LUGA2_GraphDijkstra(Workspace, Work->Support, 1, &Source, NULL,
                             NULL)) {
      Work->Failed = true;
      break;
    }
    Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace);
    for (i = 0; i < Work->VertexCount; i++) {
      if (fabs(Distance[i] - Work->Expected[i]) >= 1.0e-12) {
        Work->Failed = true;
        break;
      }
    }
    if (Work->Failed) {
      break;
    }
  }
  LUGA2_FreeGraphWorkspace(&Workspace);
  return NULL;
}

TEST(GRTPDijkstraConcurrentCalls) {
  LUGA2_GraphSupport        *Support     = NULL;
  LUGA2_GraphSupportBuilder *Builder     = NULL;
  const double               Expected[4] = {0.0, 1.0, 2.0, 3.0};
  enum {
    WorkerCount = 4
  };
  ConcurrentSearch Work[WorkerCount];
  pthread_t        Workers[WorkerCount];
  int              i;

  // The undirected chain 0 - 1 - 2 - 3, read-only for every worker: each call
  // has its own workspace, so concurrent searches agree on the distances.
  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 3));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  for (i = 0; i < WorkerCount; i++) {
    Work[i] = (ConcurrentSearch){.Support     = Support,
                                 .Expected    = Expected,
                                 .VertexCount = 4,
                                 .Iterations  = 256,
                                 .Failed      = false};
    ASSERT_X(
        pthread_create(&Workers[i], NULL, ConcurrentSearchBody, &Work[i]) == 0);
  }
  for (i = 0; i < WorkerCount; i++) {
    ASSERT(pthread_join(Workers[i], NULL) == 0);
    ASSERT(!Work[i].Failed);
  }

  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_SUITE(GRTPDijkstraSuite,
           GRTPDijkstraIsolatedVertices,
           GRTPDijkstraUnitWeightsCycle,
           GRTPDijkstraWeightedCycle,
           GRTPDijkstraWeightedSingleSource,
           GRTPDijkstraWeightedMultiSource,
           GRTPDijkstraRejectsNegativeWeight,
           GRTPDijkstraIgnoresUnreadNegativeWeight,
           GRTPDijkstraNonFiniteWeights,
           GRTPDijkstraAndBellmanFordOnNegativeWeight,
           GRTPDijkstraReusesLargerWorkspace,
           GRTPDijkstraSaturatingWeights,
           GRTPDijkstraConcurrentCalls);

TEST(GRTPBidirectionalIsolatedVertices) {
  LUGA2_GraphWorkspace      *WorkspaceA = NULL;
  LUGA2_GraphWorkspace      *WorkspaceB = NULL;
  LUGA2_GraphSupport        *Support    = NULL;
  LUGA2_GraphSupportBuilder *Builder    = NULL;
  const double              *Distance   = NULL;
  const size_t              *Parent     = NULL;
  size_t                     VerticesInPath;
  double                     ShortestDistance;

  /*

      A      B



      C      D

  */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  WorkspaceA = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(WorkspaceA);
  WorkspaceB = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(WorkspaceB);

  ASSERT(!LUGA2_GraphBidirectionalDijkstra(WorkspaceA, Support, WorkspaceB,
                                           Support, 5, 0, NULL, NULL, NULL,
                                           NULL, NULL));
  ASSERT(!LUGA2_GraphBidirectionalDijkstra(WorkspaceA, Support, WorkspaceB,
                                           Support, 0, 5, NULL, NULL, NULL,
                                           NULL, NULL));
  ASSERT(LUGA2_GraphBidirectionalDijkstra(WorkspaceA, Support, WorkspaceB,
                                          Support, 0, 1, NULL, NULL, NULL, NULL,
                                          NULL));

  ASSERT(Distance =
             (const double *)LUGA2_GraphWorkspaceGetDistance(WorkspaceA));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(WorkspaceA));
  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(isinf(Distance[1]));
  ASSERT(isinf(Distance[2]));
  ASSERT(isinf(Distance[3]));
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);
  ASSERT(Parent[3] == LUGA2_UnreachableVertex);

  ASSERT(Distance =
             (const double *)LUGA2_GraphWorkspaceGetDistance(WorkspaceB));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(WorkspaceB));
  ASSERT(isinf(Distance[0]));
  ASSERT(fabs(Distance[1]) < 10 * DBL_EPSILON);
  ASSERT(isinf(Distance[2]));
  ASSERT(isinf(Distance[3]));
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);
  ASSERT(Parent[3] == LUGA2_UnreachableVertex);

  ASSERT(LUGA2_GraphBidirectionalDijkstra(WorkspaceA, Support, WorkspaceB,
                                          Support, 0, 1, NULL, NULL, NULL,
                                          &VerticesInPath, &ShortestDistance));
  ASSERT(VerticesInPath == 0);
  ASSERT(isinf(ShortestDistance));

  LUGA2_FreeGraphWorkspace(&WorkspaceA);
  ASSERT_X(!WorkspaceA);
  LUGA2_FreeGraphWorkspace(&WorkspaceB);
  ASSERT_X(!WorkspaceB);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBidirectionalUnitWeightsCycle) {
  LUGA2_GraphWorkspace      *WorkspaceA   = NULL;
  LUGA2_GraphWorkspace      *WorkspaceB   = NULL;
  LUGA2_GraphSupport        *Support      = NULL;
  LUGA2_GraphSupportBuilder *Builder      = NULL;
  const double              *Distance     = NULL;
  const size_t              *Parent       = NULL;
  size_t                    *ShortestPath = NULL;
  size_t                     ShortestPathVertexCount;

  /*
         1
      A ---- B
      |      |
    1 |      | 1
      |      |
      C ---- D
         1
  */

  Builder      = LUGA2_NewGraphSupportBuilder(4);
  ShortestPath = (size_t *)malloc(4 * sizeof(size_t));
  ASSERT_X(ShortestPath);
  ASSERT_X(Builder);
  // A.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));
  // B.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 3));
  // C.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 3));
  // D.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  WorkspaceA = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(WorkspaceA);
  WorkspaceB = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(WorkspaceB);

  ASSERT(LUGA2_GraphBidirectionalDijkstra(
      WorkspaceA, Support, WorkspaceB, Support, 0, 3, NULL, NULL, ShortestPath,
      &ShortestPathVertexCount, NULL));

  ASSERT(Distance =
             (const double *)LUGA2_GraphWorkspaceGetDistance(WorkspaceA));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(WorkspaceA));
  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);

  ASSERT(Distance =
             (const double *)LUGA2_GraphWorkspaceGetDistance(WorkspaceB));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(WorkspaceB));
  ASSERT(fabs(Distance[3]) < 10 * DBL_EPSILON);
  ASSERT(Parent[3] == LUGA2_UnreachableVertex);

  ASSERT(ShortestPathVertexCount == 3);
  ASSERT(ShortestPath[0] == 0);
  ASSERT((ShortestPath[1] == 1) || (ShortestPath[1] == 2));
  ASSERT(ShortestPath[2] == 3);

  free(ShortestPath);
  LUGA2_FreeGraphWorkspace(&WorkspaceA);
  ASSERT_X(!WorkspaceA);
  LUGA2_FreeGraphWorkspace(&WorkspaceB);
  ASSERT_X(!WorkspaceB);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBidirectionalDisjointComponents) {
  LUGA2_GraphWorkspace      *WorkspaceA = NULL;
  LUGA2_GraphWorkspace      *WorkspaceB = NULL;
  LUGA2_GraphSupport        *Support    = NULL;
  LUGA2_GraphSupportBuilder *Builder    = NULL;
  const double              *Distance   = NULL;
  const size_t              *Parent     = NULL;
  size_t                     ShortestPathVertexCount;

  /*
         1
      A ---- B

      C ---- D
         1
  */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  // A.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  // B.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  // C.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 3));
  // D.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  WorkspaceA = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(WorkspaceA);
  WorkspaceB = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(WorkspaceB);

  ASSERT(LUGA2_GraphBidirectionalDijkstra(WorkspaceA, Support, WorkspaceB,
                                          Support, 0, 3, NULL, NULL, NULL,
                                          &ShortestPathVertexCount, NULL));

  ASSERT(Distance =
             (const double *)LUGA2_GraphWorkspaceGetDistance(WorkspaceA));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(WorkspaceA));
  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(fabs(Distance[1] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[1] == 0);

  ASSERT(Distance =
             (const double *)LUGA2_GraphWorkspaceGetDistance(WorkspaceB));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(WorkspaceB));
  ASSERT(fabs(Distance[3]) < 10 * DBL_EPSILON);
  ASSERT(Parent[3] == LUGA2_UnreachableVertex);
  ASSERT(fabs(Distance[2] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[2] == 3);

  ASSERT(ShortestPathVertexCount == 0);

  LUGA2_FreeGraphWorkspace(&WorkspaceA);
  ASSERT_X(!WorkspaceA);
  LUGA2_FreeGraphWorkspace(&WorkspaceB);
  ASSERT_X(!WorkspaceB);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBidirectionalRejectsLongerMeeting) {
  LUGA2_GraphWorkspace      *Forward  = NULL;
  LUGA2_GraphWorkspace      *Backward = NULL;
  LUGA2_GraphSupport        *Support  = NULL;
  LUGA2_GraphSupportBuilder *Builder  = NULL;
  CustomContext              Context  = {0};
  size_t                     EdgeIndex;
  size_t                     ShortestPath[4];
  size_t                     ShortestPathVertexCount = 0;
  double                     ShortestDistance        = -1.0;
  const double              *Distance                = NULL;
  const size_t              *Parent                  = NULL;

  /*
            A
          / | \
        3/  |3 \1
        /   |   \
       B -- C    D
          1

      B is the source and A the target: the direct edge costs 3, the detour
      through C costs 4. D hangs off A with weight 1.
  */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  // A.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 3));
  // B.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));
  // C.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 1));
  // D.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 0));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);

  // A.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  // B.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  // C.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  // D.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 3, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;

  Forward = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Forward);
  Backward = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Backward);

  /*
      The searches first meet at A, after 3 units, and then at C, after
      ForwardDistance[C] + BackwardDistance[C] = 4 units. The later rendezvous
      is longer than the one already recorded, so it must be discarded instead
      of widening the answer, and the remaining frontiers must be pruned: their
      smallest priorities already add up to the best distance. D is therefore
      never reached by the forward search.
  */
  ASSERT(LUGA2_GraphBidirectionalDijkstra(
      Forward, Support, Backward, Support, 1, 0, WeightFunction,
      (void *)&Context, ShortestPath, &ShortestPathVertexCount,
      &ShortestDistance));

  ASSERT(ShortestPathVertexCount == 2);
  ASSERT(ShortestPath[0] == 1);
  ASSERT(ShortestPath[1] == 0);
  ASSERT(fabs(ShortestDistance - (double)3.0) < 10 * DBL_EPSILON);

  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Forward));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Forward));
  ASSERT(fabs(Distance[0] - (double)3.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[0] == 1);
  ASSERT(fabs(Distance[1]) < 10 * DBL_EPSILON);
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);
  ASSERT(fabs(Distance[2] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[2] == 1);
  ASSERT(isinf(Distance[3]));
  ASSERT(Parent[3] == LUGA2_UnreachableVertex);

  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Backward));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Backward));
  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(fabs(Distance[1] - (double)3.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[1] == 0);
  ASSERT(fabs(Distance[2] - (double)3.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[2] == 0);
  ASSERT(fabs(Distance[3] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[3] == 0);

  LUGA2_FreeGraphWorkspace(&Forward);
  ASSERT_X(!Forward);
  LUGA2_FreeGraphWorkspace(&Backward);
  ASSERT_X(!Backward);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBidirectionalKeepsFirstMeetingOnTie) {
  LUGA2_GraphWorkspace      *Forward  = NULL;
  LUGA2_GraphWorkspace      *Backward = NULL;
  LUGA2_GraphSupport        *Support  = NULL;
  LUGA2_GraphSupportBuilder *Builder  = NULL;
  CustomContext              Context  = {0};
  size_t                     EdgeIndex;
  size_t                     ShortestPath[4];
  size_t                     ShortestPathVertexCount = 0;
  double                     ShortestDistance        = -1.0;
  const double              *Distance                = NULL;
  const size_t              *Parent                  = NULL;

  /*
            A
          / | \
        3/  |2 \1
        /   |   \
       B -- C    D
          1

      Two routes from B to A cost 3: the direct edge and B - C - A.
  */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  // A.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 3));
  // B.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));
  // C.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 1));
  // D.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 0));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);

  // A.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)2.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  // B.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  // C.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)2.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  // D.
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 3, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;

  Forward = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Forward);
  Backward = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Backward);

  /*
      The first rendezvous is A, at 3 units, and the second one is C, at
      ForwardDistance[C] + BackwardDistance[C] = 3 units as well. Only a
      strictly shorter rendezvous may replace the recorded one, so the answer
      keeps the direct edge instead of switching to the equal-length detour.
  */
  ASSERT(LUGA2_GraphBidirectionalDijkstra(
      Forward, Support, Backward, Support, 1, 0, WeightFunction,
      (void *)&Context, ShortestPath, &ShortestPathVertexCount,
      &ShortestDistance));

  ASSERT(ShortestPathVertexCount == 2);
  ASSERT(ShortestPath[0] == 1);
  ASSERT(ShortestPath[1] == 0);
  ASSERT(fabs(ShortestDistance - (double)3.0) < 10 * DBL_EPSILON);

  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Forward));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Forward));
  ASSERT(fabs(Distance[0] - (double)3.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[0] == 1);
  ASSERT(fabs(Distance[1]) < 10 * DBL_EPSILON);
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);
  ASSERT(fabs(Distance[2] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[2] == 1);
  ASSERT(isinf(Distance[3]));
  ASSERT(Parent[3] == LUGA2_UnreachableVertex);

  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Backward));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Backward));
  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(fabs(Distance[1] - (double)3.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[1] == 0);
  ASSERT(fabs(Distance[2] - (double)2.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[2] == 0);
  ASSERT(fabs(Distance[3] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[3] == 0);

  LUGA2_FreeGraphWorkspace(&Forward);
  ASSERT_X(!Forward);
  LUGA2_FreeGraphWorkspace(&Backward);
  ASSERT_X(!Backward);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBidirectionalRejectsNegativeWeight) {
  LUGA2_GraphWorkspace      *Forward  = NULL;
  LUGA2_GraphWorkspace      *Backward = NULL;
  LUGA2_GraphSupport        *Support  = NULL;
  LUGA2_GraphSupportBuilder *Builder  = NULL;
  CustomContext              Context  = {0};
  size_t                     EdgeIndex;
  size_t                     ShortestPath[2]         = {7, 7};
  size_t                     ShortestPathVertexCount = 42;
  double                     ShortestDistance        = -1.0;

  /*
      A <---(-3)---> B

      Either search reads a negative weight, and the run is rejected without
      writing a single output. With positive weights the same two workspaces
      answer, because a rejected search leaves them reusable.
  */

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)-3.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)-3.0;

  Forward = LUGA2_NewGraphWorkspace(2);
  ASSERT_X(Forward);
  Backward = LUGA2_NewGraphWorkspace(2);
  ASSERT_X(Backward);

  ASSERT(!LUGA2_GraphBidirectionalDijkstra(
      Forward, Support, Backward, Support, 0, 1, WeightFunction,
      (void *)&Context, ShortestPath, &ShortestPathVertexCount,
      &ShortestDistance));
  ASSERT(ShortestPathVertexCount == 42);
  ASSERT(ShortestPath[0] == 7);
  ASSERT(ShortestPath[1] == 7);
  ASSERT(ShortestDistance == -1.0);

  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 0, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;

  ASSERT_X(LUGA2_GraphBidirectionalDijkstra(
      Forward, Support, Backward, Support, 0, 1, WeightFunction,
      (void *)&Context, ShortestPath, &ShortestPathVertexCount,
      &ShortestDistance));

  ASSERT(ShortestPathVertexCount == 2);
  ASSERT(ShortestPath[0] == 0);
  ASSERT(ShortestPath[1] == 1);
  ASSERT(fabs(ShortestDistance - (double)3.0) < 10 * DBL_EPSILON);

  LUGA2_FreeGraphWorkspace(&Forward);
  ASSERT_X(!Forward);
  LUGA2_FreeGraphWorkspace(&Backward);
  ASSERT_X(!Backward);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

typedef struct {
  const LUGA2_GraphSupport *Support;
  double                    Weights[4];
  size_t                    Calls;
  size_t                    ForeignSupportCalls;
  size_t                    MissingEdgeCalls;
} AsymmetricContext;

static double AsymmetricWeightFunction(const LUGA2_GraphSupport *Support,
                                       const size_t              Origin,
                                       const size_t              Destination,
                                       void                     *UserContext) {
  AsymmetricContext *Context = (AsymmetricContext *)UserContext;
  size_t             EdgeIndex;

  Context->Calls++;
  if (Support != Context->Support) {
    Context->ForeignSupportCalls++;
    return (double)0.0;
  }
  if (!LUGA2_GraphSupportGetEdgeIndex(Support, Origin, Destination,
                                      &EdgeIndex)) {
    Context->MissingEdgeCalls++;
    return (double)0.0;
  }
  return Context->Weights[EdgeIndex];
}

TEST(GRTPBidirectionalAsymmetricWeights) {
  LUGA2_GraphWorkspace      *Forward          = NULL;
  LUGA2_GraphWorkspace      *Backward         = NULL;
  LUGA2_GraphSupport        *Support          = NULL;
  LUGA2_GraphSupport        *Transpose        = NULL;
  LUGA2_GraphSupportBuilder *Builder          = NULL;
  LUGA2_GraphSupportBuilder *TransposeBuilder = NULL;
  AsymmetricContext          Context          = {0};
  size_t                     EdgeIndex;
  size_t                     ShortestPath[3]         = {7, 7, 7};
  size_t                     ShortestPathVertexCount = 42;
  double                     ShortestDistance        = -1.0;
  const double              *Distance                = NULL;
  const size_t              *Parent                  = NULL;

  /*

      A --1--> B --3--> C

      The graph is directed and its weights are asymmetric: B -> A is not an
      edge at all, so the transpose has to be built by hand. The backward half
      therefore walks the transpose and prices every reverse edge as the
      forward edge it mirrors: C -> B costs 3 and B -> A costs 1, so the answer
      is 4. A backward half that read the transpose directly would find no
      C -> B edge in the forward table.
  */

  Builder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  // B -> A and C -> B.
  TransposeBuilder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT_X(TransposeBuilder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(TransposeBuilder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(TransposeBuilder, 2, 1));

  Transpose = LUGA2_NewGraphSupport(TransposeBuilder);
  ASSERT_X(Transpose);
  LUGA2_FreeGraphSupportBuilder(&TransposeBuilder);
  ASSERT_X(!TransposeBuilder);

  Context.Support = Support;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)3.0;

  Forward = LUGA2_NewGraphWorkspace(3);
  ASSERT_X(Forward);
  Backward = LUGA2_NewGraphWorkspace(3);
  ASSERT_X(Backward);

  ASSERT_X(LUGA2_GraphBidirectionalDijkstra(
      Forward, Support, Backward, Transpose, 0, 2, AsymmetricWeightFunction,
      (void *)&Context, ShortestPath, &ShortestPathVertexCount,
      &ShortestDistance));

  ASSERT(ShortestPathVertexCount == 3);
  ASSERT(ShortestPath[0] == 0);
  ASSERT(ShortestPath[1] == 1);
  ASSERT(ShortestPath[2] == 2);
  ASSERT(fabs(ShortestDistance - (double)4.0) < 10 * DBL_EPSILON);

  /*
      The backward tree is the one of the transpose, priced forward: C is its
      root, B sits 3 away through the mirrored B -> C, and A is unreachable
      because nothing leaves B once C is settled.
  */
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Backward));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Backward));
  ASSERT(fabs(Distance[2]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)3.0) < 10 * DBL_EPSILON);
  ASSERT(isinf(Distance[0]));
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 2);
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);

  /*
      Every invocation saw the forward support and one of its edges in its
      stored orientation, both searches included.
  */
  ASSERT(Context.Calls > 0);
  ASSERT(Context.ForeignSupportCalls == 0);
  ASSERT(Context.MissingEdgeCalls == 0);

  LUGA2_FreeGraphWorkspace(&Forward);
  ASSERT_X(!Forward);
  LUGA2_FreeGraphWorkspace(&Backward);
  ASSERT_X(!Backward);
  LUGA2_FreeGraphSupport(&Transpose);
  ASSERT_X(!Transpose);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBidirectionalTransposedSupport) {
  LUGA2_GraphWorkspace      *Forward   = NULL;
  LUGA2_GraphWorkspace      *Backward  = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  AsymmetricContext          Context   = {0};
  size_t                     EdgeIndex;
  size_t                     ShortestPath[4]         = {7, 7, 7, 7};
  size_t                     ShortestPathVertexCount = 42;
  double                     ShortestDistance        = -1.0;
  const double              *Distance                = NULL;
  const size_t              *Parent                  = NULL;

  /*

      0 --100--> 1 --1--> 3
      |                   ^
      1                   1
      v                   |
      2 <-----------------+

      The graph is directed and its weights are asymmetric, so the backward
      half has to walk the transpose the utility builds. Handing it the
      forward support as its own transpose is the mistake the pair check
      cannot see: the backward half would expand 3's forward row, price the
      3 -> 2 edge at 1 and report 2, the 0 -> 2 edge plus the 3 -> 2 edge
      read backwards. The transpose prices 3 -> 1 as the mirrored 1 -> 3 and
      2 -> 0 as the mirrored 0 -> 2, so the answer is 0 -> 1 -> 3 at 101.
  */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 3));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT_X(Transpose);
  ASSERT(LUGA2_GraphSupportGetVertexCount(Transpose) == 4);
  ASSERT(LUGA2_GraphSupportGetEdgeCount(Transpose) == 4);
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Transpose, 1, 0, &EdgeIndex));
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Transpose, 2, 3, &EdgeIndex));
  ASSERT(!LUGA2_GraphSupportGetEdgeIndex(Transpose, 0, 1, &EdgeIndex));

  Context.Support = Support;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)100.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 3, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;

  Forward = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Forward);
  Backward = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Backward);

  ASSERT_X(LUGA2_GraphBidirectionalDijkstra(
      Forward, Support, Backward, Transpose, 0, 3, AsymmetricWeightFunction,
      (void *)&Context, ShortestPath, &ShortestPathVertexCount,
      &ShortestDistance));

  ASSERT(ShortestPathVertexCount == 3);
  ASSERT(ShortestPath[0] == 0);
  ASSERT(ShortestPath[1] == 1);
  ASSERT(ShortestPath[2] == 3);
  ASSERT(ShortestPath[3] == 7);
  ASSERT(fabs(ShortestDistance - (double)101.0) < 10 * DBL_EPSILON);

  /*
      The backward tree belongs to the transpose: 3 is its root, 1 sits 1 away
      through the mirrored 1 -> 3, 0 sits 101 away through the mirrored
      0 -> 1, and 2 is unreachable because nothing leaves it towards the
      target.
  */
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Backward));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Backward));
  ASSERT(fabs(Distance[3]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[0] - (double)101.0) < 10 * DBL_EPSILON);
  ASSERT(isinf(Distance[2]));
  ASSERT(Parent[3] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 3);
  ASSERT(Parent[0] == 1);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);

  /*

      Every invocation saw the forward support and one of its edges in its
      stored orientation, both searches included: a backward half that read the
      transpose's row as if it were the forward one would have asked for 2 -> 3
      and counted a missing edge.
  */
  ASSERT(Context.Calls > 0);
  ASSERT(Context.ForeignSupportCalls == 0);
  ASSERT(Context.MissingEdgeCalls == 0);

  LUGA2_FreeGraphWorkspace(&Forward);
  ASSERT_X(!Forward);
  LUGA2_FreeGraphWorkspace(&Backward);
  ASSERT_X(!Backward);
  LUGA2_FreeGraphSupport(&Transpose);
  ASSERT_X(!Transpose);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBidirectionalUnequalWorkspaces) {
  LUGA2_GraphWorkspace      *Forward  = NULL;
  LUGA2_GraphWorkspace      *Backward = NULL;
  LUGA2_GraphSupport        *Support  = NULL;
  LUGA2_GraphSupportBuilder *Builder  = NULL;
  const double              *Distance = NULL;
  size_t                     Path[4];
  size_t                     VerticesInPath;
  double                     ShortestDistance;

  /*

      The undirected chain 0 - 1 - 2 - 3, so that a single support serves both
      searches, with the forward workspace wider than the graph and the
      backward one exactly as wide.

      0 - 1 - 2 - 3

  */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 3));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Forward = LUGA2_NewGraphWorkspace(6);
  ASSERT_X(Forward);
  Backward = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Backward);

  ASSERT(LUGA2_GraphBidirectionalDijkstra(Forward, Support, Backward, Support,
                                          0, 3, NULL, NULL, Path,
                                          &VerticesInPath, &ShortestDistance));

  ASSERT(VerticesInPath == 4);
  ASSERT(Path[0] == 0);
  ASSERT(Path[1] == 1);
  ASSERT(Path[2] == 2);
  ASSERT(Path[3] == 3);
  ASSERT(fabs(ShortestDistance - (double)3.0) < 10 * DBL_EPSILON);

  // Each search reports its tree over the graph it walked.
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Forward));
  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)1.0) < 10 * DBL_EPSILON);

  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Backward));
  ASSERT(fabs(Distance[2] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[3]) < 10 * DBL_EPSILON);

  LUGA2_FreeGraphWorkspace(&Backward);
  ASSERT_X(!Backward);
  LUGA2_FreeGraphWorkspace(&Forward);
  ASSERT_X(!Forward);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBidirectionalSaturatingWeights) {
  LUGA2_GraphWorkspace      *Forward   = NULL;
  LUGA2_GraphWorkspace      *Backward  = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupport        *Transpose = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     FirstEdgeIndex, SecondEdgeIndex;
  size_t                     Path[3] = {99, 99, 99};
  size_t                     VerticesInPath;
  double                     ShortestDistance;

  /*

      0 --DBL_MAX--> 1 --DBL_MAX--> 2

  */

  Builder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &FirstEdgeIndex));
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 2, &SecondEdgeIndex));
  Context.Weights[FirstEdgeIndex]  = (double)DBL_MAX;
  Context.Weights[SecondEdgeIndex] = (double)DBL_MAX;

  Transpose = LUGA2_NewGraphSupportTranspose(Support);
  ASSERT_X(Transpose);

  Forward = LUGA2_NewGraphWorkspace(3);
  ASSERT_X(Forward);
  Backward = LUGA2_NewGraphWorkspace(3);
  ASSERT_X(Backward);

  /* Each half is finite, but the meeting sums two DBL_MAX values: the call
     succeeds with an infinite distance and reports no vertex of a path. */
  ASSERT(LUGA2_GraphBidirectionalDijkstra(
      Forward, Support, Backward, Transpose, 0, 2, WeightFunction,
      (void *)&Context, Path, &VerticesInPath, &ShortestDistance));

  ASSERT(isinf(ShortestDistance));
  ASSERT(ShortestDistance > 0.0);
  ASSERT(VerticesInPath == 0);
  ASSERT(Path[0] == 99);
  ASSERT(Path[1] == 99);
  ASSERT(Path[2] == 99);

  LUGA2_FreeGraphWorkspace(&Backward);
  ASSERT_X(!Backward);
  LUGA2_FreeGraphWorkspace(&Forward);
  ASSERT_X(!Forward);
  LUGA2_FreeGraphSupport(&Transpose);
  ASSERT_X(!Transpose);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_SUITE(GRTPBidirectionalDijkstraSuite,
           GRTPBidirectionalIsolatedVertices,
           GRTPBidirectionalUnitWeightsCycle,
           GRTPBidirectionalDisjointComponents,
           GRTPBidirectionalRejectsLongerMeeting,
           GRTPBidirectionalKeepsFirstMeetingOnTie,
           GRTPBidirectionalRejectsNegativeWeight,
           GRTPBidirectionalAsymmetricWeights,
           GRTPBidirectionalTransposedSupport,
           GRTPBidirectionalUnequalWorkspaces,
           GRTPBidirectionalSaturatingWeights);

TEST(GRTPBellmanFordIsolatedVertices) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  const double              *Distance  = NULL;
  const size_t              *Parent    = NULL;

  /*

      A      B



      C      D

  */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Workspace);

  ASSERT(!LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){8},
                                 NULL, NULL, NULL));
  ASSERT(LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){0},
                                NULL, NULL, NULL));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(isinf(Distance[1]));
  ASSERT(isinf(Distance[2]));
  ASSERT(isinf(Distance[3]));

  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);
  ASSERT(Parent[3] == LUGA2_UnreachableVertex);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBellmanFordUnitWeightsCycle) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  const double              *Distance  = NULL;
  const size_t              *Parent    = NULL;
  bool                       NegativeCycles;

  /*
         1
      A ---- B
      |      |
    1 |      | 1
      |      |
      C ---- D
         1
  */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);
  // A.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 2));
  // B.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 3));
  // C.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 0));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 3));
  // D.
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 3, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Workspace = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Workspace);

  ASSERT(LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){0},
                                NULL, NULL, NULL));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[2] - (double)1.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[3] - (double)2.0) < 10 * DBL_EPSILON);

  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 0);
  ASSERT(Parent[2] == 0);
  ASSERT((Parent[3] == 1) || (Parent[3] == 2));

  ASSERT(LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){0},
                                NULL, NULL, &NegativeCycles));
  ASSERT(!NegativeCycles);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBellmanFordDirectedDisjointComponents) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     EdgeIndex;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;
  bool                       NegativeCycles;

  /*
   *  A --5--> B
   *
   *  C --2--> D
   */

  Builder = LUGA2_NewGraphSupportBuilder(4);
  ASSERT_X(Builder);

  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 3));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);

  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)5.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 3, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)2.0;

  Workspace = LUGA2_NewGraphWorkspace(4);
  ASSERT_X(Workspace);

  ASSERT(LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){0},
                                WeightFunction, (void *)&Context,
                                &NegativeCycles));
  ASSERT(!NegativeCycles);
  Distance = LUGA2_GraphWorkspaceGetDistance(Workspace);
  Parent   = LUGA2_GraphWorkspaceGetParent(Workspace);
  ASSERT(Distance);
  ASSERT(Parent);

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)5.0) < 10 * DBL_EPSILON);
  ASSERT(isinf(Distance[2]));
  ASSERT(isinf(Distance[3]));

  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 0);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);
  ASSERT(Parent[3] == LUGA2_UnreachableVertex);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBellmanFordNegativeCycle) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     EdgeIndex;
  bool                       NegativeCycles;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;

  /*
   *  A --1--> B --(-2)--> C
   *             ^          |
   *             |          |
   *             +---(-2)---+
   */

  Builder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT_X(Builder);

  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 2, 1));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);

  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)1.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 2, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)-2.0;
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 2, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)-2.0;

  Workspace = LUGA2_NewGraphWorkspace(3);
  ASSERT_X(Workspace);

  ASSERT(LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){0},
                                WeightFunction, (void *)&Context,
                                &NegativeCycles));
  ASSERT(NegativeCycles);

  Distance = LUGA2_GraphWorkspaceGetDistance(Workspace);
  Parent   = LUGA2_GraphWorkspaceGetParent(Workspace);
  ASSERT(Distance);
  ASSERT(Parent);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBellmanFordNonFiniteWeights) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     EdgeIndex;
  size_t                     ChainEdgeIndex;
  bool                       NegativeCycles;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;

  /*
      A ---(?)---> B ---1---> C

      A non-finite weight prices no path, and minus infinity is an infinite
      weight rather than a negative one: it leaves the edge unrelaxed, so B
      stays unreachable and C cannot be reached through B either. A finite
      weight then prices the whole chain normally on the same workspace.
  */

  Builder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 2, &ChainEdgeIndex));
  Context.Weights[ChainEdgeIndex] = (double)1.0;

  Workspace = LUGA2_NewGraphWorkspace(3);
  ASSERT_X(Workspace);

  Context.Weights[EdgeIndex] = (double)NAN;
  ASSERT_X(LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){0},
                                  WeightFunction, (void *)&Context,
                                  &NegativeCycles));
  ASSERT(!NegativeCycles);
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));
  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(Distance[1] == INFINITY);
  ASSERT(Distance[2] == INFINITY);
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);

  Context.Weights[EdgeIndex] = (double)INFINITY;
  ASSERT_X(LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){0},
                                  WeightFunction, (void *)&Context,
                                  &NegativeCycles));
  ASSERT(!NegativeCycles);
  ASSERT(Distance[1] == INFINITY);
  ASSERT(Distance[2] == INFINITY);
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);

  Context.Weights[EdgeIndex] = (double)-INFINITY;
  ASSERT_X(LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){0},
                                  WeightFunction, (void *)&Context,
                                  &NegativeCycles));
  ASSERT(!NegativeCycles);
  ASSERT(Distance[1] == INFINITY);
  ASSERT(Distance[2] == INFINITY);
  ASSERT(Parent[1] == LUGA2_UnreachableVertex);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);

  Context.Weights[EdgeIndex] = (double)2.0;
  ASSERT_X(LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){0},
                                  WeightFunction, (void *)&Context,
                                  &NegativeCycles));
  ASSERT(!NegativeCycles);
  ASSERT(fabs(Distance[1] - (double)2.0) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[2] - (double)3.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[1] == 0);
  ASSERT(Parent[2] == 1);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

// A chain of two enormous weights, of either sign: every weight is finite, but
// the distance of the second vertex leaves the range of the type. The saturated
// candidate is discarded, so that vertex stays unreachable, and a negative
// saturation is not mistaken for a negative cycle.
TEST(GRTPBellmanFordSaturatingWeights) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     FirstEdgeIndex, SecondEdgeIndex;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;
  bool                       NegativeCycles;

  /*

      0 --w--> 1 --w--> 2

  */

  Builder = LUGA2_NewGraphSupportBuilder(3);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 1, 2));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &FirstEdgeIndex));
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 1, 2, &SecondEdgeIndex));

  Workspace = LUGA2_NewGraphWorkspace(3);
  ASSERT_X(Workspace);

  Context.Weights[FirstEdgeIndex]  = (double)DBL_MAX;
  Context.Weights[SecondEdgeIndex] = (double)DBL_MAX;
  ASSERT_X(LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){0},
                                  WeightFunction, (void *)&Context,
                                  &NegativeCycles));
  ASSERT(!NegativeCycles);
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));
  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(Distance[1] == DBL_MAX);
  ASSERT(Distance[2] == INFINITY);
  ASSERT(Parent[1] == 0);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);

  Context.Weights[FirstEdgeIndex]  = (double)-DBL_MAX;
  Context.Weights[SecondEdgeIndex] = (double)-DBL_MAX;
  ASSERT_X(LUGA2_GraphBellmanFord(Workspace, Support, 1, (const size_t[]){0},
                                  WeightFunction, (void *)&Context,
                                  &NegativeCycles));
  ASSERT(!NegativeCycles);
  ASSERT(Distance[1] == -DBL_MAX);
  ASSERT(Distance[2] == INFINITY);
  ASSERT(Parent[1] == 0);
  ASSERT(Parent[2] == LUGA2_UnreachableVertex);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST(GRTPBellmanFordMultiOriginNegativeEdge) {
  LUGA2_GraphWorkspace      *Workspace = NULL;
  LUGA2_GraphSupport        *Support   = NULL;
  LUGA2_GraphSupportBuilder *Builder   = NULL;
  CustomContext              Context   = {0};
  size_t                     EdgeIndex;
  const double              *Distance = NULL;
  const size_t              *Parent   = NULL;

  /*
   *  A --(-1)--> B
   */

  Builder = LUGA2_NewGraphSupportBuilder(2);
  ASSERT_X(Builder);
  ASSERT_X(LUGA2_GraphSupportBuilderAddEdge(Builder, 0, 1));

  Support = LUGA2_NewGraphSupport(Builder);
  ASSERT_X(Support);
  LUGA2_FreeGraphSupportBuilder(&Builder);
  ASSERT_X(!Builder);

  Context.EdgeCount = LUGA2_GraphSupportGetEdgeCount(Support);
  ASSERT_X(Context.EdgeCount < MAX_EDGES);
  ASSERT_X(LUGA2_GraphSupportGetEdgeIndex(Support, 0, 1, &EdgeIndex));
  Context.Weights[EdgeIndex] = (double)-1.0;

  Workspace = LUGA2_NewGraphWorkspace(2);
  ASSERT_X(Workspace);

  // Both ends are sources, and the negative edge between them relaxes B
  // through A: B is a source whose predecessor is the other source instead
  // of LUGA2_UnreachableVertex.
  ASSERT(LUGA2_GraphBellmanFord(Workspace, Support, 2, (const size_t[]){0, 1},
                                WeightFunction, (void *)&Context, NULL));
  ASSERT(Distance = (const double *)LUGA2_GraphWorkspaceGetDistance(Workspace));
  ASSERT(Parent = (const size_t *)LUGA2_GraphWorkspaceGetParent(Workspace));

  ASSERT(fabs(Distance[0]) < 10 * DBL_EPSILON);
  ASSERT(fabs(Distance[1] - (double)-1.0) < 10 * DBL_EPSILON);
  ASSERT(Parent[0] == LUGA2_UnreachableVertex);
  ASSERT(Parent[1] == 0);

  LUGA2_FreeGraphWorkspace(&Workspace);
  ASSERT_X(!Workspace);
  LUGA2_FreeGraphSupport(&Support);
  ASSERT_X(!Support);
}

TEST_SUITE(GRTPBellmanFordSuite,
           GRTPBellmanFordIsolatedVertices,
           GRTPBellmanFordUnitWeightsCycle,
           GRTPBellmanFordDirectedDisjointComponents,
           GRTPBellmanFordNegativeCycle,
           GRTPBellmanFordNonFiniteWeights,
           GRTPBellmanFordSaturatingWeights,
           GRTPBellmanFordMultiOriginNegativeEdge);
