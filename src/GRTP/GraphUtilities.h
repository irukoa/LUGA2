#ifndef GraphUtilities_CH
#define GraphUtilities_CH

/**
 * @file GraphUtilities.h
 *
 * @brief Graph topology representation and shortest-path algorithms.
 *
 * @details
 * This module provides:
 *
 * - construction of directed graph topologies,
 * - immutable optimized graph representations,
 * - shortest-path algorithms operating on immutable graphs, and
 * - reusable algorithm workspaces to avoid repeated memory allocations.
 *
 * Graphs are constructed through GraphSupportBuilder and finalized into
 * immutable GraphSupport objects. Once constructed, GraphSupport instances
 * provide efficient access to graph connectivity and are intended for use
 * by graph algorithms such as Dijkstra's algorithm.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Sentinel value representing the absence of a predecessor.
 *
 * @details
 * Used by shortest-path algorithms to indicate that no parent vertex
 * exists for a particular vertex.
 */
#define UnreachableVertex SIZE_MAX

/**
 * @brief Sentinel value representing the distance to an unreachable vertex.
 *
 * @details
 * Used by shortest-path algorithms to indicate that no path from the source
 * vertex exists.
 *
 * @note
 * The value can be passed to `isinf`.
 */
#define UnreachableDistance INFINITY

/* GRAPH TOPOLOGY */

/**
 * @brief Opaque graph topology builder.
 *
 * @details
 * Represents a mutable graph construction object used to incrementally
 * define the topology of a directed graph.
 *
 * A GraphSupportBuilder stores the connectivity information required to
 * construct an immutable GraphSupport instance. Edges may be freely added
 * and removed until the desired topology is obtained.
 *
 * @note
 * - The internal structure definition is intentionally hidden from users.
 * - Instances are managed exclusively through the public API.
 * - The object owns all internally allocated graph construction data.
 *
 * @see GraphSupport
 */
typedef struct GraphSupportBuilder GraphSupportBuilder;

/**
 * @brief Frees a graph topology builder.
 *
 * @details
 * Releases all memory owned by the specified GraphSupportBuilder instance.
 * After the call, the containing pointer is set to NULL.
 *
 * @param[in,out] BuilderReference
 *     Reference to the GraphSupportBuilder pointer to be freed.
 *
 * @note
 * - Safe to call with NULL.
 * - Safe to call with a pointer containing NULL.
 * - After successful destruction, the pointed object becomes invalid.
 * - The caller must not access the object after this call.
 */
void FreeGraphSupportBuilder(GraphSupportBuilder **BuilderReference);

/**
 * @brief Allocates and initializes a graph topology builder.
 *
 * @details
 * Creates a new GraphSupportBuilder capable of representing a directed
 * graph containing the specified number of vertices.
 *
 * Initially, the graph contains no edges. Connectivity may subsequently be
 * modified using GraphSupportBuilderAddEdge() and
 * GraphSupportBuilderRemoveEdge().
 *
 * @param[in] VertexCount
 *     Number of vertices in the graph.
 *
 * @return
 *     Pointer to a newly allocated GraphSupportBuilder on success, or NULL on
 *     failure.
 *
 * @note
 * - The returned object is owned by the caller.
 * - Vertex identifiers range from 0 to VertexCount - 1.
 * - VertexCount should be greater than zero.
 *
 * @see GraphSupportBuilderAddEdge
 * @see GraphSupportBuilderRemoveEdge
 * @see NewGraphSupport
 */
GraphSupportBuilder *NewGraphSupportBuilder(const size_t VertexCount);

/**
 * @brief Adds a directed edge to a graph topology builder.
 *
 * @details
 * Inserts the directed edge Origin -> Destination into the graph under
 * construction.
 *
 * The operation fails if either vertex identifier is invalid or if the
 * specified edge already exists.
 *
 * @param[in,out] Builder
 *     Pointer to the GraphSupportBuilder instance.
 *
 * @param[in] Origin
 *     Origin vertex of the directed edge.
 *
 * @param[in] Destination
 *     Destination vertex of the directed edge.
 *
 * @retval true
 *     The edge was successfully added.
 *
 * @retval false
 *     The edge could not be added.
 *
 * @note
 * - Parallel edges are not permitted.
 * - Self-loops are permitted.
 *
 * @see GraphSupportBuilderRemoveEdge
 */
