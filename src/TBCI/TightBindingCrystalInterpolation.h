#ifndef LUGA2_TightBindingCrystalInterpolation_CH
#define LUGA2_TightBindingCrystalInterpolation_CH

#include <complex.h>
#include <stdbool.h>
#include <stddef.h>

/*
 * C size_t arguments reach the Fortran implementation as integer(C_SIZE_T).
 * A value above HUGE(0_C_SIZE_T) arrives as a negative integer and is rejected
 * by LUGA2_TBCrystalHamiltonian and LUGA2_TBCrystalPositionOperator before any
 * array view is formed. See "C size_t arguments" in README.md.
 */

/**
 * @brief Opaque tight-binding crystal.
 *
 * @details
 * Stores the metadata required to represent a tight-binding crystal:
 *
 * - the direct lattice vectors a_l, in length units,
 * - the integer site offsets n_S, in lattice units,
 * - the lattice-resolved Hamiltonian H_{b1,b2}(S), in energy units, and
 * - the lattice-resolved Berry connection A_{b1,b2,c}(S), in length units,
 *
 * where b1 and b2 in [0, BandCount - 1] are band indexes, c in
 * [0, Dimensionality - 1] is a Cartesian component and S in
 * [0, SiteCount - 1] is a lattice translation. The Cartesian position of
 * translation S is
 *
 *     R_S = sum_{l = 0}^{D - 1} a_l * n_S[l].
 *
 * -------------------------------------------------------------------------
 * STORAGE LAYOUT
 * -------------------------------------------------------------------------
 *
 * H_{b1,b2}(S) is stored contiguously as [S][b1][b2] and
 * A_{b1,b2,c}(S) as [S][b1][b2][c], both in LUGA2_COLUMN_MAJOR order: the site
 * indexes run fastest. The accessor functions take
 * the indexes in argument order, not in storage order.
 *
 * Every array is zero-initialized at construction.
 *
 * @note
 * - The internal structure definition is intentionally hidden from users.
 * - Instances are managed exclusively through the public API.
 * - The object owns all internally allocated data.
 * - A physical model requires H_{b1,b2}(S) = conj(H_{b2,b1}(S')) whenever
 * R_{S'} = -R_S.
 *
 * @see LUGA2_NewTBCrystal
 * @see LUGA2_FreeTBCrystal
 */
typedef struct LUGA2_TBCrystal LUGA2_TBCrystal;

/**
 * @brief Frees a tight-binding crystal.
 *
 * @details
 * Releases the direct lattice, the site offsets, the Hamiltonian and the
 * Berry connection storage owned by the specified instance. After the call,
 * the containing pointer is set to NULL.
 *
 * @param[in,out] CrystalReference
 *     Reference to the LUGA2_TBCrystal pointer to be freed.
 *
 * @note
 * - Safe to call with NULL.
 * - Safe to call with a pointer containing NULL.
 * - After successful destruction, the pointed object becomes invalid.
 * - The caller must not access the object after this call.
 *
 * @see LUGA2_NewTBCrystal
 */
void LUGA2_FreeTBCrystal(LUGA2_TBCrystal **CrystalReference);

/**
 * @brief Allocates and initializes a tight-binding crystal.
 *
 * @details
 * Creates a new LUGA2_TBCrystal describing a D-dimensional tight-binding model
 * with SiteCount lattice translations and BandCount bands. Every stored value
 * starts at zero, so the caller must populate the direct lattice, the site
 * offsets, the Hamiltonian blocks and the Berry connection blocks before
 * evaluating k-resolved quantities (see LUGA2_TBCrystalHamiltonian() and
 * LUGA2_TBCrystalPositionOperator()).
 *
 * @param[in] Dimensionality
 *     Number of spatial dimensions D. Must be greater than zero.
 *
 * @param[in] SiteCount
 *     Number of lattice translations (hopping shells). Must be greater than
 *     zero.
 *
 * @param[in] BandCount
 *     Number of bands (orbitals) B per site. Must be greater than zero.
 *
 * @return
 *     Pointer to a newly allocated LUGA2_TBCrystal on success, or NULL on
 *     failure.
 *
 * @note
 * - The returned object is owned by the caller.
 *
 * @see LUGA2_FreeTBCrystal
 * @see LUGA2_TBCrystalSetDirectLatticeVal
 * @see LUGA2_TBCrystalSetSiteVal
 * @see LUGA2_TBCrystalSetTBHamiltonian
 * @see LUGA2_TBCrystalSetTBPositionOperator
 */
