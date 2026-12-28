# LUGA2 API contract: degraded and boundary cases

This document extends the API contract stated in the interface modules (`.M90`) and C headers. Those files describe the nominal path: inputs inside the stated hypotheses, magnitudes representable in the working type, and the documented rejection behaviour. This annex catalogues what happens outside that path, at the boundary of the type, or under a violated hypothesis, so that known limitations are written down rather than rediscovered.

Nothing a nominal call through the public API can reach is silent corruption. Every case below is one of:

- **Visible saturation or rejection.** The result is infinite, NaN, a sentinel, or a clean rejection, with the correct sign where a sign exists.
- **Documented freedom.** The library deliberately does not guard the case; the responsibility, and the freedom, belong to the caller.
- **Degraded precision.** The result is representable but numerically meaningless at that scale; rescaling is the caller's job.

Each entry states the case, the behaviour, and what to do if it matters to you. If a case is not listed here and not covered by the interface documentation, it is a bug; report it. The entries whose outcome is none of the three — the intrinsic copy of a Fortran handle, the fabricated MCI format, an out-of-range index into a Fortran container — are outside the nominal path; the first two are structural contracts the public API does not reach, and the annex records them because the tests exercise them. This annex is a repository document and is not installed: `Install.sh` stages the libraries, the headers, the interface modules and their build artifacts, and a consumer of an installed tree who wants the catalogue reads it in the repository.

## Cross-cutting

### Fortran handle ownership and intrinsic copies

The six handle types (`MAC`, the MCI format, `TBCrystal`, and the GRTP builder, support and workspace) are copied correctly only by scalar defined assignment, which marks the copy as a non-owning alias. `allocate(source=)`, array constructors and array assignment perform an intrinsic bitwise copy that duplicates the owning flag; whichever copy dies first frees the handle and the other dangles. This is a language limitation: no reference count can fix it, because the intrinsic copy increments nothing. Only use scalar assignment. A copy must not outlive its original, and `Initialized()` is a flag, not a validity proof: an alias whose original was freed or renewed still reports `.true.`.

### `pure` setters

`New` and `Free` are not `pure`. TBCI's four setters — `TBCrystal`'s `SetDirectLatticeVal`, `SetSiteVal`, `SetTBHamiltonian` and `SetTBPositionOperator`, `LUGA2_TBCrystalSet*` in C — are declared `pure` although they mutate behind the handle. In a `pure` procedure or `do concurrent` the compiler is licensed to reorder or elide calls whose result is unused. Do not rely on setter side effects inside pure contexts.

### C header VLAs and NULL

Several C prototypes declare array parameters with a size (`Shape[Rank]`, `Message[MessageByteSize]`, `Approximations[Count]`, `Source[SourceCount]`, `KPoint[Dimensionality]`, `Matrix[Dimension * Dimension]`, and the macro-sized `SingularValues[LUGA2_LDW_MIN(Rows, Columns)]`). Formally this implies a valid pointer, yet the implementations accept and cleanly reject `NULL`, and the tests exercise that. With GCC this is benign; a strict reading of the standard makes the NULL check dead code. The rejection behaviour is the contract; the prototype spelling is not.

### Internal symbols