bool GraphSupportBuilderAddEdge(GraphSupportBuilder *Builder,
                                const size_t         Origin,
                                const size_t         Destination);

/**
 * @brief Removes a directed edge from a graph topology builder.
 *
 * @details
 * Removes the directed edge Origin -> Destination from the graph under
 * construction.
 *
 * The operation fails if either vertex identifier is invalid or if the
 * specified edge does not exist.
 *
 * @param[in,out] Builder
 *     Pointer to the GraphSupportBuilder instance.
 *
 * @param[in] Origin
 *     Origin vertex of the directed edge.
 *
 * @param[in] Destination
 *     Destination vertex of the directed edge.
 *
 * @retval true
 *     The edge was successfully removed.
 *
 * @retval false
 *     The edge could not be removed.
 *
 * @see GraphSupportBuilderAddEdge
 */
bool GraphSupportBuilderRemoveEdge(GraphSupportBuilder *Builder,
                                   const size_t         Origin,
                                   const size_t         Destination);

/**
 * @brief Returns the number of vertices in a graph topology builder.
 *
 * @param[in] Builder
 *     Pointer to the GraphSupportBuilder instance.
 *
 * @return
 *     Number of vertices contained in the builder.
 */
size_t GraphSupportBuilderGetVertexCount(const GraphSupportBuilder *Builder);

/**
 * @brief Returns the total number of directed edges in a graph topology
 * builder.
 *
 * @param[in] Builder
 *     Pointer to the GraphSupportBuilder instance.
 *
 * @return
 *     Total number of directed edges.
 */
size_t GraphSupportBuilderGetEdgeCount(const GraphSupportBuilder *Builder);

/**
 * @brief Returns the number of outgoing neighbors of a vertex in a graph
 * topology builder.
 *
 * @param[in] Builder
 *     Pointer to the GraphSupportBuilder instance.
 *
 * @param[in] Vertex
 *     Vertex whose neighborhood is queried.
 *
 * @return
 *     Number of outgoing neighbors of Vertex.
 */
size_t GraphSupportBuilderGetNeighborCount(const GraphSupportBuilder *Builder,
                                           const size_t               Vertex);

/**
 * @brief Returns the outgoing neighbors of a vertex in a graph topology
 * builder.
 *
 * @param[in] Builder
 *     Pointer to the GraphSupportBuilder instance.
 *
 * @param[in] Vertex
 *     Vertex whose neighborhood is queried.
 *
 * @return
 *     Pointer to an internal array containing the outgoing neighbors of Vertex.
 *
 * @note
 * - The returned pointer is owned by GraphSupportBuilder.
 * - The caller must not modify or free the returned array.
 * - The array contains exactly
 *   GraphSupportBuilderGetNeighborCount(Builder, Vertex) elements.
 *
 * @see GraphSupportBuilderGetNeighborCount
 */
const size_t *
GraphSupportBuilderGetNeighbors(const GraphSupportBuilder *Builder,
                                const size_t               Vertex);

/**
 * @brief Determines whether a directed edge exists in a graph topology
 * builder.
 *
 * @param[in] Builder
 *     Pointer to the GraphSupportBuilder instance.
 *
 * @param[in] Origin
 *     Origin vertex of the directed edge.
 *
 * @param[in] Destination
 *     Destination vertex of the directed edge.
 *
 * @return
 *     true if the edge exists; false otherwise.
 */
bool GraphSupportBuilderHasEdge(const GraphSupportBuilder *Builder,
                                const size_t               Origin,
                                const size_t               Destination);

/**
 * @brief Opaque immutable graph topology representation.
 *
 * @details
 * Stores the connectivity of a directed graph in an internal compact
 * representation optimized for graph algorithm execution.
 *
 * A GraphSupport instance is constructed from a GraphSupportBuilder and
 * provides efficient read-only access to:
 * - the graph topology,
 * - the outgoing neighbors of each vertex,
 * - edge identifiers, and
 * - edge endpoint queries.
 *
 * Once created, the graph topology cannot be modified.
 *
 * @note
 * - The internal representation is intentionally hidden.
 * - Instances are managed exclusively through the public API.
 * - The object owns all internally allocated memory.
 */
typedef struct GraphSupport GraphSupport;

