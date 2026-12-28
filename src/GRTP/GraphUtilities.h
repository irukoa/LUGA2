#ifndef LUGA2_GraphUtilities_CH
#define LUGA2_GraphUtilities_CH

/**
 * @file GraphUtilities.h
 *
 * @brief Directed graph topologies and shortest-path algorithms on them.
 *
 * @details
 * A LUGA2_GraphSupportBuilder collects the edges of a graph, a
 * LUGA2_GraphSupport freezes them into the immutable form the algorithms walk,
 * and a LUGA2_GraphWorkspace holds the distances and predecessors of one
 * computation, sized once and reused.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Absence of a predecessor, in the parent array of a workspace.
 */
#define LUGA2_UnreachableVertex SIZE_MAX

/**
 * @brief Distance to a vertex no source reaches, infinite and testable with
 * `isinf`.
 */
#define LUGA2_UnreachableDistance INFINITY

/* GRAPH TOPOLOGY */

/**
 * @brief Opaque builder of a directed graph, taken an edge at a time.
 *
 * @details
 * Edges are added and removed until the wanted topology is there, and the
 * builder is then frozen into a LUGA2_GraphSupport, which leaves it as it was.
 *
 * @note
 * The layout is hidden and the object owns its memory; the API below is the
 * only way to it.
 *
 * @see LUGA2_NewGraphSupportBuilder
 */
typedef struct LUGA2_GraphSupportBuilder LUGA2_GraphSupportBuilder;

/**
 * @brief Frees a graph topology builder and sets the pointer to NULL.
 *
 * @param[in,out] BuilderReference
 *     Reference to the builder to free; a NULL reference or a NULL builder is
 *     not an error.
 */
void LUGA2_FreeGraphSupportBuilder(
    LUGA2_GraphSupportBuilder **BuilderReference);

/**
 * @brief Allocates a builder for a graph on VertexCount vertices and no edges.
 *
 * @param[in] VertexCount
 *     Number of vertices, so that identifiers run from 0 to VertexCount - 1.
 *     0 is a rejection.
 *
 * @return
 *     The builder, which the caller owns, or NULL when VertexCount is 0 or the
 *     allocation failed.
 */
LUGA2_GraphSupportBuilder *
LUGA2_NewGraphSupportBuilder(const size_t VertexCount);

/**
 * @brief Adds the directed edge Origin -> Destination to a builder.
 *
 * @param[in,out] Builder
 *     Builder under construction; must not be NULL.
 *
 * @param[in] Origin
 *     Origin vertex, an identifier in [0, VertexCount).
 *
 * @param[in] Destination
 *     Destination vertex, an identifier in [0, VertexCount).
 *
 * @return
 *     true when the edge was added, and false when it was refused: a NULL
 *     Builder, a vertex outside the graph, or an edge which already exists. A
 *     self-loop is not refused, and parallel edges are not representable.
 *
 * @see LUGA2_GraphSupportBuilderRemoveEdge
 */
bool LUGA2_GraphSupportBuilderAddEdge(LUGA2_GraphSupportBuilder *Builder,
                                      const size_t               Origin,
                                      const size_t               Destination);

/**
 * @brief Removes the directed edge Origin -> Destination from a builder.
 *
 * @param[in,out] Builder
 *     Builder under construction; must not be NULL.
 *
 * @param[in] Origin
 *     Origin vertex, an identifier in [0, VertexCount).
 *
 * @param[in] Destination
 *     Destination vertex, an identifier in [0, VertexCount).
 *
 * @return
 *     true when the edge was removed, and false when there was none to remove:
 *     a NULL Builder, a vertex outside the graph, or an edge the builder does
 *     not hold.
 *
 * @see LUGA2_GraphSupportBuilderAddEdge
 */
bool LUGA2_GraphSupportBuilderRemoveEdge(LUGA2_GraphSupportBuilder *Builder,
                                         const size_t               Origin,
                                         const size_t Destination);

/**
 * @brief Returns the number of vertices of a builder.
 *
 * @param[in] Builder
 *     Builder to query.
 *
 * @return
 *     Number of vertices, or 0 when Builder is NULL.
 */