LUGA2_TBCrystal *LUGA2_NewTBCrystal(const size_t Dimensionality,
                                    const size_t SiteCount,
                                    const size_t BandCount);

/**
 * @brief Returns the number of spatial dimensions of a crystal.
 *
 * @param[in] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @return
 *     Dimensionality supplied to LUGA2_NewTBCrystal(), or 0 if Crystal is NULL.
 */
size_t LUGA2_TBCrystalGetDimensionality(const LUGA2_TBCrystal *Crystal);

/**
 * @brief Returns the number of lattice sites of a crystal.
 *
 * @param[in] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @return
 *     SiteCount supplied to LUGA2_NewTBCrystal(), or 0 if Crystal is NULL.
 */
size_t LUGA2_TBCrystalGetSiteCount(const LUGA2_TBCrystal *Crystal);

/**
 * @brief Returns the number of bands of a crystal.
 *
 * @param[in] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @return
 *     BandCount supplied to LUGA2_NewTBCrystal(), or 0 if Crystal is NULL.
 */
size_t LUGA2_TBCrystalGetBandCount(const LUGA2_TBCrystal *Crystal);

/**
 * @brief Sets one Cartesian component of one direct lattice vector.
 *
 * @details
 * Stores Val in DirectLattice(ComponentId, VectorId), that is, in the
 * ComponentId-th Cartesian component of the VectorId-th lattice vector.
 *
 * @param[in,out] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @param[in] VectorId
 *     Lattice vector index j, in [0, Dimensionality - 1].
 *
 * @param[in] ComponentId
 *     Cartesian component index c, in [0, Dimensionality - 1].
 *
 * @param[in] Val
 *     Value of the component, in length units.
 *
 * @retval true
 *     The component was stored.
 *
 * @retval false
 *     Crystal is NULL, or one of the indexes is out of range.
 *
 * @see LUGA2_TBCrystalGetDirectLatticeVal
 */
bool LUGA2_TBCrystalSetDirectLatticeVal(LUGA2_TBCrystal *Crystal,
                                        const size_t     VectorId,
                                        const size_t     ComponentId,
                                        const double     Val);

/**
 * @brief Retrieves one Cartesian component of one direct lattice vector.
 *
 * @param[in] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @param[in] VectorId
 *     Lattice vector index j, in [0, Dimensionality - 1].
 *
 * @param[in] ComponentId
 *     Cartesian component index c, in [0, Dimensionality - 1].
 *
 * @param[out] Val
 *     Pointer receiving the component value, in length units.
 *
 * @retval true
 *     The component was retrieved.
 *
 * @retval false
 *     Crystal is NULL, Val is NULL, or one of the indexes is out of range.
 *     Val is not written on failure.
 *
 * @see LUGA2_TBCrystalSetDirectLatticeVal
 */
bool LUGA2_TBCrystalGetDirectLatticeVal(const LUGA2_TBCrystal *Crystal,
                                        const size_t           VectorId,
                                        const size_t           ComponentId,
                                        double                *Val);

/**
 * @brief Sets one lattice offset component of one site.
 *
 * @details
 * Stores the integer Val in SiteCoords(ComponentId, SiteId). Site offsets are
 * expressed in units of the direct lattice vectors: site S sits at
 *
 *     R_S = sum_{j = 0}^{D - 1} SiteCoords(j, S) * a_j.
 *
 * @param[in,out] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @param[in] SiteId
 *     Site index S, in [0, SiteCount - 1].
 *
 * @param[in] ComponentId
 *     Lattice vector index j, in [0, Dimensionality - 1].
 *
 * @param[in] Val
 *     Signed integer offset along a_j.
 *
 * @retval true
 *     The component was stored.
 *
 * @retval false
 *     Crystal is NULL, or one of the indexes is out of range.
 *
 * @see LUGA2_TBCrystalGetSiteVal
 */