/**
 * @brief Frees an immutable graph topology.
 *
 * @details
 * Releases all memory owned by the specified GraphSupport instance.
 * After the call, the containing pointer is set to NULL.
 *
 * @param[in,out] SupportReference
 *     Reference to the GraphSupport pointer to be freed.
 *
 * @note
 * - Safe to call with NULL.
 * - Safe to call with a pointer containing NULL.
 * - The caller must not access the object after destruction.
 */
void FreeGraphSupport(GraphSupport **SupportReference);

/**
 * @brief Builds an immutable graph topology from a graph builder.
 *
 * @details
 * Finalizes the graph stored in Builder into an immutable representation
 * optimized for graph traversal and shortest-path algorithms.
 *
 * Neighbor lists are internally sorted in ascending vertex order to enable
 * efficient edge lookup.
 *
 * @param[in] Builder
 *     Graph topology builder.
 *
 * @return
 *     Pointer to a newly allocated GraphSupport instance on success,
 *     or NULL on failure.
 *
 * @note
 * - The returned object is owned by the caller.
 * - Builder remains valid after this call.
 * - The graph topology stored in the returned object cannot be modified.
 */
GraphSupport *NewGraphSupport(const GraphSupportBuilder *Builder);

/**
 * @brief Returns the number of vertices in a graph.
 *
 * @param[in] Support
 *     Graph topology.
 *
 * @return
 *     Number of vertices contained in the graph.
 */
size_t GraphSupportGetVertexCount(const GraphSupport *Support);

/**
 * @brief Returns the number of directed edges in a graph.
 *
 * @param[in] Support
 *     Graph topology.
 *
 * @return
 *     Total number of directed edges.
 */
size_t GraphSupportGetEdgeCount(const GraphSupport *Support);

/**
 * @brief Returns the number of outgoing neighbors of a vertex.
 *
 * @param[in] Support
 *     Graph topology.
 *
 * @param[in] Vertex
 *     Vertex whose neighborhood is queried.
 *
 * @return
 *     Number of outgoing neighbors of Vertex.
 */
size_t GraphSupportGetNeighborCount(const GraphSupport *Support,
                                    const size_t        Vertex);

/**
 * @brief Returns the outgoing neighbors of a vertex.
 *
 * @param[in] Support
 *     Graph topology.
 *
 * @param[in] Vertex
 *     Vertex whose neighborhood is queried.
 *
 * @return
 *     Pointer to an internal read-only array containing the outgoing
 *     neighbors of Vertex.
 *
 * @note
 * - The returned pointer is owned by GraphSupport.
 * - The caller must not modify or free the returned array.
 * - The array contains exactly
 *   GraphSupportGetNeighborCount(Support, Vertex) elements.
 *
 * @see GraphSupportGetNeighborCount
 */
const size_t *GraphSupportGetNeighbors(const GraphSupport *Support,
                                       const size_t        Vertex);

/**
 * @brief Returns the internal identifier of a directed edge.
 *
 * @details
 * Each directed edge stored in GraphSupport is assigned a unique internal
 * identifier in the range [0, GraphSupportGetEdgeCount(Support) - 1].
 *
 * This identifier remains stable for the lifetime of the GraphSupport
 * instance and can be used by algorithms that associate information with
 * individual edges.
 *
 * @param[in] Support
 *     Graph topology.
 *
 * @param[in] Origin
 *     Origin vertex.
 *
 * @param[in] Destination
 *     Destination vertex.
 *
 * @param[out] EdgeIndex
 *     Receives the internal edge identifier.
 *
 * @return
 *     true if the edge exists; false otherwise.
 *
 * @see GraphSupportGetEdgeVertices
 */
bool GraphSupportGetEdgeIndex(const GraphSupport *Support,
                              const size_t        Origin,
                              const size_t        Destination,
                              size_t             *EdgeIndex);

/**
 * @brief Returns the endpoints of an edge.
 *
 * @details
 * This function is the inverse operation of
 * GraphSupportGetEdgeIndex().
 *
 * @param[in] Support
 *     Graph topology.
 *
 * @param[in] EdgeIndex
 *     Internal edge identifier.
 *
 * @param[out] Origin
 *     Receives the origin vertex.
 *
 * @param[out] Destination
 *     Receives the destination vertex.
 *
 * @return
 *     true on success; false if EdgeIndex is invalid.
 *
 * @see GraphSupportGetEdgeIndex
 */
