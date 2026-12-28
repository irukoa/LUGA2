#ifndef LUGA2_MultidimensionalArrayContainers_CH
#define LUGA2_MultidimensionalArrayContainers_CH

#include <stddef.h>

/**
 * @brief Memory layout convention for multidimensional array indexing.
 *
 * @details
 * Specifies how a multidimensional index is mapped to a flat linear
 * index and vice versa.
 *
 * Layout interpretation:
 * - LUGA2_COLUMN_MAJOR:
 *   Consecutive elements of the first dimension are contiguous in memory.
 *   This matches the default layout used by the Fortran language.
 *
 * - LUGA2_ROW_MAJOR:
 *   Consecutive elements of the last dimension are contiguous in memory.
 *   This matches the default layout used by the C language.
 *
 * @note
 * The selected layout affects all index conversion operations performed
 * by the module.
 */
typedef enum {
  LUGA2_COLUMN_MAJOR = 1,
  LUGA2_ROW_MAJOR    = 2
} LUGA2_MACLayout;

/**
 * @brief Opaque multidimensional array container (LUGA2_MAC).
 *
 * @details
 * Stores the metadata required to convert between flat linear indexes and
 * multidimensional indexes.
 *
 * A LUGA2_MAC instance internally maintains:
 * - the number of dimensions (rank),
 * - the size of each dimension (shape),
 * - the total number of addressable elements, and
 * - the selected memory layout convention.
 *
 * @note
 * - The internal structure definition is intentionally hidden from users.
 * - Instances are managed exclusively through the public API.
 * - The object owns any internally allocated memory associated with shape
 *   metadata.
 */
typedef struct LUGA2_MAC LUGA2_MAC;

/**
 * @brief Frees a multidimensional array container (LUGA2_MAC).
 *
 * @details
 * Releases all memory owned by the specified LUGA2_MAC instance, including
 * internally allocated shape metadata. After the call, the containing pointer
 * is set to NULL.
 *
 * @param[in,out] ContainerReference
 *     Reference to the LUGA2_MAC pointer to be freed.
 *
 * @note
 * - Safe to call with NULL.
 * - Safe to call with a pointer containing NULL.
 * - After successful destruction, the pointed object becomes invalid.
 * - The caller must not access the object after this call.
 */
void LUGA2_FreeMAC(LUGA2_MAC **ContainerReference);

/**
 * @brief Allocates and initializes a multidimensional array container
 * (LUGA2_MAC).
 *
 * @details
 * Creates a new LUGA2_MAC instance configured for a multidimensional array
 * of the specified rank, shape, and memory layout.
 *
 * @param[in] Rank
 *     Number of dimensions in the array.
 *
 * @param[in] Shape
 *     Array containing the extent of each dimension.
 *     Must contain exactly Rank elements.
 *
 * @param[in] Layout
 *     Memory layout convention used for index conversion.
 *
 * @return
 *     Pointer to a newly allocated LUGA2_MAC instance on success, or NULL on
 *     failure.
 *
 * @note
 * - The returned object is owned by the caller.
 * - Shape metadata is internally copied and managed by the object.
 * - Rank should be greater than zero.
 */
LUGA2_MAC *LUGA2_NewMAC(const size_t          Rank,
                        const size_t          Shape[Rank],
                        const LUGA2_MACLayout Layout);

/**
 * @brief Returns the rank of a multidimensional array container (LUGA2_MAC).
 *
 * @param[in] Container
 *     Pointer to the LUGA2_MAC instance.
 *
 * @return
 *     Number of dimensions represented by the object.
 *
 * @note
 * - The returned value corresponds to the number of elements in the shape
 *   array.
 */
size_t LUGA2_MACGetRank(const LUGA2_MAC *Container);

/**
 * @brief Returns the shape of a multidimensional array container (LUGA2_MAC).
 *
 * @param[in] Container
 *     Pointer to the LUGA2_MAC instance.
 *
 * @return
 *     Pointer to an internal array containing the extent of each dimension.
 *
 * @note
 * - The returned pointer is owned by the LUGA2_MAC instance.
 * - The caller must not modify or free the returned array.
 * - The array contains exactly LUGA2_MACGetRank(Container) elements.
 *
 * @see LUGA2_MACGetRank
 */
const size_t *LUGA2_MACGetShape(const LUGA2_MAC *Container);

/**
 * @brief Returns the total number of addressable elements of a multidimensional
 * array container (LUGA2_MAC).
 *
 * @details
 * The returned value corresponds to the product of all dimension extents.
 *
 * @param[in] Container
 *     Pointer to the LUGA2_MAC instance.
 *
 * @return
 *     Total number of elements represented by the multidimensional shape.
 */
size_t LUGA2_MACGetElementCount(const LUGA2_MAC *Container);

/**
 * @brief Returns the memory layout convention used by the multidimensional
 * array container (LUGA2_MAC).
 *
 * @param[in] Container
 *     Pointer to the LUGA2_MAC instance.
 *
 * @return
 *     The configured multidimensional memory layout.
 */
LUGA2_MACLayout LUGA2_MACGetLayout(const LUGA2_MAC *Container);

/**
 * @brief Converts a flat linear index into a multidimensional index.
 *
 * @details
 * Computes the multidimensional index corresponding to the specified flat
 * index using the layout convention stored in Container.
 *
 * The resulting index is written into the caller-provided
 * MultidimensionalIndex array.
 *
 * @param[in] Container
 *     Pointer to the LUGA2_MAC instance.
 *
 * @param[in] Rank
 *     Number of dimensions expected in MultidimensionalIndex.
 *
 * @param[in] FlatIndex
 *     Flat linear index to convert.
 *
 * @param[out] MultidimensionalIndex
 *     Caller-owned array receiving the multidimensional index.
 *     Must contain Rank elements.
 *
 * @note
 * - The caller retains ownership of MultidimensionalIndex.
 * - The contents of MultidimensionalIndex are overwritten.
 * - Rank should match the rank stored in LUGA2_MAC.
 * - Behavior is undefined if FlatIndex exceeds the valid element range.
 *
 * @see LUGA2_MACMultidimensionalToFlat
 */
void LUGA2_MACFlatToMultidimensional(const LUGA2_MAC *Container,
                                     const size_t     Rank,
                                     const size_t     FlatIndex,
                                     size_t MultidimensionalIndex[Rank]);

/**
 * @brief Converts a multidimensional index into a flat linear index.
 *
 * @details
 * Computes the flat linear index corresponding to the specified
 * multidimensional index using the layout convention stored in Container.
 *
 * The resulting flat index is written to the caller-provided FlatIndex
 * pointer.
 *
 * @param[in] Container
 *     Pointer to the LUGA2_MAC instance.
 *
 * @param[in] Rank
 *     Number of dimensions represented in MultidimensionalIndex.
 *
 * @param[in] MultidimensionalIndex
 *     Caller-owned array containing a multidimensional index.
 *     Must contain Rank elements.
 *
 * @param[out] FlatIndex
 *     Pointer receiving the computed flat linear index.
 *
 * @note
 * - The caller retains ownership of MultidimensionalIndex.
 * - The contents of FlatIndex are overwritten.
 * - Rank should match the rank stored in LUGA2_MAC.
 * - Behavior is undefined if any index exceeds its corresponding
 *   dimension extent.
 *
 * @see LUGA2_MACFlatToMultidimensional
 */
void LUGA2_MACMultidimensionalToFlat(const LUGA2_MAC *Container,
                                     const size_t     Rank,
                                     const size_t MultidimensionalIndex[Rank],
                                     size_t      *FlatIndex);

#endif
