#ifndef LUGA2_LapackDeferredWrappers_CH
#define LUGA2_LapackDeferredWrappers_CH

#include <complex.h>
#include <stddef.h>

/*
 * C size_t arguments reach the Fortran implementation as integer(C_SIZE_T).
 * A value above HUGE(0_C_SIZE_T) arrives as a negative integer and is rejected
 * before any array view is formed. The LAPACK-backed routines also reject
 * dimensions above INT32_MAX; LUGA2_DegeneracyGrouping only rejects
 * wrapped/negative values. See "C size_t arguments" in README.md.
 */

/**
 * @brief Computes the minimum of two values.
 *
 * @details
 * Evaluates the arguments (potentially multiple times).
 *
 * @param[in] a
 *     The first value of type size_t to compare.
 *
 * @param[in] b
 *     The second value of type size_t to compare.
 *
 * @return
 *     The smaller value between a and b as a size_t.
 *
 * @note
 * Avoid passing expressions with side effects (e.g., x++).
 */
#define LUGA2_LDW_MIN(a, b) ((a) < (b) ? (a) : (b))

/**
 * @brief Opaque address of a LAPACK ZHEEVD implementation.
 *
 * @details
 * LDW does not link against LAPACK. The caller supplies the address of a
 * Fortran procedure implementing the LAPACK ZHEEVD ABI, and the final
 * application links the chosen LAPACK implementation.
 *
 * @note
 * - The caller must review the ABI contract of the supplied LAPACK
 * implementation.
 * - The interface assumes IEEE-754 binary64 DOUBLE PRECISION and
 *   COMPLEX*16. Double maps to REAL64 and double complex to
 *   complex(REAL64). It also assumes 32-bit INTEGER, as in reference
 *   LAPACK and the usual LP64 builds.
 * - The supplied procedure must be thread-safe if concurrent calls are
 *   intended; LDW itself keeps no global state.
 */
typedef void LUGA2_ZHEEVDSymbol(void);

/**
 * @brief Computes the eigenvalues and eigenvectors of a complex Hermitian
 * matrix. The LAPACK ZHEEVD implementation is supplied by the caller at run
 * time.
 *
 * @details
 *
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * For a complex Hermitian matrix A of order N,
 *
 *     A = A^H,
 *
 * the routine computes
 *
 *     U^H * A * U = diag(W),   U^H * U = I,
 *
 * where W contains the eigenvalues in ascending order and the columns
 * of U are the corresponding orthonormal eigenvectors.
 *
 * The working set is O(Dimension^2).
 *
 * -------------------------------------------------------------------------
 * STORAGE LAYOUT
 * -------------------------------------------------------------------------
 *
 * Inputs and outputs are stored in column-major order:
 *
 *     Matrix(i, j) = Matrix[(i-1) + Dimension * (j-1)].
 *
 * @param[in] Dimension
 *     Order N of the matrix. N >= 0. Values greater than INT32_MAX are
 *     rejected; Dimension = 0 is a valid no-op.
 *
 * @param[in] Matrix
 *     Input N-by-N complex Hermitian matrix in column-major order. Matrix is
 *     not modified. Must not overlap Unitary, Eigenvalues, or Info.
 *
 * @param[out] Unitary
 *     Output N-by-N unitary matrix in column-major order. Column j is the
 *     orthonormal eigenvector associated with Eigenvalues[j]. The array is
 *     overwritten.
 *
 * @param[out] Eigenvalues
 *     Optional output array of N eigenvalues in ascending order. May be
 *     NULL, in which case the eigenvalues are not returned.
 *
 * @param[in] ZHEEVDProcedure
 *     Address of a Fortran LAPACK ZHEEVD implementation. See
 *     LUGA2_ZHEEVDSymbol. Must not be NULL.
 *
 * @param[out] Info
 *     Status code returned by LAPACK. 0 on success. A nonzero status from
 *     the workspace query or from the computational call is propagated
 *     unchanged. If Dimension > INT32_MAX, Info is set to INT32_MAX. If
 *     Dimension == 0, Info is 0.
 *
 * @note
 * - All pointer arguments are required and must be non-NULL, except
 *   Eigenvalues, which may be NULL.
 * - Matrix, Unitary, Eigenvalues, and Info must not overlap.
 * - The caller is responsible for the ABI contract of the supplied
 *   symbol: Fortran symbol and calling convention.
 * - LDW has no global state. Concurrent calls are safe provided the
 *   supplied ZHEEVD implementation is thread-safe.
 *
 * @see LUGA2_ZHEEVDSymbol
 */