size_t LUGA2_GraphSupportBuilderGetVertexCount(
    const LUGA2_GraphSupportBuilder *Builder);

/**
 * @brief Returns the number of directed edges a builder holds.
 *
 * @param[in] Builder
 *     Builder to query.
 *
 * @return
 *     Number of edges, summed over the vertices, or 0 when Builder is NULL or
 *     the sum overflows.
 */
size_t
LUGA2_GraphSupportBuilderGetEdgeCount(const LUGA2_GraphSupportBuilder *Builder);

/**
 * @brief Returns the number of outgoing neighbors of a vertex in a builder.
 *
 * @param[in] Builder
 *     Builder to query.
 *
 * @param[in] Vertex
 *     Vertex whose outgoing neighbors are counted.
 *
 * @return
 *     Number of edges leaving Vertex, or 0 when Builder is NULL or Vertex is
 *     outside the graph.
 */
size_t LUGA2_GraphSupportBuilderGetNeighborCount(
    const LUGA2_GraphSupportBuilder *Builder,
    const size_t                     Vertex);

/**
 * @brief Returns the outgoing neighbors of a vertex in a builder.
 *
 * @param[in] Builder
 *     Builder to query.
 *
 * @param[in] Vertex
 *     Vertex whose outgoing neighbors are wanted.
 *
 * @return
 *     Pointer to the neighbor identifiers of Vertex, owned by Builder, or NULL
 *     when Builder is NULL, Vertex is outside the graph, or Vertex has no
 *     outgoing neighbors.
 *
 * @note
 * The array is lent: the caller must not modify or free it, it is not sorted,
 * and it does not survive the next change to the builder.
 *
 * @see LUGA2_GraphSupportBuilderGetNeighborCount
 */
const size_t *
LUGA2_GraphSupportBuilderGetNeighbors(const LUGA2_GraphSupportBuilder *Builder,
                                      const size_t                     Vertex);

/**
 * @brief Determines whether a builder holds a directed edge.
 *
 * @param[in] Builder
 *     Builder to query.
 *
 * @param[in] Origin
 *     Origin vertex.
 *
 * @param[in] Destination
 *     Destination vertex.
 *
 * @return
 *     true when Origin -> Destination is an edge of Builder, and false
 *     otherwise, a NULL Builder and a vertex outside the graph included.
 */
bool LUGA2_GraphSupportBuilderHasEdge(const LUGA2_GraphSupportBuilder *Builder,
                                      const size_t                     Origin,
                                      const size_t Destination);

/**
 * @brief Opaque immutable graph topology.
 *
 * @details
 * Holds the connectivity of a directed graph in the form the algorithms walk:
 * the outgoing neighbors of every vertex, sorted ascending, and one identifier
 * per edge which the queries below resolve in both directions.
 *
 * @note
 * The layout is hidden and the object owns its memory; the API below is the
 * only way to it.
 *
 * @see LUGA2_NewGraphSupport
 */
typedef struct LUGA2_GraphSupport LUGA2_GraphSupport;

/**
 * @brief Frees a graph topology and sets the pointer to NULL.
 *
 * @param[in,out] SupportReference
 *     Reference to the support to free; a NULL reference or a NULL support is
 *     not an error.
 */
void LUGA2_FreeGraphSupport(LUGA2_GraphSupport **SupportReference);

/**
 * @brief Builds the immutable graph which a builder describes.
 *
 * @details
 * The neighbor lists of the builder are copied and sorted ascending, which is
 * what makes the edge lookup of LUGA2_GraphSupportGetEdgeIndex() possible.
 *
 * @param[in] Builder
 *     Builder to freeze; must not be NULL.
 *
 * @return
 *     The new support, which the caller owns, or NULL when Builder is NULL or
 *     the allocation failed.
 *
 * @note
 * Builder is left as it was, and the support shares nothing with it: the two
 * may be changed and freed in either order.
 */
LUGA2_GraphSupport *
LUGA2_NewGraphSupport(const LUGA2_GraphSupportBuilder *Builder);