bool LUGA2_TBCrystalSetSiteVal(LUGA2_TBCrystal *Crystal,
                               const size_t     SiteId,
                               const size_t     ComponentId,
                               const long int   Val);

/**
 * @brief Retrieves one lattice offset component of one site.
 *
 * @param[in] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @param[in] SiteId
 *     Site index S, in [0, SiteCount - 1].
 *
 * @param[in] ComponentId
 *     Lattice vector index j, in [0, Dimensionality - 1].
 *
 * @param[out] Val
 *     Pointer receiving the signed integer offset along a_j.
 *
 * @retval true
 *     The component was retrieved.
 *
 * @retval false
 *     Crystal is NULL, Val is NULL, or one of the indexes is out of range.
 *     Val is not written on failure.
 *
 * @see LUGA2_TBCrystalSetSiteVal
 */
bool LUGA2_TBCrystalGetSiteVal(const LUGA2_TBCrystal *Crystal,
                               const size_t           SiteId,
                               const size_t           ComponentId,
                               long int              *Val);

/**
 * @brief Sets one band-pair entry of one Hamiltonian block.
 *
 * @details
 * Stores Val in H_{b1,b2}(S), that is, in the (BandId1, BandId2) entry of the
 * B x B block attached to site SiteId. See LUGA2_TBCrystal for the storage
 * layout.
 *
 * @param[in,out] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @param[in] BandId1
 *     Row band index b1, in [0, BandCount - 1].
 *
 * @param[in] BandId2
 *     Column band index b2, in [0, BandCount - 1].
 *
 * @param[in] SiteId
 *     Site index S, in [0, SiteCount - 1].
 *
 * @param[in] Val
 *     Complex matrix element, in energy units.
 *
 * @retval true
 *     The entry was stored.
 *
 * @retval false
 *     Crystal is NULL, or one of the indexes is out of range.
 *
 * @note
 * - The block is not transposed.
 * - Hermiticity is not enforced. A physical model requires
 *   H_{b1,b2}(S) = conj(H_{b2,b1}(S')) whenever R_{S'} = -R_S.
 *
 * @see LUGA2_TBCrystalGetTBHamiltonian
 * @see LUGA2_TBCrystalHamiltonian
 */
bool LUGA2_TBCrystalSetTBHamiltonian(LUGA2_TBCrystal     *Crystal,
                                     const size_t         BandId1,
                                     const size_t         BandId2,
                                     const size_t         SiteId,
                                     const double complex Val);

/**
 * @brief Retrieves one band-pair entry of one Hamiltonian block.
 *
 * @param[in] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @param[in] BandId1
 *     Row band index b1, in [0, BandCount - 1].
 *
 * @param[in] BandId2
 *     Column band index b2, in [0, BandCount - 1].
 *
 * @param[in] SiteId
 *     Site index S, in [0, SiteCount - 1].
 *
 * @param[out] Val
 *     Pointer receiving the complex matrix element, in energy units.
 *
 * @retval true
 *     The entry was retrieved.
 *
 * @retval false
 *     Crystal is NULL, Val is NULL, or one of the indexes is out of range.
 *     Val is not written on failure.
 *
 * @see LUGA2_TBCrystalSetTBHamiltonian
 */
bool LUGA2_TBCrystalGetTBHamiltonian(const LUGA2_TBCrystal *Crystal,
                                     const size_t           BandId1,
                                     const size_t           BandId2,
                                     const size_t           SiteId,
                                     double complex        *Val);