void LUGA2_HermitianEigendecomposition(
    const size_t         Dimension,
    const double complex Matrix[Dimension * Dimension],
    double complex       Unitary[Dimension * Dimension],
    double               Eigenvalues[Dimension],
    LUGA2_ZHEEVDSymbol   ZHEEVDProcedure,
    int                 *Info);

/**
 * @brief Opaque address of a LAPACK ZGEES implementation.
 *
 * @details
 * LDW does not link against LAPACK. The caller supplies the address of a
 * Fortran procedure implementing the LAPACK ZGEES ABI, and the final
 * application links the chosen LAPACK implementation.
 *
 * @note
 * - The caller must review the ABI contract of the supplied LAPACK
 * implementation.
 * - The interface assumes IEEE-754 binary64 DOUBLE PRECISION and
 *   COMPLEX*16. Double maps to REAL64 and double complex to
 *   complex(REAL64). It also assumes 32-bit INTEGER, and 32-bit LOGICAL as in
 *   reference LAPACK and the usual LP64 builds.
 * - The supplied procedure must be thread-safe if concurrent calls are
 *   intended; LDW itself keeps no global state.
 */
typedef void LUGA2_ZGEESSymbol(void);

/**
 * @brief Computes the Schur form and eigenvectors of a complex
 * matrix. The LAPACK ZGEES implementation is supplied by the caller at run
 * time.
 *
 * @details
 *
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * For a complex matrix A of order N, the routine computes
 *
 *     U^H * A * U = S,   U^H * U = I,
 *
 * where S is the upper triangular Schur form, and the columns
 * of U are the corresponding orthonormal eigenvectors.
 *
 * The working set is O(Dimension^2).
 *
 * -------------------------------------------------------------------------
 * STORAGE LAYOUT
 * -------------------------------------------------------------------------
 *
 * Inputs and outputs are stored in column-major order:
 *
 *     Matrix(i, j) = Matrix[(i-1) + Dimension * (j-1)].
 *
 * @param[in] Dimension
 *     Order N of the matrix. N >= 0. Values greater than INT32_MAX are
 *     rejected; Dimension = 0 is a valid no-op.
 *
 * @param[in] Matrix
 *     Input N-by-N complex matrix in column-major order. Matrix is
 *     not modified. Must not overlap Unitary, SchurForm, or Info.
 *
 * @param[out] Unitary
 *     Output N-by-N unitary matrix in column-major order. Column j is the
 *     orthonormal eigenvector associated with SchurForm(j, j). The array is
 *     overwritten.
 *
 * @param[out] SchurForm
 *     Optional output N-by-N upper triangular matrix in column-major order.
 *     Contains the Schur form of Matrix. The array is overwritten. May be NULL,
 *     in which case the Schur form is not returned.
 *
 * @param[in] ZGEESProcedure
 *     Address of a Fortran LAPACK ZGEES implementation. See
 *     LUGA2_ZGEESSymbol. Must not be NULL.
 *
 * @param[out] Info
 *     Status code returned by LAPACK. 0 on success. A nonzero status from
 *     the workspace query or from the computational call is propagated
 *     unchanged. If Dimension > INT32_MAX, Info is set to INT32_MAX. If
 *     Dimension == 0, Info is 0.
 *
 * @note
 * - All pointer arguments are required and must be non-NULL, except
 *   SchurForm, which may be NULL.
 * - Matrix, Unitary, SchurForm, and Info must not overlap.
 * - The caller is responsible for the ABI contract of the supplied
 *   symbol: Fortran symbol and calling convention.
 * - LDW has no global state. Concurrent calls are safe provided the
 *   supplied ZGEES implementation is thread-safe.
 *
 * @see LUGA2_ZGEESSymbol
 */