bool GraphSupportGetEdgeVertices(const GraphSupport *Support,
                                 const size_t        EdgeIndex,
                                 size_t             *Origin,
                                 size_t             *Destination);

/**
 * @brief Determines whether a directed edge exists.
 *
 * @param[in] Support
 *     Graph topology.
 *
 * @param[in] Origin
 *     Origin vertex.
 *
 * @param[in] Destination
 *     Destination vertex.
 *
 * @return
 *     true if the edge exists; false otherwise.
 *
 * @note
 * This function is equivalent to querying GraphSupportGetEdgeIndex()
 * while ignoring the returned edge identifier.
 *
 * @see GraphSupportGetEdgeIndex
 */
bool GraphSupportHasEdge(const GraphSupport *Support,
                         const size_t        Origin,
                         const size_t        Destination);

/* GRAPH ALGORITHMS */

/**
 * @brief Edge weighting callback used by graph algorithms.
 *
 * @details
 * Computes the weight associated with the directed edge
 * (Origin, Destination).
 *
 * The callback is invoked by graph algorithms whenever the cost of
 * traversing an edge is required.
 *
 * @param[in] Support
 *     Graph topology.
 *
 * @param[in] Origin
 *     Origin vertex.
 *
 * @param[in] Destination
 *     Destination vertex.
 *
 * @param[in] UserContext
 *     Optional caller-defined context forwarded to every callback invocation.
 *
 * @return
 *     Weight associated with the specified directed edge.
 *
 * @note
 * - Passing NULL as the weighting function causes graph algorithms to
 *   assume unit edge weights.
 * - Support is the graph the algorithm was given, and (Origin, Destination)
 *   is one of its edges as stored: the backward half of
 *   GraphBidirectionalDijkstra() swaps the endpoints before calling, so the
 *   callback always prices a forward edge and never sees the transpose.
 * - Dijkstra's algorithm requires every returned weight to be finite and
 *   non-negative.
 * - UserContext is forwarded as a mutable `void *`: the callback may modify
 *   the object it points to, and the algorithm only stores and forwards the
 *   pointer.
 */
typedef double GraphWeightFunction(const GraphSupport *Support,
                                   const size_t        Origin,
                                   const size_t        Destination,
                                   void               *UserContext);

/**
 * @brief Opaque workspace for shortest-path algorithms.
 *
 * @details
 * Stores all temporary and output data required by shortest-path algorithms.
 *
 * A workspace holds storage for a fixed number of vertices and may be reused
 * across graphs of at most that many vertices and across multiple
 * shortest-path computations, avoiding repeated memory allocations.
 *
 * The workspace internally owns all memory required by the algorithm,
 * including distance and predecessor information.
 *
 * @note
 * - The internal representation is intentionally hidden.
 * - Instances are managed exclusively through the public API.
 */
typedef struct GraphWorkspace GraphWorkspace;

/**
 * @brief Frees a graph workspace.
 *
 * @details
 * Releases all memory owned by the specified workspace.
 * After the call, the containing pointer is set to NULL.
 *
 * @param[in,out] WorkspaceReference
 *     Reference to the workspace pointer to be freed.
 *
 * @note
 * - Safe to call with NULL.
 * - Safe to call with a pointer containing NULL.
 */
void FreeGraphWorkspace(GraphWorkspace **WorkspaceReference);

/**
 * @brief Allocates a graph workspace for shortest-path algorithms.
 *
 * @details
 * Allocates all internal memory required to execute shortest-path algorithms
 * on a graph of at most VertexCount vertices.
 *
 * The returned workspace may be reused for multiple shortest-path
 * computations, and for any graph whose support holds at most VertexCount
 * vertices.
 *
 * @param[in] VertexCount
 *     Number of vertices the workspace must be able to hold.
 *
 * @return
 *     Pointer to a newly allocated workspace on success, or NULL on failure.
 *
 * @note
 * - The returned object is owned by the caller.
 * - A zero VertexCount is rejected and returns NULL.
 */
GraphWorkspace *NewGraphWorkspace(const size_t VertexCount);