The library exports internal helpers without visibility control. They are not API: do not call them. Every name the library declares to a C caller — functions, opaque types, enumerators, macros, data symbols and include guards, helpers included — carries the `LUGA2_` prefix, so a C name that does not start with `LUGA2_` is not the library's; an interposer that means to replace a helper has to spell the prefix. The symbols the Fortran compiler generates for a module are exported beside the C ones and keep the compiler's own names: the prefix is the C boundary's. The helpers are the allocator and checked-arithmetic shims of `src/Core` (`LUGA2_Core_Malloc`, `LUGA2_Core_Realloc`, `LUGA2_Core_Free`, `LUGA2_Core_AddOverflow`, `LUGA2_Core_MulOverflow`), their Fortran entry points (`LUGA2_FortranMalloc`, `LUGA2_FortranFree`, `LUGA2_FortranAddOverflow`, `LUGA2_FortranMulOverflow`), the TBCI block accessors (`LUGA2_TBCI_InternalGetDirectLatticePtr`, `LUGA2_TBCI_InternalGetSiteCoordsPtr`, `LUGA2_TBCI_InternalGetTBHamiltonianPtr`, `LUGA2_TBCI_InternalGetPositionOpPtr`), the `PriorityQueues.h` helpers (`LUGA2_NewIndexedMinBinaryHeap`, `LUGA2_FreeIndexedMinBinaryHeap`, `LUGA2_IndexedMinBinaryHeapInitialize`, `LUGA2_IndexedMinBinaryHeapIsEmpty`, `LUGA2_IndexedMinBinaryHeapContains`, `LUGA2_IndexedMinBinaryHeapDecreaseKey`, `LUGA2_IndexedMinBinaryHeapExtractMinimum`, `LUGA2_IndexedMinBinaryHeapPeekMinimum`), the C weight-callback bridge of GRTP (`LUGA2_GRTP_WeightCallback`), and the two data symbols of the GRTP topology (`LUGA2_C_SIZE_MAX`, `LUGA2_C_INFINITY`). Under `TESTABLE` builds `LUGA2_Core_Malloc`, `LUGA2_Core_Realloc`, `LUGA2_Core_AddOverflow` and `LUGA2_Core_MulOverflow` are swappable function pointers with an `*_OG` original beside them, exported as data too; `LUGA2_Core_Free` is an ordinary function and cannot be swapped.

### C++ inclusion

The headers are C headers: parameter arrays declared with a size (`Shape[Rank]`, `Array[Count]`, `Message[MessageByteSize]`) and `double complex` are C99 constructs that C++ rejects, so `OverrideAllocators.h` is the only installed header that parses as C++. Where a header does compile, it has no `extern "C"` guards and does not link; wrap the include in `extern "C" { ... }` yourself.

## Core: allocator override

- The alignment constant `LUGA2_MemAlignment` is named in the Fortran interface notes but only defined in the C header, as `_Alignof(max_align_t)`. A Fortran caller cannot predict padding or pre-align a buffer from the interface alone; size buffers with slack.
- A negative `Size` in the address form is rejected, although the note only mentions zero and `C_NULL_PTR`. The array form also rejects when alignment padding does not fit, which the note does not spell out.
- Do not change or reset the allocator registration from inside a user callback (weight function, objective, LAPACK procedure) while objects allocated from the buffer are alive. It follows from the replacement/reset contract but is not stated there.
- The address form takes `const void *` although the buffer must be writable. Passing truly constant memory is a caller error the type system will not catch.
- Under `TESTABLE` builds, `LUGA2_Core_Malloc`/`LUGA2_Core_Realloc` are swappable function pointers but `LUGA2_Core_Free` is not. Combining the override with failure injection in a test build can serve heap memory where the override promises buffer memory. No shipped test combines them.

## Build system and installation