void LUGA2_SchurDecomposition(const size_t Dimension,
                              const double complex
                                             Matrix[Dimension * Dimension],
                              double complex Unitary[Dimension * Dimension],
                              double complex SchurForm[Dimension * Dimension],
                              LUGA2_ZGEESSymbol ZGEESProcedure,
                              int              *Info);

/**
 * @brief Opaque address of a LAPACK ZGESDD implementation.
 *
 * @details
 * LDW does not link against LAPACK. The caller supplies the address of a
 * Fortran procedure implementing the LAPACK ZGESDD ABI, and the final
 * application links the chosen LAPACK implementation.
 *
 * @note
 * - The caller must review the ABI contract of the supplied LAPACK
 * implementation.
 * - The interface assumes IEEE-754 binary64 DOUBLE PRECISION and
 *   COMPLEX*16. Double maps to REAL64 and double complex to
 *   complex(REAL64). It also assumes 32-bit INTEGER as in
 * reference LAPACK and the usual LP64 builds.
 * - The supplied procedure must be thread-safe if concurrent calls are
 *   intended; LDW itself keeps no global state.
 */
typedef void LUGA2_ZGESDDSymbol(void);

/**
 * @brief Computes the singular value decomposition of a complex matrix.
 * The LAPACK ZGESDD implementation is supplied by the caller at run
 * time.
 *
 * @details
 *
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * For a complex Rows-by-Columns matrix A, the routine computes
 *
 *     U^H * A * V = diag(S),   U^H * U = I, V^H * V = I,
 *
 * where S contains the singular values in ascending order, and the columns
 * of U and V are the corresponding orthonormal left and right singular
 * vectors. For j = 1 .. min(Rows, Columns), SingularValues[j-1] pairs
 * with column j of UnitaryU and row j of UnitaryVH; the remaining columns
 * of U and V complete the orthonormal bases.
 *
 * The working set is O(Rows^2 + Columns^2).
 *
 * -------------------------------------------------------------------------
 * STORAGE LAYOUT
 * -------------------------------------------------------------------------
 *
 * Inputs and outputs are stored in column-major order:
 *
 *     Matrix(i, j) = Matrix[(i-1) + Rows * (j-1)].
 *
 * @param[in] Rows
 *     Number of rows of the matrix. Rows >= 0. Values greater than
 *     INT32_MAX are rejected; Rows = 0 is a valid no-op.
 *
 * @param[in] Columns
 *     Number of columns of the matrix. Columns >= 0. Values greater than
 *     INT32_MAX are rejected; Columns = 0 is a valid no-op.
 *
 * @param[in] Matrix
 *     Input Rows-by-Columns complex matrix in column-major order.
 *     Matrix is not modified. Must not overlap UnitaryU, SingularValues,
 *     UnitaryVH, or Info.
 *
 * @param[out] UnitaryU
 *     Output Rows-by-Rows unitary matrix in column-major order.
 *     For j = 1 .. min(Rows, Columns), column j is the orthonormal
 *     left singular vector associated with SingularValues[j-1]; the remaining
 *     columns complete the orthonormal basis. The array is overwritten.
 *
 * @param[out] SingularValues
 *     Optional output array of min(Rows, Columns) singular values in
 *     ascending order. May be NULL, in which case the singular values are not
 *     returned.
 *
 * @param[out] UnitaryVH
 *     Output Columns-by-Columns unitary matrix in column-major order.
 *     For j = 1 .. min(Rows, Columns), row j is the
 *     complex-conjugated orthonormal right singular vector associated with
 *     SingularValues[j-1]; the remaining rows complete the orthonormal basis.
 *     The array is overwritten.
 *
 * @param[in] ZGESDDProcedure
 *     Address of a Fortran LAPACK ZGESDD implementation. See
 *     LUGA2_ZGESDDSymbol. Must not be NULL.
 *
 * @param[out] Info
 *     Status code returned by LAPACK. 0 on success. A nonzero status from
 *     the workspace query or from the computational call is propagated
 *     unchanged. If either dimension exceeds INT32_MAX, Info is set to
 *     INT32_MAX. If either dimension is 0, Info is 0, even when the other one
 *     exceeds INT32_MAX.
 *
 * @note
 * - All pointer arguments are required and must be non-NULL, except
 *   SingularValues, which may be NULL.
 * - Matrix, UnitaryU, SingularValues, UnitaryVH, and Info must not overlap.
 * - The caller is responsible for the ABI contract of the supplied
 *   symbol: Fortran symbol and calling convention.
 * - This routine returns conjugate(transpose(V)) = V^(-1), not V.
 * - LDW has no global state. Concurrent calls are safe provided the
 *   supplied ZGESDD implementation is thread-safe.
 *
 * @see LUGA2_ZGESDDSymbol
 */