/**
 * @brief Returns the distance array computed by the most recent execution of
 * shortest path algorithms which take a GraphWorkspace instance as an
 * input.
 *
 * @details
 * The returned array contains one entry per vertex the workspace can hold.
 *
 * Vertices that are unreachable from the selected source have distance
 * UnreachableDistance.
 *
 * Entries at or beyond the vertex count of the graph that produced the
 * distances are left untouched by the algorithm.
 *
 * @param[in] Workspace
 *     Graph workspace.
 *
 * @return
 *     Pointer to the internal distance array.
 *
 * @note
 * - The returned pointer is owned by the workspace.
 * - The caller must not modify or free the returned array.
 */
const double *GraphWorkspaceGetDistance(const GraphWorkspace *Workspace);

/**
 * @brief Returns the predecessor array computed by the most recent execution of
 * shortest path algorithms which take a GraphWorkspace instance as an
 * input.
 *
 * @details
 * For every reachable vertex, the predecessor array stores the previous
 * vertex along one shortest path from the selected source.
 *
 * The source vertex and unreachable vertices contain
 * UnreachableVertex.
 *
 * @param[in] Workspace
 *     Graph workspace.
 *
 * @return
 *     Pointer to the internal predecessor array.
 *
 * @note
 * - The returned pointer is owned by the workspace.
 * - The caller must not modify or free the returned array.
 */
const size_t *GraphWorkspaceGetParent(const GraphWorkspace *Workspace);

/**
 * @brief Computes multiple-source shortest paths using Dijkstra's algorithm.
 *
 * @details
 * Computes the shortest-path tree rooted at the vertices specified in the
 * Source array.
 *
 * Upon successful completion, the workspace contains the shortest-path
 * distance and predecessor arrays, which remain valid until the next
 * execution of the algorithm using the same workspace.
 *
 * If WeightFunction is NULL, every edge is assumed to have unit weight.
 *
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * Compute, for every vertex v, the length delta(s, v) of a shortest path from
 * a source s to v, where the length of a path is the sum of the weights of the
 * edges it traverses and every weight is non-negative. The answer is the
 * shortest-path tree: the predecessor array points from every reachable vertex
 * one edge back along a path of length delta(s, v), and a vertex that no source
 * reaches holds UnreachableDistance.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Label setting with a binary heap. A vertex is extracted at its final
 * distance, every edge leaving it is relaxed once, and a successful relaxation
 * lowers the neighbour's key in place. Sources start at zero and every other
 * vertex at UnreachableDistance; the search ends when the heap empties. Ties
 * between equal keys are broken by the heap, so several shortest-path trees
 * may exist and the one reported is the one the relaxations built.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * Exact in exact arithmetic: a settled distance is the smallest of the path
 * lengths the relaxations formed, and the settling order makes it the smallest
 * over all paths. There is no tolerance and no iteration count; the only error
 * is the rounding of the sums, which accumulates over at most VertexCount - 1
 * additions. A NaN or positive infinite weight leaves its edge unrelaxed, so
 * that edge prices no path, and a negative weight is rejected.
 *
 * @param[in,out] Workspace
 *     Graph workspace.
 *
 * @param[in] Support
 *     Graph topology the workspace must cover.
 *
 * @param[in] SourceCount
 *     Number of vertices in the Source array.
 *
 * @param[in] Source
 *     Array containing source vertices.
 *
 * @param[in] WeightFunction
 *     Edge weighting callback.
 *
 * @param[in] UserContext
 *     Optional caller-defined context forwarded to WeightFunction. The
 *     callback receives it as a mutable `void *`; see GraphWeightFunction().
 *
 * @return
 *     true on success; false if the computation could not be performed.
 *
 * @note
 * Dijkstra's algorithm requires every edge weight to be finite and
 * non-negative. A weight is read only when the search expands the vertex it
 * leaves: a negative one stops the search there, the function returns false,
 * and the workspace is left partially computed though it remains reusable.
 * GraphBellmanFord() accepts signed weights.
 *
 * Workspace must hold at least as many vertices as Support; a larger
 * workspace is accepted, and the entries at or beyond the vertex count of
 * Support are neither read nor written.
 *
 * @see GraphWorkspaceGetDistance
 * @see GraphWorkspaceGetParent
 */