/**
 * @brief Builds the transpose of a graph: the support which holds every edge
 * of Support with its endpoints exchanged.
 *
 * @details
 * The result has the same vertices and the same number of edges as Support,
 * and the edge Origin -> Destination of Support is the edge
 * Destination -> Origin of the result.
 *
 * @param[in] Support
 *     Graph to transpose; must not be NULL.
 *
 * @return
 *     The new support, which the caller owns, or NULL when Support is NULL or
 *     the allocation failed.
 *
 * @note
 * - The result shares nothing with Support: the two may be freed in either
 *   order.
 * - A self-loop is its own transpose.
 *
 * @see LUGA2_NewGraphSupport
 */
LUGA2_GraphSupport *
LUGA2_NewGraphSupportTranspose(const LUGA2_GraphSupport *Support);

/**
 * @brief Returns the number of vertices of a graph.
 *
 * @param[in] Support
 *     Graph to query.
 *
 * @return
 *     Number of vertices, or 0 when Support is NULL.
 */
size_t LUGA2_GraphSupportGetVertexCount(const LUGA2_GraphSupport *Support);

/**
 * @brief Returns the number of directed edges of a graph.
 *
 * @param[in] Support
 *     Graph to query.
 *
 * @return
 *     Number of edges, or 0 when Support is NULL.
 */
size_t LUGA2_GraphSupportGetEdgeCount(const LUGA2_GraphSupport *Support);

/**
 * @brief Returns the number of outgoing neighbors of a vertex.
 *
 * @param[in] Support
 *     Graph to query.
 *
 * @param[in] Vertex
 *     Vertex whose outgoing neighbors are counted.
 *
 * @return
 *     Number of edges leaving Vertex, or 0 when Support is NULL or Vertex is
 *     outside the graph.
 */
size_t LUGA2_GraphSupportGetNeighborCount(const LUGA2_GraphSupport *Support,
                                          const size_t              Vertex);

/**
 * @brief Returns the outgoing neighbors of a vertex, sorted ascending.
 *
 * @param[in] Support
 *     Graph to query.
 *
 * @param[in] Vertex
 *     Vertex whose outgoing neighbors are wanted.
 *
 * @return
 *     Pointer to the neighbor identifiers of Vertex, owned by Support, or NULL
 *     when Support is NULL, Vertex is outside the graph, or Vertex has no
 *     outgoing neighbors.
 *
 * @note
 * The array is lent and read-only: the caller must not modify or free it, and
 * it stays valid for as long as Support does.
 *
 * @see LUGA2_GraphSupportGetNeighborCount
 */
const size_t *LUGA2_GraphSupportGetNeighbors(const LUGA2_GraphSupport *Support,
                                             const size_t              Vertex);

/**
 * @brief Returns the identifier of a directed edge.
 *
 * @details
 * An edge holds an identifier in [0, EdgeCount) which indexes the flattened
 * neighbor lists: it may be used to associate information with the edge, and
 * LUGA2_GraphSupportGetEdgeVertices() resolves it back.
 *
 * @param[in] Support
 *     Graph to query.
 *
 * @param[in] Origin
 *     Origin vertex.
 *
 * @param[in] Destination
 *     Destination vertex.
 *
 * @param[out] EdgeIndex
 *     Receives the identifier of the edge; must not be NULL.
 *
 * @return
 *     true when the edge exists, and false when it does not: a NULL Support or
 *     EdgeIndex, or a vertex outside the graph, is a refusal as well, and
 *     leaves EdgeIndex untouched.
 *
 * @see LUGA2_GraphSupportGetEdgeVertices
 */
bool LUGA2_GraphSupportGetEdgeIndex(const LUGA2_GraphSupport *Support,
                                    const size_t              Origin,
                                    const size_t              Destination,
                                    size_t                   *EdgeIndex);