void LUGA2_SVDecomposition(const size_t         Rows,
                           const size_t         Columns,
                           const double complex Matrix[Rows * Columns],
                           double complex       UnitaryU[Rows * Rows],
                           double SingularValues[LUGA2_LDW_MIN(Rows,
                                                               Columns)],
                           double complex     UnitaryVH[Columns * Columns],
                           LUGA2_ZGESDDSymbol ZGESDDProcedure,
                           int               *Info);

/**
 * @brief Opaque address of a LAPACK ZGGES implementation.
 *
 * @details
 * LDW does not link against LAPACK. The caller supplies the address of a
 * Fortran procedure implementing the LAPACK ZGGES ABI, and the final
 * application links the chosen LAPACK implementation.
 *
 * @note
 * - The caller must review the ABI contract of the supplied LAPACK
 *   implementation.
 * - The interface assumes IEEE-754 binary64 DOUBLE PRECISION and
 *   COMPLEX*16. Double maps to REAL64 and double complex to
 *   complex(REAL64). It also assumes 32-bit INTEGER, and 32-bit LOGICAL as in
 *   reference LAPACK and the usual LP64 builds.
 * - The supplied procedure must be thread-safe if concurrent calls are
 *   intended; LDW itself keeps no global state.
 */
typedef void LUGA2_ZGGESSymbol(void);