- Changing `PROFILE` or `CFLAGS`/`FFLAGS` without `make clean` does nothing, silently: make sees up-to-date objects and the library keeps the previous profile, coverage included. Changing the module selection is documented to need a clean; profile and flags need one too.
- `make clean` is blocked by an invalid module selection, including one inherited from the environment (`LUGA2MODULES=` or an unknown name), because validation happens while parsing. Since `Install.sh` cleans without passing the selection, a dirty environment blocks installation even with a valid `MODULES=`.
- A misspelled profile (`PROFILE=relese`) silently builds release. Only `debug` is distinguished. The `test` goal does error under a non-debug profile.
- `make PROFILE=release clean` does not remove test artifacts (`test/obj`, `Run_Tests.x`), because the test rules are only included in debug. Plain `make clean` removes everything.
- Reducing the module selection without a clean leaves ghost members in `libLUGA2.a` (`ar` updates in place) and may leave both libraries untouched as "nothing to be done". Always clean before changing the selection.
- Installing a smaller selection does not clean the prefix. The library is replaced, but headers, interface sources, `.mod` and `.def` files of previously installed modules remain. Compiling against a stale header then fails at link time. This is deliberate: the installer does not delete user files.
- A failed intermediate `cp` during installation leaves a partial install; there is no rollback. Installed `.mod`/`.def` artifacts keep the umask permissions, unlike libraries and headers, which are set to 644. `DESTDIR` combined with a relative `LIBDIR` concatenates without a slash.
- Overriding only one of `CFLAGS` and `FFLAGS` in the debug profile mixes instrumented and uninstrumented objects, and the link fails on the `__gcov_*` symbols: the test binary is linked with `$(FC) $(FFLAGS)`, so dropping `--coverage` from `FFLAGS` while `CFLAGS` still carries it leaves `libgcov` out of the link. Give both variables, or neither.
- The profiles do not enable `-Wc-binding-type`. Adding it to `FFLAGS` produces 14 warnings about MAC's `Layout` argument and MCI's `Encoding` argument, which the interfaces declare with the module kinds `MACLayout` and `EncodingLayout`; gfortran does not accept those named kinds as C interoperable constants although the underlying kinds are. A build with `-Wc-binding-type` therefore warns, and fails under `-Werror`.
- `CC`/`FC` from the environment are ignored; the Makefile fixes them. `CFLAGS`/`FFLAGS` from the environment are likewise ignored, which is documented; on the command line they replace the profile, with the compulsory flags appended and winning.
- Dependency generation hardcodes `gcc` and ignores `CC`, `DEFS` and `CFLAGS`. An `#include` conditional on a build macro would produce dependencies that differ from the real compilation. No current source include depends on this. Paths with spaces break dependency generation, loudly, since failures are no longer masked.
- Partial test builds always require BLAS and LAPACK, even for a selection such as MAC alone. `make coverage` opens Firefox, which is not listed as a requirement. `-pthread` is passed at link time only.
- GNU Make 4.3 deletes the `obj/*.def` symbol lists as intermediate files although they are explicit prerequisites of a pattern rule, which breaks `Install.sh` from a clean tree with a partial install. GNU Make 4.4 behaves as documented and does not delete them. Use Make 4.4 or later.

## MAC

- An invalid layout is rejected in C but silently replaced by `COLUMN_MAJOR` in Fortran; `New` documents the default and the substitution.
- `ElementCount` in Fortran can return a negative value: a shape such as `[2^62, 2]` has a count of `2^63`, representable in C `size_t`, which reinterprets as negative in signed `integer(C_SIZE_T)`. Individual extents cannot exceed `huge` (negatives are rejected); only the product can.
- `Flat`/`Multidimensional` with an out-of-range index leave the Fortran result undefined, because the C side rejects without writing. An uninitialized container is the same case: its handle is null, the C side writes nothing, and an observed `Flat([]) = 0` is accident, not contract. The scalar getters are defined there, because the C side returns its fallbacks for a null handle (`Rank() == 0`, `ElementCount() == 0`, and `Layout() == 0`, which is neither `COLUMN_MAJOR` nor `ROW_MAJOR`).
- The C header promises less than the implementation: it calls an out-of-range index undefined behaviour where the implementation rejects without touching the output, and does not state the NULL getter behaviour. The implementation is the contract.
- `Shape()` and `Multidimensional()` return automatic arrays of `Rank` elements. A valid container of enormous rank (all extents one) can exhaust the stack when queried. This follows the library policy that automatics stay around a kilobyte by design of the problem.

## EINT