/**
 * @brief Returns the endpoints of an edge, from its identifier.
 *
 * @details
 * The inverse of LUGA2_GraphSupportGetEdgeIndex().
 *
 * @param[in] Support
 *     Graph to query.
 *
 * @param[in] EdgeIndex
 *     Identifier of the edge, in [0, EdgeCount).
 *
 * @param[out] Origin
 *     Receives the origin vertex; must not be NULL.
 *
 * @param[out] Destination
 *     Receives the destination vertex; must not be NULL.
 *
 * @return
 *     true when EdgeIndex is an identifier of Support, and false when it is
 *     not, or when Support or one of the outputs is NULL.
 *
 * @see LUGA2_GraphSupportGetEdgeIndex
 */
bool LUGA2_GraphSupportGetEdgeVertices(const LUGA2_GraphSupport *Support,
                                       const size_t              EdgeIndex,
                                       size_t                   *Origin,
                                       size_t                   *Destination);

/**
 * @brief Determines whether a graph holds a directed edge.
 *
 * @param[in] Support
 *     Graph to query.
 *
 * @param[in] Origin
 *     Origin vertex.
 *
 * @param[in] Destination
 *     Destination vertex.
 *
 * @return
 *     true when Origin -> Destination is an edge of Support, and false
 *     otherwise, a NULL Support and a vertex outside the graph included.
 *
 * @see LUGA2_GraphSupportGetEdgeIndex
 */
bool LUGA2_GraphSupportHasEdge(const LUGA2_GraphSupport *Support,
                               const size_t              Origin,
                               const size_t              Destination);

/* GRAPH ALGORITHMS */

/**
 * @brief Edge weighting callback used by the graph algorithms.
 *
 * @details
 * Returns the weight of the directed edge (Origin, Destination). The callback
 * only ever prices an edge of Support in its forward orientation.
 *
 * @param[in] Support
 *     Graph the algorithm expands.
 *
 * @param[in] Origin
 *     Origin vertex of the edge, as stored.
 *
 * @param[in] Destination
 *     Destination vertex of the edge, as stored.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim from the algorithm which
 *     invokes the callback. May be NULL.
 *
 * @return
 *     Weight of the edge.
 *
 * @note
 * - A NULL callback is unit weighting, not an error: every edge weighs 1.
 * - UserContext arrives as a mutable `void *`, so the callback may modify the
 *   object it points to.
 */
typedef double LUGA2_GraphWeightFunction(const LUGA2_GraphSupport *Support,
                                         const size_t              Origin,
                                         const size_t              Destination,
                                         void                     *UserContext);

/**
 * @brief Opaque workspace for the shortest-path algorithms.
 *
 * @details
 * A workspace is sized once, for a graph of at most VertexCount vertices, and
 * reused: it holds the heap, the distance array and the predecessor array of
 * one computation, which the next computation on it overwrites.
 *
 * @note
 * - The layout is hidden and the object owns its memory; the arrays it reports
 *   are lent to the caller, not given.
 * - The module keeps no global state, but a workspace is the storage of one
 *   call: concurrent calls are safe provided each call has its own workspace
 *   and the weight function is thread-safe.
 */
typedef struct LUGA2_GraphWorkspace LUGA2_GraphWorkspace;

/**
 * @brief Frees a graph workspace and sets the pointer to NULL.
 *
 * @param[in,out] WorkspaceReference
 *     Reference to the workspace to free; a NULL reference or a NULL workspace
 *     is not an error.
 */
void LUGA2_FreeGraphWorkspace(LUGA2_GraphWorkspace **WorkspaceReference);

/**
 * @brief Allocates a workspace for graphs of at most VertexCount vertices.
 *
 * @param[in] VertexCount
 *     Number of vertices the workspace must hold. 0 is a rejection.
 *
 * @return
 *     The workspace, which the caller owns, or NULL when VertexCount is 0 or
 *     the allocation failed.
 *
 * @note
 * A workspace wider than the graph it is paired with is accepted, and the
 * entries at or beyond that graph's vertex count are neither read nor written.
 *
 * @see LUGA2_GraphWorkspace
 */
LUGA2_GraphWorkspace *LUGA2_NewGraphWorkspace(const size_t VertexCount);

