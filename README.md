[![DOI](https://zenodo.org/badge/1415859549.svg)](https://doi.org/10.5281/zenodo.23647496)

# LUGA2 Modules

LUGA2 provides the following modules.

## Multidimensional Array Containers (MAC)

Multidimensional array indexing functionality.

Converts between flat linear indexes and multidimensional indexes:
- C: useful to avoid multidimensional array allocations.
- Fortran: useful to promote array rank to a runtime property.

Supports both column-major (`COLUMN_MAJOR`) and row-major (`ROW_MAJOR`) memory layouts.

## Extrapolation Integration (EINT)

Computes the normalized integral of a function over a uniformly sampled interval:

$$
I = \frac{1}{b-a}\int_{a}^{b}f(x)dx.
$$

The input is a uniformly spaced `N`-element array of function values including both interval endpoints. Integration is performed using a Richardson-extrapolation scheme that supports arbitrary prime refinement bases.

The `Base` parameter controls the extrapolation structure. Accuracy improves when `N - 1` contains larger powers of `Base`. For smooth functions, the method achieves progressively higher-order convergence.

`ExtrapolationDriver` exposes the Richardson extrapolation directly for a sequence of approximations $A_0,\ldots,A_{N-1}$ at steps $h, h/\lambda,\ldots,h/\lambda^{N-1}$, where $\lambda$ is `StepDivisor` and the leading error power is $p=$ `ExponentFactor`. With $\beta=\lambda^p$, the table

$$
R_{k,0}=A_k,\qquad R_{k,j}=\frac{R_{k,j-1}-\beta^{j}R_{k+1,j-1}}{1-\beta^{j}}
$$

gives the answer $R_{0,N-1}$, whose error is of order $h^{pN}$ when the expansion holds; an empty sequence returns `0`, as does a C call with `Approximations = NULL` or `Count = 0`. A rejected parameter, a non-finite approximation, or a non-positive or non-finite power of $\beta$ returns `NaN`; a non-finite table entry is returned as it is, so an overflow keeps its infinity.

### Parallel Execution

OpenMP is opt-in for `EINT_P`, and provided through the Fortran compiler flags:

```bash
./Install.sh 'FFLAGS=-O3 -std=gnu -fPIC -fopenmp'
```

Enabling OpenMP adds a runtime dependency on the OpenMP runtime (e.g. `libgomp`).

## LAPACK Deferred Wrappers (LDW)

Deferred LAPACK wrappers: LAPACK procedures are supplied by the application at runtime rather than linked into LUGA2.

Provides Hermitian diagonalization (`HermitianEigendecomposition`), Schur decomposition (`SchurDecomposition`), singular value decomposition (`SVDecomposition`), and generalized Schur decomposition (`GeneralizedSchurDecomposition`) through a caller-supplied `ZHEEVD`/`ZGEES`/`ZGESDD`/`ZGGES` procedure, and consecutive eigenvalue grouping (`DegeneracyGrouping`). Applications using LDW must provide a compatible LAPACK/BLAS implementation and link it themselves.

## Graph Topologies and Shortest-path Algorithms (GRTP)

Directed graph topology construction and shortest-path algorithms.

- **Topology** — `GraphSupportBuilder` incrementally builds a directed graph by adding and removing edges (self-loops allowed, parallel edges rejected) and finalizes it into an immutable `GraphSupport` instance with compact, sorted neighbor lists enabling efficient traversal and binary-search edge lookup. `GraphSupportTranspose` builds the same graph with every edge reversed, as a support of its own which the caller frees.
- **Algorithms** — Dijkstra (single- and multi-source), bidirectional Dijkstra (with shortest-path reconstruction), and Bellman–Ford (with optional reachable negative-cycle detection). A reusable `GraphWorkspace` holds all temporary and output data to avoid repeated allocations across computations.

## Tight-Binding Crystal Interpolation (TBCI)

Fourier interpolation of a lattice-resolved tight-binding model. A `TBCrystal` stores the set of direct lattice vectors $`\{\textbf{a}_i\}`$, the set of integer site offsets $\{\textbf{n}\}$, the lattice-resolved Hamiltonian blocks $H_{nm}(\textbf{R})$ and the lattice-resolved Berry connection blocks $A^j_{nm}(\textbf{R})$, where $n$ and $m$ index the bands, $j$ is a Cartesian component and $\textbf{R}$ is a lattice translation

$$
\textbf{R} = \sum_{i}\textbf{a}_i n_i.
$$

The Bloch Hamiltonian and the Berry connection at a reciprocal-space point $\textbf{k}$ are the Fourier sums

$$
H(\textbf{k}) = \sum_{\textbf{R}}H(\textbf{R})e^{i\textbf{k}\textbf{R}}, \qquad A^j(\textbf{k}) = \sum_{\textbf{R}}A^j(\textbf{R})e^{i\textbf{k}\textbf{R}}.
$$

`TBCrystalHamiltonian` and `TBCrystalPositionOperator` evaluate $H(\textbf{k})$ and $A^j(\textbf{k})$, or any Cartesian k-derivative of them of order `Derivative`, and return the result as a flat array plus its runtime shape in column-major order. Neither the stored values nor `KPoint` are checked for finiteness, and a successful return does not certify a finite result: the caller supplies finite inputs whose phases, products and sums are representable.

## Functional Optimization Algorithms (FOA)

Root finding and strictly unimodal minimization along the segment:

$$
\textbf{x}(t) = \textbf{a} + t\left(\textbf{b} - \textbf{a}\right), \qquad t \in [0, 1],
$$

which joins two pivots $\textbf{a}$ and $\textbf{b}$ of $\mathbb{R}^n$:

- **`BisectionRootFinding`** — sign change of a function $f(\textbf{x})$ which takes opposite signs at the pivots. One halving of the segment per iteration, so after $k$ iterations the returned point lies within $|\textbf{b} - \textbf{a}| / 2^k$ of a sign change, in any norm.
- **`BrentRootFinding`** — the same sign change by inverse quadratic interpolation and secant steps, backed by bisection: superlinear on a smooth function, and at most twice the iterations of bisection in the worst case.
- **`GoldenSectionMinimization`** — minimum of a strictly unimodal function. The bracket keeps a fraction $\rho = (\sqrt{5} - 1)/2$ of its width per iteration, so after $k$ iterations the returned point lies within $\rho^k |\textbf{b} - \textbf{a}| / 2$ of a minimizer, in the largest component.
- **`BrentMinimization`** — the same minimum by successive parabolic interpolation, with the golden-section step whenever the parabola is not trusted: superlinear on a smooth function, and no worse than golden-section search up to a small factor in the iteration count.

Only the sign change, or the strict unimodality, is assumed: the objective is strictly decreasing up to the minimizer and strictly increasing after it, so a plateau above the minimum, including an infinite barrier, is outside the hypothesis, and neither continuity nor differentiability is required. The bracket is kept in the parameter $t$, so no point or width can overflow. The objective is a callback, optionally carrying a caller-defined context. `Tolerance` is a stopping rule rather than a promise, so the caller validates the result, and every routine reports whether it stopped on a rule of its own or ran out of iterations: `Converged` on the Fortran side, the return value on the C side.

Direct minimization over a hyperrectangle:

- **`PowellMinimization`** — minimum over a hyperrectangle by a set of conjugate directions, which starts as the axes of $\mathbb{R}^n$: every sweep minimizes along each direction of the set with a segment minimizer the caller supplies. It is fast on a smooth function, and the set is never reset, so the answer is not guaranteed to be a critical point.
- **`MadsMinimization`** — the same minimum by mesh adaptive direct search: every iteration polls the axes and then a frame which turns, a poll which fails halves the step, and the run stops at a step no longer than `Tolerance` or at the budget. This method is asymptotically convergent to a Clarke-stationary point: a point no direction decreases to first order, and a critical point whenever the objective is differentiable.

## Message Coding Interface (MCI)

Bit-level packing and unpacking of fixed-width unsigned fields into a byte buffer. A textual format is compiled once into an immutable `MCICompiledFormat`, which records each field's width and offset and the total message size. The same compiled format can then encode or decode fields in either bit order, selected per call by `MSB_FIRST` or `LSB_FIRST`.

The format grammar is

```text
Format  ::= Element ('|' Element)*
Element ::= Digits ['R' '(' Format ')']
```

`Digits` is a positive decimal field width in bits. A width immediately followed by `R(` begins a repetition group, which is closed by the matching `)`. Repetition groups are expanded at compile time, so every field has a distinct zero-based `FieldId`; for example, `8|4|2R(3)` describes fields of widths 8, 4, 3 and 3, numbered 0 through 3.

By default, repetition counts and nesting are limited to 64, and the total number of expanded fields is limited to 65536. These bounds are read from `ModuleConfiguration/MCI.cfg`. Edit that file and rebuild the library to change them for that compilation.

MCI's Fortran buffer arguments use `unsigned(C_UINT8_T)`. With GFortran, application code that uses MCI must be compiled with `-funsigned` (the library itself uses this flag).

## Allocator Override (Core)

`OverrideAllocators.h` controls LUGA2's heap allocations: `LUGA2_AllocatorOverrideSet(Ptr, Size)` makes every block LUGA2 allocates for the calling thread come from the caller's buffer instead of the heap, one after another in ascending address order, and answers `false` for a buffer it refuses. The buffer is per thread, has to outlive the blocks taken from it, and is not reclaimed until `LUGA2_AllocatorReset`: `Size` has to cover every block handed out since the `Set`, not the peak held at once, and a request that does not fit is refused rather than served from the heap. `LUGA2_AllocatorReset` restores heap allocation.

For Fortran, `OverrideAllocators.F90` exposes the same control: `AllocatorOverrideSet(Buffer)` registers the storage of a contiguous integer array that is a pointer or a target, `AllocatorOverrideSet(Ptr, Size)` registers `Size` bytes at a `C_PTR` address and is the form for a buffer of any other type, and `AllocatorReset` restores heap allocation. Both forms answer true when the buffer is registered and false when the call is refused, under the same per-thread, lifetime and no-reclamation rules as `LUGA2_AllocatorOverrideSet`.

# Building and Installation

LUGA2 provides:
- C header files for C applications.
- Fortran interface modules for Fortran applications.
- Static and/or shared library binaries containing the implementation.

## Requirements

Building and installing require:
- GNU Make.
- GNU Binutils (`ar`, `nm`, `objcopy`).
- A GCC-compatible C and Fortran toolchain (e.g. GCC/GFortran); dependency generation invokes `gcc` directly.
- A Bash shell and standard utilities (`mkdir`, `cp`, `mv`, `rm`, `printf`, `sed`, `awk`). `Install.sh` additionally uses `nproc` to size the build.
- A Fortran2023 (ISO/IEC 1539:2023) compliant compiler (GFortran preferred).

## Installing

Release installation is orchestrated by the `Install.sh` helper script.

```bash
./Install.sh                         # install to /usr/local
./Install.sh -h                      # full usage, variables and examples
./Install.sh PREFIX="$HOME/.local"
./Install.sh DESTDIR="$PWD/stage"
./Install.sh MODULES="MAC FOA"       # only the MAC and FOA modules
```

`MODULES` selects the modules built into the library and installed; the default is every module, and `TBCI` selects `MAC` with it. Installing a different selection over the same `PREFIX` replaces the library.

A `CFLAGS` or `FFLAGS` given as an argument replaces the flags of the release profile; the flags the build requires (`-std=gnu23` and `-fPIC` for C, `-fPIC` and `-funsigned` for Fortran) are appended to it, so `./Install.sh 'FFLAGS=-O3 -std=gnu -fPIC -fopenmp'` keeps `-funsigned`. The same variables in the environment are ignored: only the argument is forwarded.

After installation, the generated artifacts are installed as follows:
- Libraries `libLUGA2.a` and `libLUGA2.so` in `$(DESTDIR)$(LIBDIR)`, holding the selected modules.
- Public headers and Fortran interface modules of the selected modules in `$(DESTDIR)$(INCDIR)`:
  - `OverrideAllocators.h`, `OverrideAllocators.F90` (Core)
  - `MultidimensionalArrayContainers.h`, `MultidimensionalArrayContainers.F90` (MAC)
  - `ExtrapolationIntegration.h`, `ExtrapolationIntegration.F90` (EINT)
  - `LapackDeferredWrappers.h`, `LapackDeferredWrappers.F90` (LDW)
  - `GraphUtilities.h`, `GraphUtilities.F90` (GRTP)
  - `TightBindingCrystalInterpolation.h`, `TightBindingCrystalInterpolation.F90` (TBCI)
  - `FunctionalOptimizationAlgorithms.h`, `FunctionalOptimizationAlgorithms.F90` (FOA)
  - `MessageCodingInterface.h`, `MessageCodingInterface.F90` (MCI)

## Build targets

- `make` (default) — builds `libLUGA2.a` and `libLUGA2.so` with the debug profile.
- `make PROFILE=release` — builds the library with the release profile.
- `make LUGA2MODULES="MAC FOA"` — builds only the listed modules; the default is every module, and `TBCI` implies `MAC`. Run `make clean` before changing the selection, because the static archive is updated in place.
- `make clean` — removes the build products (`obj/`, `bin/`, `discard/`) and test artifacts.
- `make test`, `make runtest`, `make coverage` — build and run the test suite. Note: these require BLAS and LAPACK, and POSIX threads for the Core allocator tests.

## Using the Library from C

Include the appropriate public header files in your source code and link against the generated library.

Refer to the public header files for the complete API definition, available functions, data structures, constants, and usage notes.

## Using the Library from Fortran

Compile the provided Fortran interface modules as part of your project and link against the generated library.

The public interface modules define the available derived types, procedures, and interfaces exposed by the library. They are intended to be used directly by applications and should be considered part of the library documentation.

Users are encouraged to consult the interface modules when exploring the API, as they provide complete procedure signatures, argument intents, result definitions, and type declarations.

### C `size_t` arguments

The C headers use `size_t` for counts, sizes, and zero-based identifiers. The Fortran implementation of a C entry point receives those arguments as `integer(C_SIZE_T)`, whose signed range is `0` through `HUGE(0_C_SIZE_T)` (`2^63 - 1` on LP64). A C `size_t` above that range arrives on the Fortran side as a negative integer and cannot describe an array extent, a bound, or a `SIZE` result.

C callers must therefore keep such arguments within `HUGE(0_C_SIZE_T)`. This applies to the C entry points implemented in Fortran:

- `LUGA2_EINT`, `LUGA2_EINT_P`, and `LUGA2_ExtrapolationDriver`: `Count`.
- `LUGA2_BisectionRootFinding`, `LUGA2_GoldenSectionMinimization`, `LUGA2_BrentRootFinding`, and `LUGA2_BrentMinimization`: `Dimension` and `MaxIterations`; `LUGA2_PowellMinimization`: `Dimension`, `MaxIterations`, and `MinimizerMaxIterations`; `LUGA2_MadsMinimization`: `Dimension` and `MaxIterations`.
- `LUGA2_HermitianEigendecomposition`, `LUGA2_SchurDecomposition`, `LUGA2_SVDecomposition`, and `LUGA2_GeneralizedSchurDecomposition`: `Dimension`, `Rows`, and `Columns`; `LUGA2_DegeneracyGrouping`: `Dimension`.
- `LUGA2_TBCrystalHamiltonian` and `LUGA2_TBCrystalPositionOperator`: `Dimensionality`, `Derivative`, `ArraySize`, and `ArrayShapeSize`.

The limit is normally theoretical rather than practical. An actual array must fit in memory, so for an element type of `k` bytes the largest possible element count is already at most `SIZE_MAX / k`. On LP64 that is below `HUGE(0_C_SIZE_T)` for `k >= 3`, and for a `double` array (`k = 8`) it is `2^61 - 1`. Only a byte-sized element type could in principle produce a count at or above the boundary. The C prototypes keep `size_t` for ABI compatibility and for the language-level contract; they do not promise that a Fortran implementation accepts the full unsigned range. LDW's LAPACK-backed decompositions additionally cap their dimensions at `INT32_MAX`, as required by the LAPACK ABI.

## Notes

When using the Fortran interface, it is recommended that the library and application are built using the same compiler toolchain and compatible compilation settings.

The public interface files are designed to remain stable and separate from the implementation. Applications should depend only on the distributed headers and Fortran interface modules and should not rely on internal implementation details.

The interface documentation states the contract for the nominal path. What the library does outside it — saturation, subnormal widths, wrapped dimensions, allocation-failure side effects, and the corners of the build and installation scripts — is catalogued case by case in `CONTRACT.md`. That annex is a repository document and is not installed with the library.