- Saturation within half an ulp of `HUGE`: neighbours a few ulp below `HUGE` with Beta just outside `[0.5, 2]` can return `+Inf` although the exact extrapolated value is representable as `HUGE`, and a value within the rounding of the overflow threshold can saturate inside `[0.5, 2]` as well. Inside `[0.5, 2]` the combination is retried with the entries scaled by 1/4, which recovers a representable entry whose intermediate quotient overflows. The infinity is visible and correctly signed; the contract promises arithmetic of the type, not finiteness whenever the exact value fits. No simple algebraic form closes the remaining cases in general without cost.
- A constant `HUGE/2` sequence returns `+Inf` from `N >= 4` (`N = 2` and `N = 3` return `HUGE/2`), and constant `HUGE` returns `+Inf` from `N >= 3` (`N = 2` returns `HUGE`): the coarsest trapezoidal level sums every sample before dividing by the interval count, so the unnormalized sum of four `HUGE/2` samples already reaches `1.5*HUGE` and saturates. The saturated sum is the documented answer. Prescale if you work at that magnitude.
- If a power of Beta leaves the representable range, the result is NaN even for a constant sequence, because the power check precedes the extrapolation loop. Documented.
- Multipass abandonment: the first non-finite table entry is returned as-is, even if the exact final value would be finite or of opposite sign. Documented; prescale extreme magnitudes.
- `EINT`/`EINT_P` do not explicitly state that size zero returns zero and a single sample is returned as-is; the driver documentation does. The C header says `Array` must not be NULL except for zero count, while the implementation returns zero for NULL at any count.
- `EINT_P` reduction order can differ from `EINT`, changing rounding and the saturation point. Bitwise equality between serial and parallel is not promised.
- The driver reserves `O(N)` automatic workspace after validation. A valid enormous input can exhaust the stack; the input array already exists at that size, which is the stated rationale.

## LDW

- In `SVDecomposition`, a zero dimension returns `Info = 0` even when the other dimension is negative or wrapped, e.g. `Rows = 0`, `Columns = (size_t)-1` in C. The zero exemption is documented only for a dimension exceeding `INT32_MAX`; the wrapped case is masked by the same precedence. No view is formed and nothing is corrupted.
- The sentinel `Info = INT32_MAX` is documented only as "dimension too large". It is also returned for allocation failure, size overflow, an invalid or undersized workspace query, and computed `LRWORK`/`LIWORK` above `INT32_MAX`. A LAPACK status that itself equals `INT32_MAX` is indistinguishable from the sentinel, by design.
- Null/dimension/zero precedences are not fully written. In C, an invalid dimension writes the sentinel before other pointers are examined; zero with a null mandatory pointer leaves `Info` untouched; a valid call with a null mandatory pointer leaves `Info` untouched. Fortran has no nulls: zero gives 0, invalid gives the sentinel.
- The input copies and the output buffers are allocated before the workspace query, so an allocation failure there reports the sentinel before the callback runs. The workspace buffers are allocated after the query — `WORK` in every decomposition, and `RWORK`/`IWORK` wherever the query is served by stack buffers — so their failure reports the same sentinel once the callback has already served the query; `SchurDecomposition` and `GeneralizedSchurDecomposition` allocate `RWORK` and `BWORK` up front because the query call writes them. The query state is masked either way.
- Query validation is a sanity check, not the LAPACK minimum: floors such as `LRWORK >= Dimension` are weaker than the documented LAPACK minima. A conforming procedure used for both query and computation never trips them. A fractional query value is rounded with `nint`, and an imaginary part is ignored; a nonconforming callback is tolerated.
- Outputs are copied back also when the computation reports failure. They are valid only when `Info == 0`, as documented; do not expect them untouched on failure. Query or allocation failure does leave C outputs physically untouched; Fortran `intent(out)` makes them formally undefined on entry regardless.
- Input contract gaps: the Hermitian wrapper reads only the upper triangle, and inputs are expected finite. NaN or Inf go straight to LAPACK and the result is whatever LAPACK does.
- Wording: Schur vectors are called eigenvectors in places; `EigenvaluesA/B` are the generalized alpha/beta pair, not eigenvalues; one `DegeneracyGrouping` note says "index of the group" where the routine returns the group size.
- `DegeneracyGrouping` outside its hypothesis (ascending list) is unspecified: NaN entries group with their neighbour, a descending list groups everything, a `+Inf` threshold groups everything, and differences overflowing to Inf separate unless the threshold is infinite. Threshold `<= 0` or NaN is a documented no-op.