bool GraphDijkstra(GraphWorkspace     *Workspace,
                   const GraphSupport *Support,
                   const size_t        SourceCount,
                   const size_t        Source[SourceCount],
                   GraphWeightFunction WeightFunction,
                   void               *UserContext);

/**
 * @brief Computes the shortest path between two vertices using
 * bidirectional Dijkstra's algorithm.
 *
 * @details
 * Computes the shortest path between Source and Target by simultaneously
 * expanding shortest-path frontiers from both vertices until the optimal
 * meeting point is identified.
 *
 * Upon successful completion, both workspaces contain the corresponding
 * forward and backward shortest-path trees produced during the search.
 *
 * If ShortestPath is not NULL and a path exists, the shortest path is
 * reconstructed and written to the caller-provided array. The array must
 * be large enough to store the complete path. A capacity equal to the
 * number of vertices in the graph is always sufficient.
 *
 * If no path exists between Source and Target:
 * - ShortestDistance, if provided, receives UnreachableDistance.
 * - ShortestPathVertexCount, if provided, receives zero.
 * - No vertices are written to ShortestPath.
 *
 * If WeightFunction is NULL, every edge is assumed to have unit weight.
 *
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * Compute the length delta(Source, Target) of a shortest path from Source to
 * Target in a directed graph whose weights are non-negative, and one such
 * path. The topology arrives twice: Support as stored, and TransposeSupport
 * holding the same edges reversed, which is what the backward search walks.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Two label-setting searches. The forward frontier grows from Source along
 * Support and records delta(Source, v); the backward frontier grows from
 * Target along TransposeSupport and records delta(v, Target), because an edge
 * v -> u of the transpose is the edge u -> v of the graph. Every reverse edge
 * is priced with its forward orientation, so an asymmetric weighting is read
 * in its true direction. The searches alternate on the smaller frontier key,
 * and a vertex both trees have settled is a meeting whose two distances add
 * up to the length of a real Source -> Target path. The run stops when the two
 * smallest frontier keys already add up to the best meeting, which proves that
 * no shorter path exists, or when either frontier empties, which means Target
 * is unreachable. The path is rebuilt from the two parent arrays through the
 * best meeting.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * Exact in exact arithmetic and, unlike an iterative method, free of any
 * tolerance: the stopping rule is a proof of optimality for non-negative
 * weights, and the reported distance is a sum of at most VertexCount - 1 edge
 * weights, so the only error is the rounding of the additions. A tie between
 * two meetings of equal length keeps the one settled first. A NaN or positive
 * infinite weight leaves its edge unrelaxed; a negative weight is rejected.
 *
 * @param[in,out] ForwardWorkspace
 *     Forward search workspace.
 *
 * @param[in] Support
 *     Graph topology the forward search expands.
 *
 * @param[in,out] BackwardWorkspace
 *     Backward search workspace.
 *
 * @param[in] TransposeSupport
 *     Graph topology the backward search expands; the transpose of Support.
 *     Its edges are the reverse of Support's, and each is priced as the
 *     forward edge it mirrors.
 *
 * @param[in] Source
 *     Source vertex.
 *
 * @param[in] Target
 *     Target vertex.
 *
 * @param[in] WeightFunction
 *     Edge weighting callback.
 *
 * @param[in] UserContext
 *     Optional caller-defined context forwarded to WeightFunction. The
 *     callback receives it as a mutable `void *`; see GraphWeightFunction().
 *
 * @param[out] ShortestPath
 *     Optional array receiving the sequence of vertices defining the
 *     shortest path from Source to Target.
 *
 * @param[out] ShortestPathVertexCount
 *     Optional reference receiving the number of vertices written to
 *     ShortestPath.
 *
 * @param[out] ShortestDistance
 *     Optional reference receiving the shortest-path distance.
 *
 * @return
 *     true on success; false if the computation could not be performed.
 *
 * @note
 * - Dijkstra's algorithm requires every edge weight to be finite and
 *   non-negative. A weight is read only when a search expands the vertex the
 *   forward edge leaves, so the forward half reads the edges leaving a settled
 *   vertex and the backward half those entering it: a negative one stops the
 *   run, the function returns false, and both workspaces are left partially
 *   computed though they remain reusable.
 * - GraphBellmanFord() accepts signed weights.
 * - Support and TransposeSupport must be a transpose pair, because the
 *   backward frontier walks TransposeSupport as stored. Only their vertex and
 *   edge counts are checked, so any other pair of supports of the same shape
 *   is accepted and the results are then undefined.
 * - WeightFunction is always called with Support and with the endpoints of a
 *   forward edge, never with TransposeSupport, so a callback may price an edge
 *   by querying the graph it was written for.
 * - Each workspace must hold at least as many vertices as its support; a
 *   larger one is accepted, and the entries at or beyond the vertex count of
 *   the support are neither read nor written.
 *
 * @see GraphWorkspaceGetDistance
 * @see GraphWorkspaceGetParent
 */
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
                                double             *ShortestDistance);