/**
 * @brief Returns the distance array of the most recent computation.
 *
 * @param[in] Workspace
 *     Workspace to read; it must have been the target of an algorithm of the
 *     module.
 *
 * @return
 *     Pointer to the distance array of the workspace, one entry per vertex it
 *     holds, or NULL when Workspace is NULL.
 *
 * @note
 * The array of a fresh workspace is uninitialized, and a vertex the search did
 * not reach holds LUGA2_UnreachableDistance.
 *
 * @see LUGA2_GraphWorkspaceGetParent
 */
const double *
LUGA2_GraphWorkspaceGetDistance(const LUGA2_GraphWorkspace *Workspace);

/**
 * @brief Returns the predecessor array of the most recent computation.
 *
 * @param[in] Workspace
 *     Workspace to read; it must have been the target of an algorithm of the
 *     module.
 *
 * @return
 *     Pointer to the predecessor array of the workspace, one entry per vertex
 *     it holds, or NULL when Workspace is NULL.
 *
 * @note
 * The array of a fresh workspace is uninitialized, a vertex the search did not
 * reach holds LUGA2_UnreachableVertex, and so does every source, except a
 * source that a multi-origin LUGA2_GraphBellmanFord relaxes through another
 * source.
 *
 * @see LUGA2_GraphWorkspaceGetDistance
 */
const size_t *
LUGA2_GraphWorkspaceGetParent(const LUGA2_GraphWorkspace *Workspace);

/**
 * @brief Computes multiple-source shortest paths using Dijkstra's algorithm.
 *
 * @details
 *
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * The length of a shortest path from a source to every vertex, where the
 * length of a path is the sum of the weights of its edges and every weight is
 * non-negative, together with the tree those paths form: each reachable vertex
 * points one edge back along a path of that length.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Label setting. The vertex of smallest tentative distance leaves a binary
 * heap at its final distance, the edges leaving it are relaxed once, and a
 * successful relaxation lowers the neighbour's key in place. Sources start at
 * zero and every other vertex at LUGA2_UnreachableDistance, and the search ends
 * when the smallest key is LUGA2_UnreachableDistance.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * Exact in exact arithmetic: a settled distance is the smallest of the path
 * lengths the relaxations formed, and the settling order makes it the smallest
 * over all paths. There is no tolerance, and the only error is the rounding of
 * at most VertexCount - 1 additions accumulated along a path. A NaN or
 * infinite weight leaves its edge unrelaxed, so that edge prices no path, and
 * a finite negative weight is rejected. Only a finite candidate relaxes; a
 * candidate which goes out of range is discarded.
 *
 * @param[in,out] Workspace
 *     Workspace holding the distance and predecessor arrays; it must hold at
 *     least as many vertices as Support, and a wider one is accepted, its
 *     surplus entries neither read nor written.
 *
 * @param[in] Support
 *     Graph to search.
 *
 * @param[in] SourceCount
 *     Number of vertices in Source. 0 is a rejection.
 *
 * @param[in] Source
 *     Sources of the search, an array of SourceCount identifiers. It must not
 *     be NULL, and a source outside the graph is a rejection.
 *
 * @param[in] WeightFunction
 *     Edge weighting callback. NULL weighs every edge 1.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim to WeightFunction.
 *
 * @return
 *     true when the tree was computed, and false when the call was rejected: a
 *     NULL Workspace, Support or Source, a zero SourceCount, a source outside
 *     the graph, a workspace narrower than the graph, or a finite negative
 *     weight.
 *
 * @note
 * - A call rejected before the search starts leaves the workspace untouched. A
 *   weight is read when the search expands the vertex it leaves, so a finite
 *   negative one stops the run there: the call returns false, and the
 *   workspace keeps a partial tree which the next computation overwrites.
 * - Several shortest-path trees may be optimal, and the one reported is the one
 *   the relaxations built.
 * - The module keeps no global state. Concurrent calls are safe provided
 *   WeightFunction is thread-safe and each call has its own workspace.
 *
 * @see LUGA2_GraphBellmanFord
 */
bool LUGA2_GraphDijkstra(LUGA2_GraphWorkspace     *Workspace,
                         const LUGA2_GraphSupport *Support,
                         const size_t              SourceCount,
                         const size_t              Source[SourceCount],
                         LUGA2_GraphWeightFunction WeightFunction,
                         void                     *UserContext);