/**
 * @brief Sets one band-pair, Cartesian-component entry of one Berry
 * connection block.
 *
 * @details
 * Stores Val in A_{b1,b2,c}(S), that is, in the (BandId1, BandId2) entry of
 * the ComponentId-th Cartesian block attached to site SiteId. See
 * LUGA2_TBCrystal for the storage layout.
 *
 * @param[in,out] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @param[in] BandId1
 *     Row band index b1, in [0, BandCount - 1].
 *
 * @param[in] BandId2
 *     Column band index b2, in [0, BandCount - 1].
 *
 * @param[in] SiteId
 *     Site index S, in [0, SiteCount - 1].
 *
 * @param[in] ComponentId
 *     Cartesian component index c, in [0, Dimensionality - 1].
 *
 * @param[in] Val
 *     Complex matrix element, in length units.
 *
 * @retval true
 *     The entry was stored.
 *
 * @retval false
 *     Crystal is NULL, or one of the indexes is out of range.
 *
 * @note
 * - As for the Hamiltonian blocks, no symmetry is enforced.
 *
 * @see LUGA2_TBCrystalGetTBPositionOperator
 * @see LUGA2_TBCrystalPositionOperator
 */
bool LUGA2_TBCrystalSetTBPositionOperator(LUGA2_TBCrystal     *Crystal,
                                          const size_t         BandId1,
                                          const size_t         BandId2,
                                          const size_t         SiteId,
                                          const size_t         ComponentId,
                                          const double complex Val);

/**
 * @brief Retrieves one band-pair, Cartesian-component entry of one Berry
 * connection block.
 *
 * @param[in] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @param[in] BandId1
 *     Row band index b1, in [0, BandCount - 1].
 *
 * @param[in] BandId2
 *     Column band index b2, in [0, BandCount - 1].
 *
 * @param[in] SiteId
 *     Site index S, in [0, SiteCount - 1].
 *
 * @param[in] ComponentId
 *     Cartesian component index c, in [0, Dimensionality - 1].
 *
 * @param[out] Val
 *     Pointer receiving the complex matrix element, in length units.
 *
 * @retval true
 *     The entry was retrieved.
 *
 * @retval false
 *     Crystal is NULL, Val is NULL, or one of the indexes is out of range.
 *     Val is not written on failure.
 *
 * @see LUGA2_TBCrystalSetTBPositionOperator
 */
bool LUGA2_TBCrystalGetTBPositionOperator(const LUGA2_TBCrystal *Crystal,
                                          const size_t           BandId1,
                                          const size_t           BandId2,
                                          const size_t           SiteId,
                                          const size_t           ComponentId,
                                          double complex        *Val);