/**
 * @brief Computes multiple-source shortest paths using the Bellman-Ford
 * algorithm.
 *
 * @details
 * Computes the shortest-path tree rooted at the vertices specified in the
 * Source array.
 *
 * Upon successful completion, the workspace contains the shortest-path
 * distance and predecessor arrays, which remain valid until the next
 * execution of the algorithm using the same workspace.
 *
 * If WeightFunction is NULL, every edge is assumed to have unit weight.
 *
 * If NegativeCycles is not NULL, the function performs an additional
 * verification pass after computing the shortest paths to determine whether
 * any reachable negative-weight cycle exists. The result is written to the
 * location pointed to by NegativeCycles.
 *
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * Compute, for every vertex v, the length delta(s, v) of a shortest path from
 * a source s to v, where the weights may be negative, and decide whether a
 * negative-weight cycle is reachable from a source. When one is, no finite
 * shortest path exists from that source and the distances are not an answer.
 *
 * -------------------------------------------------------------------------
 * NUMERICAL METHOD
 * -------------------------------------------------------------------------
 *
 * Edge-list relaxation. Every edge is relaxed once per round and a round that
 * changes nothing ends the loop, so at most VertexCount - 1 rounds run; after
 * them every distance is optimal unless a reachable negative cycle exists. A
 * final pass over the edge list performs the verification: a relaxation that
 * still succeeds proves such a cycle, and the cycle itself is not recovered.
 *
 * -------------------------------------------------------------------------
 * ACCURACY
 * -------------------------------------------------------------------------
 *
 * Exact in exact arithmetic, with no tolerance and no iteration count beyond
 * the bound above. The only error is the rounding of the sums along a path,
 * which accumulates over at most VertexCount - 1 additions. A NaN or positive
 * infinite weight leaves its edge unrelaxed, so that edge prices no path, and
 * a negative weight is accepted. The detection is a single extra pass over the
 * edges, so it reports whether a reachable negative cycle exists, not which
 * cycle it is.
 *
 * @param[in,out] Workspace
 *     Graph workspace.
 *
 * @param[in] Support
 *     Graph topology the workspace must cover.
 *
 * @param[in] SourceCount
 *     Number of vertices in the Source array.
 *
 * @param[in] Source
 *     Array containing source vertices.
 *
 * @param[in] WeightFunction
 *     Edge weighting callback.
 *
 * @param[in] UserContext
 *     Optional caller-defined context forwarded to WeightFunction. The
 *     callback receives it as a mutable `void *`; see GraphWeightFunction().
 *
 * @param[out] NegativeCycles
 *     Optional pointer receiving whether a reachable negative-weight cycle
 *     exists.
 *
 * @return
 *     true on success; false if the computation could not be performed.
 *
 * @note
 * Bellman-Ford supports graphs containing negative-weight edges.
 *
 * If a reachable negative-weight cycle exists, shortest paths are not
 * mathematically well-defined. In this case, NegativeCycles is set to true
 * (when requested), while the function itself still returns true to indicate
 * successful execution.
 *
 * Workspace must hold at least as many vertices as Support; a larger
 * workspace is accepted, and the entries at or beyond the vertex count of
 * Support are neither read nor written.
 *
 * @see GraphWorkspaceGetDistance
 * @see GraphWorkspaceGetParent
 */
bool GraphBellmanFord(GraphWorkspace     *Workspace,
                      const GraphSupport *Support,
                      const size_t        SourceCount,
                      const size_t        Source[SourceCount],
                      GraphWeightFunction WeightFunction,
                      void               *UserContext,
                      bool               *NegativeCycles);

#endif