/**
 * @brief Computes the shortest path between two vertices using
 * bidirectional Dijkstra's algorithm.
 *
 * @details
 *
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * The length of a shortest path from Source to Target in a directed graph
 * whose weights are non-negative, and one such path. The topology arrives
 * twice: Support as stored, and TransposeSupport holding the same edges
 * reversed, which is what the backward search walks.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Two label-setting searches. The forward frontier grows from Source along
 * Support and records the distance from Source; the backward frontier grows
 * from Target along TransposeSupport and records the distance to Target,
 * because an edge v -> u of the transpose is the edge u -> v of the graph. A
 * reverse edge is priced with its forward orientation, so an asymmetric
 * weighting is read in its true direction. The searches alternate on the
 * smaller frontier key, and a vertex settled by the forward search and reached
 * by the backward one joins two real paths into a Source -> Target path. The
 * run stops when the two smallest frontier keys already add up to the best
 * such meeting, which proves that no shorter path exists, or when either
 * frontier empties, which leaves Target unreachable. The path is rebuilt from
 * the two parent arrays through the best meeting.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * Exact in exact arithmetic and, unlike an iterative method, free of any
 * tolerance: the stopping rule is a proof of optimality for non-negative
 * weights, and the reported distance is a sum of at most VertexCount - 1 edge
 * weights, so the only error is the rounding of the additions. A NaN or
 * infinite weight leaves its edge unrelaxed; a finite negative weight is
 * rejected. Only a finite candidate relaxes; a candidate which goes out of
 * range is discarded.
 *
 * @param[in,out] ForwardWorkspace
 *     Workspace of the forward search; it must hold at least as many vertices
 *     as Support.
 *
 * @param[in] Support
 *     Graph to search, which the forward frontier expands.
 *
 * @param[in,out] BackwardWorkspace
 *     Workspace of the backward search; it must hold at least as many vertices
 *     as TransposeSupport, and it must not be ForwardWorkspace.
 *
 * @param[in] TransposeSupport
 *     Transpose of Support, which the backward frontier expands: the same edges
 *     reversed.
 *
 * @param[in] Source
 *     Source vertex, an identifier in [0, VertexCount).
 *
 * @param[in] Target
 *     Target vertex, an identifier in [0, VertexCount).
 *
 * @param[in] WeightFunction
 *     Edge weighting callback. NULL weighs every edge 1.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim to WeightFunction.
 *
 * @param[out] ShortestPath
 *     Array receiving the vertices of the path, from Source to Target; may be
 *     NULL. A capacity of VertexCount is always enough, and nothing is written
 *     when no path exists.
 *
 * @param[out] ShortestPathVertexCount
 *     Receives the number of vertices written to ShortestPath, or 0 when no
 *     path exists; may be NULL.
 *
 * @param[out] ShortestDistance
 *     Receives the length of the path, or LUGA2_UnreachableDistance when none
 *     exists; may be NULL.
 *
 * @return
 *     true when the search ran, and false when the call was rejected: a NULL
 *     workspace or support, one workspace passed twice, a workspace narrower
 *     than its support, a vertex outside its graph, a transposed pair of the
 *     wrong shape, or a finite negative weight.
 *
 * @note
 * - Support and TransposeSupport must be a transpose pair, because the
 *   backward frontier walks TransposeSupport as stored. Only their vertex and
 *   edge counts are checked, so any other pair of supports of the same shape
 *   is accepted and the results are then undefined.
 * - WeightFunction is always called with Support and with the endpoints of a
 *   forward edge, never with TransposeSupport, so a callback may price an edge
 *   by querying the graph it was written for.
 * - A call rejected before the searches start leaves both workspaces
 *   untouched. A weight is read when a search expands the vertex the forward
 *   edge leaves, so a finite negative one stops the run: the call returns
 *   false, and both workspaces keep a partial tree which the next computation
 *   overwrites.
 * - Several shortest paths may be optimal, and a tie between two meetings of
 *   equal length keeps the one the searches reached first.
 * - Source and Target may name the same vertex: the path is that vertex, the
 *   distance is zero, and both trees are rooted there.
 * - The module keeps no global state. Concurrent calls are safe provided
 *   WeightFunction is thread-safe and each call has its own workspaces.
 *
 * @see LUGA2_GraphDijkstra
 */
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
    double                   *ShortestDistance);