/**
 * @brief Evaluates the Derivative-th Cartesian k-derivative of the Bloch
 * Hamiltonian at a reciprocal-space point.
 *
 * @details
 * The routine evaluates:
 *
 *     d^m H(k) / dk^m =
 *     d^m/dk^m sum_S H_{b1,b2}(S) * exp(i * k * R_S),
 *
 * in units of energy * length^m for m = Derivative, where H_{b1,b2}(S) is the
 * stored Hamiltonian block (see LUGA2_TBCrystal). Here
 *
 *     k = sum_{j = 0}^{D - 1} KPoint[j] * b_j,
 *     b_j . a_l = 2 * pi * delta_jl,
 *
 * so KPoint holds the dimensionless coordinates of k in the reciprocal
 * lattice basis. KPoint is conventionally restricted to [-0.5, 0.5] in every
 * direction (reduced zone); any real value is accepted, since the exact phase
 * is periodic in every KPoint[j] with period 1.
 *
 * Derivative = 0 reduces the expression to H(k) itself.
 *
 * -------------------------------------------------------------------------
 * ARRAY LAYOUT
 * -------------------------------------------------------------------------
 *
 * ArrayShape receives the shape of Array, which is
 *
 *     ArrayShape[0]     = BandCount,
 *     ArrayShape[1]     = BandCount,
 *     ArrayShape[2 + t] = Dimensionality,   t = 0, ..., Derivative - 1,
 *
 * so the result is a (Derivative + 2)-ranked array with
 *
 *     ArraySize = BandCount^2 * Dimensionality^Derivative
 *
 * elements. The layout is LUGA2_COLUMN_MAJOR: the first index is
 * contiguous. The result carries units of energy * length^Derivative.
 *
 * @param[in] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @param[in] Dimensionality
 *     Number of components in KPoint. Must equal the dimensionality of
 *     Crystal.
 *
 * @param[in] KPoint
 *     Reciprocal-space point in relative coordinates, with Dimensionality
 *     elements. Must not be NULL.
 *
 * @param[in] Derivative
 *     Derivative order m.
 *
 * @param[in] ArraySize
 *     Number of elements in Array. Must equal
 *     BandCount^2 * Dimensionality^Derivative.
 *
 * @param[out] Array
 *     Caller-owned array receiving the derivative, with ArraySize elements.
 *     Must not be NULL.
 *
 * @param[in] ArrayShapeSize
 *     Number of elements in ArrayShape. Must equal Derivative + 2.
 *
 * @param[out] ArrayShape
 *     Caller-owned array receiving the shape of Array, with ArrayShapeSize
 *     elements. Must not be NULL.
 *
 * @retval true
 *     Array and ArrayShape were filled.
 *
 * @retval false
 *     The evaluation was rejected. Rejection covers a NULL Crystal, a NULL
 *     KPoint, Array or ArrayShape, a Dimensionality mismatch, an
 *     ArrayShapeSize other than Derivative + 2, an ArraySize other than
 *     BandCount^2 * Dimensionality^Derivative, an overflow of Derivative + 2,
 *     an overflow of BandCount^2 * Dimensionality^Derivative and a failed
 *     allocation of the working storage. Array and ArrayShape are left in an
 *     unspecified state.
 *
 * @note
 * - The routine performs no Brillouin-zone folding, no hermitization and no
 *   symmetrization of the supplied blocks.
 * - The cost is O(BandCount^2 * Dimensionality^Derivative * SiteCount *
 *   (Derivative + 1)): each element multiplies Derivative Cartesian offsets
 *   per site.
 * - Working storage is O(SiteCount * (Dimensionality + 2) + Derivative + 2)
 *   on the heap, allocated per call and released before it returns. A failed
 *   allocation is reported through the return value.
 * - The routine keeps no state; concurrent calls are safe.
 * - Neither the stored values nor KPoint are checked for finiteness, and a
 *   successful return does not certify a finite result: the caller supplies
 *   finite inputs whose phases, products and sums are representable. A finite
 *   KPoint can still overflow its phase.
 * - A degenerate direct lattice is not detected: the phases come from the
 *   coefficients of KPoint, so distinct KPoint may describe the same
 *   Cartesian k.
 */
bool LUGA2_TBCrystalHamiltonian(const LUGA2_TBCrystal *Crystal,
                                const size_t           Dimensionality,
                                const double           KPoint[Dimensionality],
                                const size_t           Derivative,
                                const size_t           ArraySize,
                                double complex         Array[ArraySize],
                                const size_t           ArrayShapeSize,
                                size_t ArrayShape[ArrayShapeSize]);