## GRTP

- Bellman-Ford parent arrays under saturation may not form a tree. With weights such as `0->1 (1e308)`, `1->3 (-1e308)`, `0->2 (0)`, `2->1 (-1e308)`, the call succeeds, reports no negative cycle, and the parent of 3 does not satisfy `dist[parent] + w == dist[3]`. Discarded out-of-range candidates and undetected cycles behind a saturated prefix are documented; the consequence for the parent array is this note. Do not walk parents without checking distances.
- Bidirectional search whose two halves sum out of range reports distance `Inf` and path count 0 although a path exists and each half is finite. "0 when no path exists" does not cover "path exists, length not representable". Saturation is visible.
- `RemoveEdge` swaps the last neighbour into the removed slot before the shrinking reallocation. If that allocation fails it returns `false` with the neighbour order already changed; count and edges are intact. Neither `AddEdge` nor `RemoveEdge` lists allocation failure among the causes of `false`. Under the allocator override the shrink cannot fail.
- The negative-weight note for bidirectional search is imprecise: the backward half reads incoming edges when expanding the target, so a negative edge nowhere near the forward frontier can still reject the call, with outputs untouched.
- A single source with a negative self-loop yields `parent[source] == source` with `NegativeCycles` true. The parent note only exempts a source relaxed by another source. With a negative cycle, distances are already declared not to be path lengths.
- The weight callback has no stated consistency or reentrancy contract. It must return the same weight on every call for an edge, and must not free the support or workspace or change the allocator registration during the call.
- Building a graph under the allocator override grows each adjacency list one edge at a time, so interleaving origins consumes buffer quadratically in abandoned blocks. Size the buffer generously, or add edges grouped by origin.
- A rejected `New` destroys the previous object and leaves the handle uninitialized: the builder, the support and the workspace all release what they held before asking for the new one, and `GraphSupportTranspose` does the same to its destination. MAC's `New` is the exception — it allocates first and releases the previous container only once the new one exists, so a refused call leaves it as it was — and the Fortran `New` notes state the difference. In C there is no destination to destroy: `LUGA2_NewGraphBuilder` and its siblings return a fresh pointer, and a refused call simply returns NULL.

## TBCI

- Phase precision is unbounded: any real `KPoint` is accepted because the exact phase is periodic, but a large finite `KPoint` gives a representable, numerically meaningless phase. There is no folding into the reduced zone; fold it yourself. Lattice offsets beyond `2^53` lose integer precision when converted to `C_DOUBLE`.
- The product order `Ipow * DerProd * Phase * H` can overflow in an intermediate factor although the final product with a tiny `H` would be representable. "Products representable" covers intermediates.
- A degenerate lattice is not detected; phases come from the `KPoint` coefficients alone. Documented.
- "Concurrent calls are safe" means concurrent evaluations on the same crystal. A setter or `Free` racing an evaluation is not safe.
- A rejected `New` destroys the previous crystal. Fortran getters leave the output formally undefined on rejection, where the C side promises not to touch it.
- The hermiticity sentence in the Fortran interface can be read as relating blocks at the same translation; the C header states it correctly with opposite translations.

## FOA