/**
 * @brief Computes multiple-source shortest paths using the Bellman-Ford
 * algorithm.
 *
 * @details
 *
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * The length of a shortest path from a source to every vertex, where the
 * weights may be negative, and the answer to whether a negative-weight cycle is
 * reachable from a source. When one is, no finite shortest path exists from
 * that source and the reported distances are not lengths.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Edge-list relaxation. Every edge is relaxed once per round and a round that
 * changes nothing ends the loop, so at most VertexCount - 1 rounds run; after
 * them every distance is optimal unless a reachable negative cycle exists. A
 * final pass over the edge list performs the verification: a relaxation that
 * still succeeds proves such a cycle.
 *
 * An edge is a flat index, so a round resolves the endpoints of every entry by
 * binary search in the vertex offsets: a round costs EdgeCount * log
 * VertexCount, and a run VertexCount * EdgeCount * log VertexCount.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * Exact in exact arithmetic, with no tolerance and no iteration count beyond
 * the bound above. The only error is the rounding of the sums along a path,
 * which accumulates over at most VertexCount - 1 additions. A NaN or infinite
 * weight leaves its edge unrelaxed, so that edge prices no path, and a
 * negative weight is accepted. Only a finite candidate relaxes: a candidate
 * which goes out of range is discarded, a later negative edge does not recover
 * that path, and a negative cycle beyond that prefix may go undetected.
 *
 * @param[in,out] Workspace
 *     Workspace holding the distance and predecessor arrays; it must hold at
 *     least as many vertices as Support, and a wider one is accepted, its
 *     surplus entries neither read nor written.
 *
 * @param[in] Support
 *     Graph to search.
 *
 * @param[in] SourceCount
 *     Number of vertices in Source. 0 is a rejection.
 *
 * @param[in] Source
 *     Sources of the search, an array of SourceCount identifiers. It must not
 *     be NULL, and a source outside the graph is a rejection.
 *
 * @param[in] WeightFunction
 *     Edge weighting callback. NULL weighs every edge 1.
 *
 * @param[in] UserContext
 *     Caller-defined context, forwarded verbatim to WeightFunction.
 *
 * @param[out] NegativeCycles
 *     Receives whether a negative-weight cycle is reachable from a source; may
 *     be NULL, and then no detection runs.
 *
 * @return
 *     true when the tree was computed, and false when the call was rejected: a
 *     NULL Workspace, Support or Source, a zero SourceCount, a source outside
 *     the graph, or a workspace narrower than the graph.
 *
 * @note
 * - A rejected call leaves the workspace untouched.
 * - A reachable negative-weight cycle is an answer, not a failure: the call
 *   returns true with NegativeCycles set, and the distances it reported are
 *   then not shortest-path lengths.
 * - The detection costs one more traversal of the edge list, it runs only when
 *   NegativeCycles is not NULL, and it reports that a cycle exists rather than
 *   which cycle it is.
 * - A non-finite weight prices no path and leaves its edge unrelaxed, so a
 *   minus infinity is an infinite weight and not a negative one: it is skipped
 *   like a NaN, does not become a distance, and does not signal a negative
 *   cycle.
 * - The module keeps no global state. Concurrent calls are safe provided
 *   WeightFunction is thread-safe and each call has its own workspace.
 *
 * @see LUGA2_GraphDijkstra
 */
bool LUGA2_GraphBellmanFord(LUGA2_GraphWorkspace     *Workspace,
                            const LUGA2_GraphSupport *Support,
                            const size_t              SourceCount,
                            const size_t              Source[SourceCount],
                            LUGA2_GraphWeightFunction WeightFunction,
                            void                     *UserContext,
                            bool                     *NegativeCycles);

#endif