/**
 * @brief Evaluates the Derivative-th Cartesian k-derivative of the Bloch
 * Berry connection at a reciprocal-space point.
 *
 * @details
 * The routine evaluates:
 *
 *     d^m A_c(k) / dk^m =
 *     d^m/dk^m sum_S A_{b1,b2,c}(S) * exp(i * k * R_S),
 *
 * in units of length^(m+1) for m = Derivative, where A_{b1,b2,c}(S) is
 * Cartesian component c of the stored Berry connection (see LUGA2_TBCrystal).
 * Here
 *
 *     k = sum_{j = 0}^{D - 1} KPoint[j] * b_j,
 *     b_j . a_l = 2 * pi * delta_jl,
 *
 * so KPoint holds the dimensionless coordinates of k in the reciprocal
 * lattice basis. KPoint is conventionally restricted to [-0.5, 0.5] in every
 * direction (reduced zone); any real value is accepted, since the exact phase
 * is periodic in every KPoint[j] with period 1.
 *
 * Derivative = 0 reduces the expression to the Berry connection A_c(k)
 * itself.
 *
 * -------------------------------------------------------------------------
 * ARRAY LAYOUT
 * -------------------------------------------------------------------------
 *
 * ArrayShape receives the shape of Array, which is
 *
 *     ArrayShape[0]     = BandCount,
 *     ArrayShape[1]     = BandCount,
 *     ArrayShape[2]     = Dimensionality (cartesian index c),
 *     ArrayShape[3 + t] = Dimensionality,   t = 0, ..., Derivative - 1,
 *
 * so the result is a (Derivative + 3)-ranked array with
 *
 *     ArraySize = BandCount^2 * Dimensionality^(Derivative + 1)
 *
 * elements. The layout is LUGA2_COLUMN_MAJOR: the first index is
 * contiguous. The result carries units of length^(Derivative + 1).
 *
 * @param[in] Crystal
 *     Pointer to the LUGA2_TBCrystal instance.
 *
 * @param[in] Dimensionality
 *     Number of components in KPoint. Must equal the dimensionality of
 *     Crystal.
 *
 * @param[in] KPoint
 *     Reciprocal-space point in relative coordinates, with Dimensionality
 *     elements. Must not be NULL.
 *
 * @param[in] Derivative
 *     Derivative order m.
 *
 * @param[in] ArraySize
 *     Number of elements in Array. Must equal
 *     BandCount^2 * Dimensionality^(Derivative + 1).
 *
 * @param[out] Array
 *     Caller-owned array receiving the derivative, with ArraySize elements.
 *     Must not be NULL.
 *
 * @param[in] ArrayShapeSize
 *     Number of elements in ArrayShape. Must equal Derivative + 3.
 *
 * @param[out] ArrayShape
 *     Caller-owned array receiving the shape of Array, with ArrayShapeSize
 *     elements. Must not be NULL.
 *
 * @retval true
 *     Array and ArrayShape were filled.
 *
 * @retval false
 *     The evaluation was rejected. Rejection covers a NULL Crystal, a NULL
 *     KPoint, Array or ArrayShape, a Dimensionality mismatch, an
 *     ArrayShapeSize other than Derivative + 3, an ArraySize other than
 *     BandCount^2 * Dimensionality^(Derivative + 1), an overflow of
 *     Derivative + 3, an overflow of
 *     BandCount^2 * Dimensionality^(Derivative + 1) and a failed allocation of
 *     the working storage. Array and ArrayShape are left in an unspecified
 *     state.
 *
 * @note
 * - The routine performs no Brillouin-zone folding, no hermitization and no
 *   symmetrization of the supplied blocks.
 * - The cost is O(BandCount^2 * Dimensionality^(Derivative + 1) * SiteCount *
 *   (Derivative + 1)): each element multiplies Derivative Cartesian offsets
 *   per site.
 * - Working storage is O(SiteCount * (Dimensionality + 2) + Derivative + 3)
 *   on the heap, allocated per call and released before it returns. A failed
 *   allocation is reported through the return value.
 * - The routine keeps no state; concurrent calls are safe.
 * - Neither the stored values nor KPoint are checked for finiteness, and a
 *   successful return does not certify a finite result: the caller supplies
 *   finite inputs whose phases, products and sums are representable. A finite
 *   KPoint can still overflow its phase.
 * - A degenerate direct lattice is not detected: the phases come from the
 *   coefficients of KPoint, so distinct KPoint may describe the same
 *   Cartesian k.
 */
bool LUGA2_TBCrystalPositionOperator(const LUGA2_TBCrystal *Crystal,
                                     const size_t           Dimensionality,
                                     const double   KPoint[Dimensionality],
                                     const size_t   Derivative,
                                     const size_t   ArraySize,
                                     double complex Array[ArraySize],
                                     const size_t   ArrayShapeSize,
                                     size_t         ArrayShape[ArrayShapeSize]);

#endif