- Subnormal segments: with pivots `[0, 5e-324]` and `Tolerance = 0`, golden section and Brent minimization declare convergence without evaluating, and MADS does so in the corresponding box, because the half-scale underflows to zero and the width test is trivially met. The absolute error is one subnormal; the convergence claim is the degraded part. Rescale subnormal problems.
- The convex combination `(1-t)*L + t*R` can round one ulp outside the segment when a component coincides, against the literal "lies between the pivots". Evaluations one ulp outside the pivots are possible.
- Brent minimization in segments a few ulp wide can burn its iteration budget re-evaluating the same physical point and return `Converged = .false.` with a correct result, because the bracket in the parameter shrinks toward zero, where resolution is subnormal. Golden section detects coincident interior points immediately.
- The width test runs at the top of the iteration, so a bracket that entered tolerance on the last allowed iteration returns `.false.` with the point already inside the bound.
- Zero dimension returns converged before validating the remaining arguments; in C a wrapped negative dimension is a true no-op even with null pointers or an invalid tolerance.
- With `Tolerance = +Inf`, golden and Brent minimization converge without evaluating, even if the objective is NaN everywhere; the root finders and Powell/MADS evaluate the midpoint and report NaN. Each is defensible as "first stopping rule reached"; they are not the same.
- Brent root finding stops on spacing of the parameter, not physical spacing: on a segment spanning most of the type range it can declare convergence far from the jump in absolute terms. Tolerance is a stopping rule, not a promise, as documented.
- Powell ignores the segment minimizer's convergence flag and accepts its point even when the objective worsens. The method is declared non-robust. Powell and MADS reserve automatic `n x n` arrays before validating the dimension; an enormous dimension can exhaust the stack before a clean rejection.
- Powell in a box of extreme aspect ratio can declare false convergence far from the minimum, on a smooth strictly convex objective well inside its hypotheses. Example: box `x` in `[-0.5, 0.5]`, `y` in `[-0.5e-26, 0.5e-26]`, minimum at `(0.02, 0.3e-26)`, tolerance `1e-30`; Powell returns converged at `(0.16, 0.16e-26)` after passing through the exact minimum on the first axis sweep. The conjugate direction has a `y` component below eps; box intersection ignores components with `|Slope| <= eps` while clipping moves every component with `|Slope| > 0`, so the resulting segment does not pass through the current estimate, its minimum is worse, Powell accepts it unconditionally, and the next sweep oscillates with near-zero net displacement. Onset in this example is aspect ratio around `1e17`. This is the documented non-robustness at the boundary with user error: rescale badly scaled boxes, or use MADS, which converges correctly on the same box.

## MCI

- Structural defence is incomplete for fabricated objects: encode and decode check that a field fits in `TotalBits` but not that `TotalBytes` covers those bits. A hand-built format with `TotalBits = 62, TotalBytes = 1` writes out of bounds. Unreachable through the public API, where the type is opaque and compilation always derives `TotalBytes` from `TotalBits`; relevant only to the structural contract the tests exercise.
- A fabricated 64-bit field decodes but never encodes, because the value bound computation overflows. Compilation caps fields at 62 bits, so this is unreachable nominally.
- The Fortran interface accepts trailing spaces of `Format` that the C interface rejects, and an embedded `C_NULL_CHAR` truncates the string there silently. The sentinels (`not(0_C_SIZE_T)`, empty string), the MSB/LSB semantics and the 62-bit cap of `MaxFieldBitSize` are stated in both interfaces.
- A rejected `New` destroys the previous format and leaves the object uninitialized. Negative Fortran `MaxFieldBitSize`, `FieldId` and `Value` reinterpret as enormous `size_t` and fall into the C rejections.
- Under `TESTABLE` builds — the default debug profile, and what plain `make` produces — `ModuleConfiguration/MCI.cfg` is not read: the two repetition limits stay at 64 and the expanded-field limit is 1024. The interface's 65536 therefore holds only for a release build, and a debug library rejects formats a release one accepts. Release builds and `Install.sh` read the configuration file.