/**
 * @brief Computes the generalized Schur decomposition of a complex matrix
 * pair (A, B). The LAPACK ZGGES implementation is supplied by the caller at run
 * time.
 *
 * @details
 *
 * -------------------------------------------------------------------------
 * MATHEMATICAL PROBLEM
 * -------------------------------------------------------------------------
 *
 * For a pair of complex matrices A, B of order N, the routine computes
 *
 *     U^H * A * V = S,   U^H * B * V = T,
 *
 *     U^H * U = I,   V^H * V = I,
 *
 * where S, T are the upper triangular Schur forms, and the columns
 * of U and V are the corresponding orthonormal left and right
 * eigenvectors.
 *
 * The working set is O(Dimension^2).
 *
 * -------------------------------------------------------------------------
 * STORAGE LAYOUT
 * -------------------------------------------------------------------------
 *
 * Inputs and outputs are stored in column-major order:
 *
 *     Matrix(i, j) = Matrix[(i-1) + Dimension * (j-1)].
 *
 * @param[in] Dimension
 *     Order N of the matrices. N >= 0. Values greater than INT32_MAX are
 *     rejected; Dimension = 0 is a valid no-op.
 *
 * @param[in] MatrixA
 *     Input N-by-N complex matrix A in column-major order. MatrixA is not
 *     modified. Must not overlap MatrixB, UnitaryU, EigenvaluesA,
 *     EigenvaluesB, UnitaryVH, or Info.
 *
 * @param[in] MatrixB
 *     Input N-by-N complex matrix B in column-major order. MatrixB is not
 *     modified. Must not overlap MatrixA, UnitaryU, EigenvaluesA,
 *     EigenvaluesB, UnitaryVH, or Info.
 *
 * @param[out] UnitaryU
 *     Output N-by-N unitary matrix in column-major order whose columns are
 *     the left eigenvectors. The array is overwritten.
 *
 * @param[out] EigenvaluesA
 *     Optional output array of N complex values holding the generalized
 *     eigenvalues of MatrixA. May be NULL, in which case the eigenvalues are
 *     not returned.
 *
 * @param[out] EigenvaluesB
 *     Optional output array of N complex values holding the generalized
 *     eigenvalues of MatrixB. May be NULL, in which case the eigenvalues are
 *     not returned.
 *
 * @param[out] UnitaryVH
 *     Output N-by-N unitary matrix in column-major order holding
 *     conjugate(transpose(V)), where the columns of V are the right
 *     eigenvectors. The array is overwritten.
 *
 * @param[in] ZGGESProcedure
 *     Address of a Fortran LAPACK ZGGES implementation. See LUGA2_ZGGESSymbol.
 *     Must not be NULL.
 *
 * @param[out] Info
 *     Status code returned by LAPACK. 0 on success. A nonzero status from
 *     the workspace query or from the computational call is propagated
 *     unchanged. If Dimension > INT32_MAX, Info is set to INT32_MAX. If
 *     Dimension == 0, Info is 0.
 *
 * @note
 * - All pointer arguments are required and must be non-NULL, except
 *   EigenvaluesA and EigenvaluesB, which may be NULL independently.
 * - MatrixA, MatrixB, UnitaryU, EigenvaluesA, EigenvaluesB, UnitaryVH, and
 *   Info must not overlap.
 * - This routine returns conjugate(transpose(V)) = V^(-1), not V.
 * - The caller is responsible for the ABI contract of the supplied
 *   symbol: Fortran symbol and calling convention.
 * - LDW has no global state. Concurrent calls are safe provided the
 *   supplied ZGGES implementation is thread-safe.
 *
 * @see LUGA2_ZGGESSymbol
 */
void LUGA2_GeneralizedSchurDecomposition(
    const size_t         Dimension,
    const double complex MatrixA[Dimension * Dimension],
    const double complex MatrixB[Dimension * Dimension],
    double complex       UnitaryU[Dimension * Dimension],
    double complex       EigenvaluesA[Dimension],
    double complex       EigenvaluesB[Dimension],
    double complex       UnitaryVH[Dimension * Dimension],
    LUGA2_ZGGESSymbol    ZGGESProcedure,
    int                 *Info);

/**
 * @brief Identifies degenerate levels in an ascending list of eigenvalues.
 *
 * @details
 * Consecutive levels belong to the same group if their difference is
 * less than or equal to DegeneracyThreshold.
 *
 * Degeneracy propagates transitively along consecutive levels.
 * If Degeneracies[i] = N, then Eigenvalues[i:i+N-1] forms a degenerate group.
 * The first element of each group stores the group size;
 * the remaining ones are zero.
 *
 * @param[in] Dimension
 *     Order N of the list. N >= 0. Dimension = 0 is a valid no-op.
 *
 * @param[in] Eigenvalues
 *     Input list of eigenvalues. Eigenvalues is
 *     not modified. Must not overlap Degeneracies.
 *
 * @param[in] DegeneracyThreshold
 *     Input degeneracy threshold. DegeneracyThreshold <= 0 is a no-op; a NaN
 *     threshold is rejected the same way.
 *
 * @param[out] Degeneracies
 *     Output list of degeneracies. Must not overlap Eigenvalues.
 *
 * @note
 * - All pointer arguments are required and must be non-NULL. If any is
 *   NULL, the function returns immediately.
 */
void LUGA2_DegeneracyGrouping(const size_t Dimension,
                              const double Eigenvalues[Dimension],
                              const double DegeneracyThreshold,
                              size_t       Degeneracies[Dimension]);

#endif
