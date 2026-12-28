# AGENTS.md

Guidance for AI agents (and new contributors) working in this repository. `README.md` describes the library to its users, `style/FortranFormatting.md` is the style guide, and this file is the map between them and the work: where the code lives, how it is built, how it is tested, and which rules a change must respect.

A line that starts with `!To AI:` is a note from the maintainer addressed to the agent, written in place; section 2 says what to do with it. Prose is written one paragraph per line, as in `README.md` (section 7), so a paragraph is edited as one line.

## 1. The project

LUGA2 is a personal numerical toolbox for C and Fortran applications, written and maintained by a single developer. It is not a general-purpose utility library and does not pretend to be one: there is no CI configuration, no `CONTRIBUTING.md`, no `GOVERNANCE.md`, no issue templates and no release machinery, and the build, the checkers and the tests are run by hand — that is what "done" means here. The list is deliberate and not a backlog: what the tree lacks, it lacks on purpose, and the same goes for a `pkg-config` file, a changelog and every dependency that is not already in section 5.

The project is not packaged and will not be. A package manager would want metadata, dependency resolution, a staged file list and an uninstall rule, and `Install.sh` deliberately stops at copying files into `PREFIX`. Were LUGA2 ever packaged, that would be a second repository driving this one's `Install.sh`, not logic added here: packaging is a discipline of its own, and not a small one.

The modules share one build, one test framework and one style. Each lives in `src/<PREFIX>` and exposes a C header and a Fortran interface module, both named after it. The modules present in the tree are examples of the pattern, not a closed list:

- **MAC** — Multidimensional Array Containers: `MultidimensionalArrayContainers`.
- **EINT** — Extrapolation Integration: `ExtrapolationIntegration`.
- **GRTP** — Graph Topologies and Shortest-path Algorithms: `GraphUtilities`, with a private `PriorityQueues` header and C implementation behind the algorithms, which is neither installed nor documented as public.
- **FOA** — Functional Optimization Algorithms: `FunctionalOptimizationAlgorithms`.

A module added later follows section 4 and changes no text in this file: it is registered in `buildsystem/ModuleRegistry.mk` and `buildsystem/TestRegistry.mk` (section 10), and that is all.

`src/Core` is shared infrastructure, not a module: `Core.h`/`Core.c` hold the allocator and checked-arithmetic shims, `CoreFortran.M90` is the same entry points imported into Fortran (`FortranMalloc`, `FortranFree`, `FortranAddOverflow`, `FortranMulOverflow`), and `FunctionMacros.h` defines `APIDEF`/`INTDEF`, the `TESTABLE` indirection through function pointers. `Core.h` and `CoreFortran.M90` are never installed: the one header of `src/Core` an application sees is `OverrideAllocators.h`/`OverrideAllocators.M90`, which documents the allocator override (`LUGA2_AllocatorOverrideSet`, `LUGA2_AllocatorReset`, `LUGA2_MemAlignment`, and their Fortran face in the generic `AllocatorOverrideSet` and in `AllocatorReset`), and because `Core.h` is private its prose names no `LUGA2_Core_*` routine and describes the blocks in terms the caller of the library can see. The two files behind `OverrideAllocators.M90`, `OvAlloc_C_Int.M90` and `OvAlloc_F_Imp.F90`, are private `bind(C)` interfaces and their implementation, never installed either.

## 2. Rules

- **`!To AI:` lines are in-place prompts.** A line that begins with `!To AI:` is the maintainer telling or asking the agent something where the something belongs; read it, do what it says, and delete the line as part of the change that answers it. Never leave one behind: the file has to read as if every such line had already been carried out. A line that merely mentions the sentinel, as this one does, is ordinary prose and stays.
- **Absence is the design.** No CI configuration, no `pkg-config` file, no packaging or release script, no changelog, no documentation site, no new dependency, no build-system migration, no extra linter or formatter: each of these is the maintainer's decision, and the current answer is no. When one of them looks missing, the finding is worth one sentence in the report and nothing else — do not add it, do not scaffold it, do not offer it as an improvement.
- **The public API is a contract.** `README.md` promises that applications depend only on the installed headers and interface modules, and that those files stay stable. Adding a routine, an optional argument or a constant is cheap; renaming, reordering, re-typing or removing one is a breaking change and needs an explicit request.
- **Both languages, same words.** A public routine is documented in the `.M90` block and, when it is callable from C, in the Doxygen block of the `.h`. The header carries the `!<` prose; it is not a second opinion.
- **Match the corpus, not your habits.** Every procedure in a module is the best available template for the next one: read the neighbour before writing (declaration order, rejection order, `!<` section banners, argument names).
- **Edit only `src/`, `test/`, `style/`, `buildsystem/`, `ModuleConfiguration/` and the top-level scripts and documents.** `obj/`, `bin/`, `discard/`, `test/obj/`, `test/commonobj/`, `test/reports/` and `test/Run_Tests.x` are generated and ignored.
- **Nothing is finished until it builds without warnings, passes its tests, and passes the style checkers.** The three commands are in sections 5, 6 and 7.
- **Do not `git add` or `git commit` unless asked.** Leave the change in the working tree for review, and keep unrelated modifications out of it.

## 3. Repository map

```text
Makefile                  build, test and clean targets (section 5)
Install.sh                staged installation of libraries, headers, interfaces
CONTRACT.md               the degraded and boundary cases outside the nominal API (section 8)
buildsystem/              the make fragments, the dependency script, the runner
ModuleConfiguration/      build-time configuration (MCI.cfg)
src/Core/                 allocator and checked-arithmetic shims, TESTABLE macros
src/<MODULE>/             one module (section 4)
style/                    the two checkers and the Fortran style guide
test/TSD/                 the test framework: TSD.c, TSD_Fortran.h, Driver.c
test/CoreSupport/         fallible allocator and overflow shims for the tests
test/Suites/<MODULE>/     one directory per module, no other layout
obj/, bin/, discard/      build products and intermediates (generated)
```

## 4. Anatomy of a module

A module is built from the same handful of roles, wherever the logic lives:

| File | Role |
| --- | --- |
| `<Module>.M90` | The public Fortran module: types, constants, interfaces, `public` names, documentation. Wrapped in an include guard, and preprocessed. |
| `<Module>.h` | The public C header: the same API in Doxygen form. |
| `<PREFIX>_F_Imp.F90` | `submodule (...) <PREFIX>_F_Implementation`: the implementation of the Fortran API. |
| `<PREFIX>_C_Int.F90` | `submodule (...) <PREFIX>_C_Interfaces`: the C entry points, when the logic is Fortran. |
| `<PREFIX>_C_Imp.c` + `<PREFIX>_C_Int.M90` | The C implementation, and the `bind(C)` interfaces to it, when the logic is C. |

Where the logic lives decides the last two rows. When C owns the logic — MAC, MCI, TBCI and GRTP in the tree today — the Fortran API is a thin wrapper around the C routines, the `bind(C)` interfaces to them live in `<PREFIX>_C_Int.M90`, and the implementation submodule descends from the C-interfaces one because that is how it reaches them: `submodule (GraphUtilities:GRTP_C_Interfaces) GRTP_F_Implementation`. When Fortran owns the logic — EINT, LDW and FOA today — the C entry points are `bind(C)` module procedures implemented in `<PREFIX>_C_Int.F90`, and the submodule descends from the module itself: `submodule (FunctionalOptimizationAlgorithms) FOA_F_Implementation`.

**How the interface reaches the implementation.** An implementation file does not `use` the module, it `#include`s the `.M90`, and every Fortran test file does the same:

```fortran
#include "src/FOA/FunctionalOptimizationAlgorithms.M90"

submodule (FunctionalOptimizationAlgorithms) FOA_F_Implementation
```

The include is what makes `use FunctionalOptimizationAlgorithms` resolve in that translation unit.

**The linker trick.** An interface module defines symbols — its data, its type and generic descriptors, the compiler-generated copies for `C_PTR` and `C_FUNPTR` — and with the include above each of them is defined in every object that includes it, so two implementation files of the same module, or two test files of the same module, would clash at link time. The build makes those definitions weak instead of trying to avoid the duplication. For each `src/*/X.M90`, `buildsystem/FModuleDefs.mk` copies the file to `discard/X/X.M90.F90` (the compiler does not accept the `.M90` extension), compiles that copy on its own — which is also what produces the `.mod` and `.smod` files of the module — and writes the symbols it defines into `obj/X.def`, one per line, from `nm -g --defined-only`. `WEAKEN_SYMBOLS` turns those lists into `objcopy --weaken-symbols=...` flags, and every Fortran object rule, in the library and in the test tree alike, ends with an `objcopy` pass that applies them, so each object carries the interface definitions as weak symbols; the linker keeps one of them and discards the rest, and a strong definition, if there is one, wins over all of them.

Two consequences are worth keeping in mind. The object compiled from the `.M90` copy in `discard/` is never linked: it exists for its `.mod` and its `.smod` and for the symbol list. And because every Fortran object depends on all of the `.def` files, editing any `.M90` regenerates that list and rebuilds the whole Fortran side of the project, library and tests both. A third follows from the first two: the list is part of the installed product. `./Install.sh` stages `obj/<X>.def` beside the `.mod` files in `include/Artifacts`, which is what an application needs to repeat the same `objcopy --weaken-symbols` pass when it builds the way this repository does, including the interface source instead of only `use`-ing it.

**A C entry point, end to end.** In the `.M90`, an interface block declaring `module subroutine Name_C(...) bind(C, name="LUGA2_Name")`, importing `C_SIZE_T`, `C_DOUBLE`, `C_PTR` and `C_FUNPTR`, and documented by a `!<` block that opens with "Same contract as the Fortran function, with the C conventions: ..."; then a `public :: Name_C` line in the access list, the `module procedure Name_C` in `<PREFIX>_C_Int.F90`, the declaration in the header, and nothing in the Fortran implementation file. A C callback is adapted the other way round, by an `FSide`-prefixed shim such as `FSideObjectiveFunction` that unpacks the caller context and calls it on behalf of the Fortran algorithm.

**The C prefix.** The `bind(C, name=...)` string is the C name and carries the `LUGA2_` prefix that section 9 requires; the Fortran name beside it does not. A routine is therefore `GraphDijkstra` in the `.M90` and `LUGA2_GraphDijkstra` in the header, and the two are the same contract written twice.

## 5. Build

```sh
make                 # bin/libLUGA2.a and bin/libLUGA2.so (debug profile)
make PROFILE=release # the same, production build
make clean           # obj/, bin/, discard/, and every test artifact
make main -j4        # the library only
make LUGA2MODULES="MAC FOA"  # only the listed modules (default: all)
```

`LUGA2MODULES` selects the modules built into the library and, in the debug profile, into the test binary. The default is every module, the variable may be set on the command line or in the environment, unknown codes are rejected at parse time, `TBCI` selects `MAC` with it, and changing the selection requires a preceding `make clean` because the static archive is updated in place.

The debug profile (the default) is `-g -O0 -Wall -Wextra -pedantic --coverage -fprofile-update=atomic -fPIC` with `-DTESTABLE`; the release profile is `-O3 -Werror`, without instrumentation. A warning is a failure in release, and the debug build reports the same warnings without stopping, so read its output. Both profiles add `-funsigned` to the Fortran flags, which is mandatory for `unsigned` interoperability (MCI), and the C flags are `-std=gnu23`; a `CFLAGS` or `FFLAGS` given on the make command line replaces the profile's own flags, and the required ones are appended to it, so the override cannot drop `-fPIC`, `-funsigned` or `-std=gnu23`. The same variables in the environment are ignored: the Makefile assigns both unconditionally, and only the command line overrides that.

Requirements are GNU Make, binutils (`ar`, `nm`, `objcopy`), a GCC-compatible C and Fortran toolchain, Bash (the recipe shell, the dependency script and the test driver are `bash` scripts), `nproc` (which `Install.sh` uses to size the build) and a Fortran 2023 compiler. The tests additionally need BLAS and LAPACK; `make runtest` and `make coverage` also need `lcov`, `genhtml` and `valgrind`.

`./Install.sh` cleans the tree, builds `PROFILE=release` and stages the libraries, the headers and the interface modules: a `.M90` is installed as `<Module>.F90`, under the same name the application sees in its `use` statement, with its `.mod` and `.def` files in `include/Artifacts`. Variables are passed as arguments and forwarded to `make` (`CC`, `FC`, `CFLAGS`, `FFLAGS`), for example `./Install.sh PREFIX="$HOME/.local"` or `./Install.sh 'FFLAGS=-O3 -std=gnu -fPIC -fopenmp'`. `MODULES` selects the modules built and installed and is forwarded as `LUGA2MODULES`; it defaults to every module, `TBCI` selects `MAC` with it, and a different selection installed over the same `PREFIX` replaces the library. It copies files into `PREFIX`; there is no package manager, no `pkg-config` file and no uninstall target, and that is the whole of the installation story.

## 6. Tests

The framework is `test/TSD` (documented in `test/TSD/TSDReference.md`): a suite registry, `ASSERT`/`ASSERT_X`, and `main` in `Driver.c`. All tests link into one binary, `test/Run_Tests.x`.

```sh
make test -j4        # build the test binary
./test/Run_Tests.x                     # every suite
./test/Run_Tests.x GRTPFortranDijkstraSuite
./test/Run_Tests.x GRTPFortranDijkstraSuite GRTPFortranDijkstraWeightedCycle
make runtest         # the battery, then lcov/genhtml coverage and valgrind
make runtest TARGS="GRTPFortranDijkstraSuite"   # one suite
```

Two things surprise a newcomer: the runner writes to **stderr**, so pipe `2>&1` before filtering its output, and it exits with `EXIT_FAILURE` when any test fails, so a `grep` on stdout finds nothing at all. `make runtest` wraps the same binary with coverage and valgrind and prints a `Summary:` block with one line each for `tests`, `coverage` and `valgrind`; it is `OK` only if the log ends in `0 test(s) failed.`, the HTML report exists and valgrind reports no errors.

A suite directory has two kinds of file, and both contain tests. The `*.c` files are C tests, written directly with the framework macros (`TEST`, `TEST_F`, `CONTEXT`). The `*_F_*.cf` files hold Fortran tests: `cpp -DTSD_FORTRAN_IMPL` produces the Fortran half, `gcc -DTSD_KERNEL` produces the C half that registers the test, and the two objects are joined with `gcc -r`. A `.cf` opens by including the framework header and, inside the Fortran region, the interface module it exercises — the include is what makes the `use` statement resolve in the test object:

```c
#include "test/TSD/TSD_Fortran.h"
#ifdef TSD_FORTRAN_IMPL
#include "src/GRTP/GraphUtilities.M90"
#endif
```

A test is a `TEST_E(Name)` … `END_TEST_E` pair whose body lives entirely inside `#ifdef TSD_FORTRAN_IMPL`, after the macro `TSD_TEST_E_INTERFACES`. This one is `GRTPFortranDijkstraIsolatedVertices`, from `test/Suites/GRTP/GRTP_Algorithms_F_Functional.cf`, and it is worth reading as the template for a Fortran test:

```fortran
TEST_E(GRTPFortranDijkstraIsolatedVertices)
#ifdef TSD_FORTRAN_IMPL
  use, intrinsic :: IEEE_ARITHMETIC, only: IEEE_IS_FINITE
  use GraphUtilities, only: GraphSupportBuilder, GraphSupport, GraphWorkspace, &
                            GraphDijkstra, C_SIZE_T, C_DOUBLE, UnreachableVertex

  implicit none
  TSD_TEST_E_INTERFACES

  type(GraphSupportBuilder) :: Builder
  type(GraphSupport)        :: Support
  type(GraphWorkspace)      :: Workspace
  integer(C_SIZE_T)         :: Parent(4)
  real(C_DOUBLE)            :: Distance(4)

  !Four isolated vertices: nothing is reachable but the source itself.
  call Builder%New(4_C_SIZE_T)
  ASSERT_X(Builder%Initialized())

  call Support%New(Builder)
  ASSERT_X(Support%Initialized())
  call Builder%Free()
  ASSERT(.not.Builder%Initialized())

  call Workspace%New(Support)
  ASSERT_X(Workspace%Initialized())

  ASSERT(.not.GraphDijkstra(Workspace, 1_C_SIZE_T, [8_C_SIZE_T]))
  ASSERT_X(GraphDijkstra(Workspace, 1_C_SIZE_T, [0_C_SIZE_T]))

  call Workspace%Distance(Distance)
  call Workspace%Parent(Parent)

  ASSERT(abs(Distance(1)) < 10 * epsilon(1.0_C_DOUBLE))
  ASSERT(.not.IEEE_IS_FINITE(Distance(2)))
  ASSERT(.not.IEEE_IS_FINITE(Distance(3)))
  ASSERT(.not.IEEE_IS_FINITE(Distance(4)))

  ASSERT(Parent(1) == UnreachableVertex)
  ASSERT(Parent(2) == UnreachableVertex)
  ASSERT(Parent(3) == UnreachableVertex)
  ASSERT(Parent(4) == UnreachableVertex)

  call Workspace%Free()
  ASSERT(.not.Workspace%Initialized())
  call Support%Free()
  ASSERT(.not.Support%Initialized())
#endif
END_TEST_E
```

Read the body as a checklist. The setup steps are `ASSERT_X`, which records the failure and stops the test, because a builder that did not initialize makes the rest of the body meaningless; the checks are plain `ASSERT`, which records and continues, so one run reports every violation. Resources are freed in reverse order and every `Free` is followed by a check that the object is no longer initialized. The awkward case — a source vertex that does not exist and must be refused, then a source with no neighbours — is asserted with the same attention as the happy path, and the unreachable vertices are asserted to be infinite and parentless rather than merely "not 0".

The registration is one `TEST_SUITE` block per suite, at the end of the file, inside `#ifdef TSD_KERNEL`, and the last suite of a file closes it:

```c
#ifdef TSD_KERNEL
TEST_SUITE(GRTPFortranDijkstraSuite,
           GRTPFortranDijkstraIsolatedVertices,
           GRTPFortranDijkstraUnitWeightsCycle,
           GRTPFortranDijkstraWeightedCycle,
           GRTPFortranDijkstraWeightedSingleSource,
           GRTPFortranDijkstraWeightedMultiSource);
#endif
```

Naming is the documentation, though not a formal grammar. A suite opens with the module and the language and then names its subject: `GRTPFortranDijkstraSuite`, `GRTPFortranBellmanFordSuite`, `FOAFortranFunctionalNominalSuite`, `MCIStructuralContractSuite`. A test repeats the module and the language and then says what it checks and often how it is classified: `GRTPFortranDijkstraWeightedCycle`, `GRTPFortranBuilderNominal`, `FOAFortranMadsBowlNominal` for Fortran and `FOABowlMultidimensionalNominal` for C. The class words are `Nominal`, `EdgeCase` and `Accuracy` for behaviour, and `Structural` for the contracts — allocation, lifetime, `NULL` and rejected arguments. Read `test/Suites/*/*` before inventing a name: a new test almost always belongs in an existing suite and an existing file.

## 7. Style

`style/FortranFormatting.md` is the guide and `style/FortranStyleCheck.py` is its machine-checkable half; `.pre-commit-config.yaml` runs it together with `clang-format` (C), `style/CDocStyleCheck.py` (header documentation), and the generic `trailing-whitespace` and `end-of-file-fixer` hooks, which apply to Markdown too.

```sh
python3 style/FortranStyleCheck.py src/FOA test/Suites/FOA  # check paths
python3 style/FortranStyleCheck.py --fix src/FOA            # mechanical fixes
python3 style/FortranStyleCheck.py --rules                  # the rule list
python3 style/CDocStyleCheck.py src/FOA                     # header blocks
```

Exit status is 0 when nothing is violated; `len/80` and `doc/period` are warnings that do not change it. The checker reads `.M90`, `.F90` and the Fortran halves of `.cf`; `clang-format` formats the C sources and headers, and `CDocStyleCheck.py` decides the interior of a header's Doxygen block — neither tool edits a comment, so a lapse there is reported once and fixed by hand.

The habits that are graded:

- Two spaces per level, even columns for statements, one blank line between sections and never two in a row.
- Declarations aligned as a block: attribute columns, then `::`, then the entities; consecutive assignments aligned on `=`/`=>`.
- Lower-case keywords, `endif`/`enddo` (never `end if`/`end do`), every named unit closed with its name (`end procedure MadsMinimization`), and no name on `end interface`/`end enum`.
- Continuations are aligned one column past the bracket they continue; with no bracket open, two columns past the statement. A leading `&` is never used.
- `!` for an implementation comment with no space (`!Fast return.`), `!<` for documentation with a space, `!Note:` for a behavioural note whose continuation is indented under its text. Comments end with a period.
- 80 columns is a soft target: a comment or a call may exceed it, and a line that is already readable is not re-broken to please the column.

For Markdown the rule is the opposite, and it is the one `README.md`, `CONTRACT.md` and this file follow: one paragraph is one line, however long, and one list item is one line. A paragraph is never hard-wrapped to a column, so adding a sentence is one line of diff and reflowing a paragraph is an edit a reviewer can see.

Never reformat code you did not otherwise touch: a diff that mixes a change with a restyling is a diff a reviewer cannot check.

## 8. Documentation

Each public procedure carries a `!<` block opened by a one-sentence summary and then split by section banners, each a `!<` title in upper case between two rows of dashes. The vocabulary is stable, and a numerical routine is expected to fill the first four of these:

| Banner | Content |
| --- | --- |
| `MATHEMATICAL PROBLEM` | The problem, the assumptions on the input, and what "the answer" means. |
| `NUMERICAL METHOD` | The algorithm, in sentences, with the quantities it keeps. |
| `ACCURACY` | The guarantee, the lack of one, and what `Tolerance` actually bounds. |
| `STORAGE LAYOUT` / `ARRAY LAYOUT` | What a returned buffer holds and in which order. |
| `NOTES` | Rejections, ownership, thread safety, and the surprises. |

A `NOTES` banner and `!Note:` lines (section 7) hold the same content at two lengths — a list the reader scans, against caveats placed beside the declaration that raises them — and a routine may use either, so `!Note:` lines do satisfy this row: FOA states all of its notes that way, and so does `GraphUtilities`, which records in `!Note:` lines the bounds, the lifetimes, the transpose pair a bidirectional search requires and the `.FALSE.` of a rejected call. The first three banners are filled on both sides of the language boundary, in the `.M90` and in the header alike: `GraphDijkstra`, `GraphBidirectionalDijkstra` and `GraphBellmanFord` each open with `MATHEMATICAL PROBLEM`, `NUMERICAL METHOD` and `ACCURACY`, and a routine added to the module owes the same four in the same order.

Bullets inside a block are `!< -Item...`, continuing with `!<  ...` aligned under the text. The block of a routine states the contract of the *Fortran* call; the `_C` twin opens with "Same contract as the Fortran function, with the C conventions: ..." and lists only the differences (sizes as `integer(C_SIZE_T)`, `type(C_PTR)` for arrays and callbacks, the context as an address).

The header repeats the same content in Doxygen form, and the mapping is mechanical: `@brief` is the summary (one or two sentences), `@details` the rest, with the same section banners as `@details` sub-blocks; then `@param`, `@return`/`@retval`, `@note`, `@see`, in that order. `@brief` for a routine implemented elsewhere at run time says so. `README.md` carries one paragraph per module in the voice of the module: what it computes, the formula if it has one, and the caveats — a change that alters what a module computes usually changes that paragraph too.

`CONTRACT.md` is the annex to that documentation: one bullet per case where the code does something an interface block does not promise — saturation, subnormal widths, wrapped dimensions, allocation-failure side effects, a build-system corner — grouped by module, each stating the case, the behaviour and what the caller should do about it. A behaviour outside the stated hypotheses that is known and accepted gets a bullet there, or a sentence in the interface documentation when it belongs beside the declaration; a change that alters such a behaviour updates the bullet in the same commit.

## 9. Cross-cutting contracts

These recur in every module and a new routine is expected to obey them rather than invent a variant.

- **Rejection is silence.** A rejected argument does not raise, abort or set a flag: the routine returns without evaluating anything, and the result is filled with NaN (or `NULL`, on the C side). The caller validates. Validate in the order the sibling routines use — sizes, emptiness, callback association, tolerances, the caps, then the bounds — and check the cheap ones before the expensive ones.
- **`Tolerance` is a stopping rule, not a promise.** It bounds the iteration quantity (the bracket width, the step, the residual), never the distance to the answer, and the documentation says which quantity it bounds.
- **An objective that returns NaN ends the search**, and the answer is NaN.
- **No global state.** Concurrent calls are safe provided the callback is thread-safe; storage is a few work arrays sized by the input, allocated with `FortranMalloc`/`FortranFree` (or not at all) and released on every path.
- **A constructor that hands out ownership is a subroutine.** A type whose `assignment(=)` aliases without taking ownership and whose `final` procedure frees cannot be returned from a function: the result is a temporary that owns, the assignment makes the caller a non-owning alias of it, and the temporary's finalization at the end of the statement frees the object the caller now holds. The Fortran routine therefore takes its destination as a `class(...), intent(inout)` first argument — `call Support%New(Builder)`, `call GraphSupportTranspose(Transpose, Support)` — and leaves it uninitialized when it rejects the call or an allocation fails. The C twin keeps the `New` prefix, which says the returned pointer comes back owned: `LUGA2_NewGraphSupport`, `LUGA2_NewGraphSupportTranspose`.
- **Every C name carries the `LUGA2_` prefix.** Everything the library exports or declares to a C caller — functions, opaque types, enumerators, macros, data symbols and include guards, helpers that are not API included — begins with `LUGA2_`, so the container type `MAC` is `LUGA2_MAC` and the routine `GraphDijkstra` is `LUGA2_GraphDijkstra` in the header and the library. Fortran names are not prefixed: a module's procedures, types, constants and the interfaces that `use` them keep the names the `.M90` gives them, and the `bind(C, name=...)` string of a C entry point is where the two spellings meet. A new C symbol that does not follow the rule is a defect; the check is `nm -g --defined-only` on the built library, where every symbol starts with the prefix or is Fortran's own: the runtime's, or the data and procedure symbols the compiler generates for a module. The macros of `FunctionMacros.h` are the one exception: that header is private and never installed, so `APIDEF`, `APIDEC`, `INTDEF`, `INTDEC` and `RESET_FN` keep their short names.
- **`integer(C_SIZE_T)` is signed on the Fortran side.** A C `size_t` above `HUGE(0_C_SIZE_T)` arrives negative, so a dimension is treated as 0 and a cap as 0 before any array view is formed; this is stated in `README.md` and in the header comment, and it is a property of the ABI, not a bug to fix.
- **`unsigned` interoperability needs `-funsigned`.** The library builds with it and MCI's users must too.
- **The size-zero case is a contract of its own.** Each routine documents what a zero count or a zero dimension returns — EINT returns 0, FOA returns an empty array having evaluated nothing — so a new one states it instead of inventing a rejection.
- **Everything documented is tested.** A routine in the API has at least one nominal test and one edge case, and a routine with a numerical guarantee has a test that would fail if the guarantee were weaker.

## 10. Recipes

### Add a public Fortran routine to an existing module

1. `<Module>.M90`: the `!<` block (summary, then the banners of section 8), the `interface` with `recursive module function Name(...)` — or `module subroutine Name(Destination, ...)` when the routine hands out ownership, section 9 — continuations aligned one column past the opening bracket, and `public :: Name` in the access list.
2. `<PREFIX>_F_Imp.F90`: `module procedure Name` in the submodule, with the declarations ordered by first use, then the rejection block, then the body. Arguments and locals are named as in the interface, and the implementation comment explains *why*, not *what*.
3. If C must reach it: an interface block with `module subroutine Name_C(...) bind(C, name="LUGA2_Name")` in the `.M90`, `module procedure Name_C` in `<PREFIX>_C_Int.F90`, and the Doxygen block in `<Module>.h` next to its siblings, declaring the `LUGA2_`-prefixed spelling.
4. Tests (next recipe), then `README.md` if the module's summary moved.

### Add a test

1. Pick the suite: a `*_F_*.cf` file of `test/Suites/<MODULE>/` for Fortran, a `*.c` file for C. A new test file is almost never the answer.
2. Append `TEST_E(Name)` … `END_TEST_E` (Fortran) or `TEST(Name)` (C) before the `TEST_SUITE` blocks, and register the name in the block of its suite. In a `.cf`, the registration sits inside `#ifdef TSD_KERNEL`.
3. One call per test, several assertions on it: the house style checks the answer *and* the invariants around it (the box, the recorded evaluations, the untouched context, the object freed). A test may walk several inputs when they exercise one contract, and then its name says what unites them.
4. Run it alone while developing, then the whole suite, then the battery.

### Add a module directory

1. `src/<MODULE>/` with the files of section 4, and `test/Suites/<MODULE>/` with its suites.
2. `buildsystem/ModuleRegistry.mk`: the code in `LUGA2KNOWNMODULES` (which is also the default of `LUGA2MODULES`) and a `$(filter ...)` guard around each of its two include sites, in the position the other modules occupy; `buildsystem/TestRegistry.mk`: the same guard around its single include site.
3. `Install.sh`: the code in `KNOWNMODULES` and one `case` arm in `InterfaceModule` mapping it to its interface module name — the installation loop then copies the header, the `.M90` as `<Module>.F90`, `discard/<Name>/*.mod` and `obj/<Name>.def` — unless the module is private.
4. `README.md`: the section of the module and, if it changes the requirements, the build section.

### The verification loop

```sh
make main -j4 && make test -j4          # warnings are failures
./test/Run_Tests.x 2>&1 | grep 'test(s) failed'   # 0 test(s) failed.
python3 style/FortranStyleCheck.py src/<MODULE> test/Suites/<MODULE>
python3 style/CDocStyleCheck.py src/<MODULE>
git status --short                      # only the files you meant
```

## 11. Pitfalls

- **The runner writes to stderr** and exits nonzero on failure: `2>&1`, and read the `N test(s) failed.` line rather than assuming silence is success.
- **The `libgcov profiling error: ... different checksum` lines are expected for `.cf` tests.** The C half and the Fortran half of one `.cf` are compiled from the same file name and joined into one object, so both write the same `test/obj/<Name>_F_*.gcda` with different checksums; one line per `.cf` file comes out at exit of every run, passing or failing. `make runtest` deletes `obj/*.gcda` before it starts, so a hand run after a rebuild can also print them for the library objects: `rm -f obj/*.gcda test/obj/*.gcda` clears those.
- **The debug profile compiles with `--coverage`**, so a hand-written driver linked against `obj/*.o` needs `--coverage` too, or it fails on `__gcov_*`. The counters are atomic (`-fprofile-update=atomic`) because the Core tests allocate on threads; without it a lost update makes gcov report a negative taken count and `lcov` fails the coverage step. Never commit `.gcov` or `.gcda`.
- **`discard/` is regenerated**, not read: it holds the `.mod` files, the `.M90` copies that feed the linker trick and the preprocessed test sources. Deleting it is always safe.
- **The debug profile silences `-Wc-binding-type`; the release profile does not**, and it turns warnings into errors, so run `make PROFILE=release` before claiming a change is warning-free if it touches C interoperability.
- **Fortran traps worth knowing**: `-Wcompare-reals` fires on `if (Value == 0.0_C_DOUBLE)` and on a mask such as `count(Array /= 0.0)`, so a comparison against zero is written as `abs(Value) <= 0.0_C_DOUBLE` when it means "is the magnitude zero" and as a tolerance when it does not; `sqrt` of a difference that can be negative is a NaN, not an error; and an assumed-shape `intent(in)` dummy is not guaranteed contiguous, so a routine that copies into a local array before calling C does not need `contiguous`.
- **A `.cf` must stay balanced under both preprocessor modes.** A `use` outside `TSD_FORTRAN_IMPL`, or a `TEST_SUITE` outside `TSD_KERNEL`, breaks the C half of the file and the error points at a line you did not touch.
- **Test files are collected by wildcard**, so a new file in an existing suite directory is picked up on the next `make test`, but a new directory is invisible until it is added to `TestRegistry.mk`.
- **The Core suite covers the allocator override.** `test/Suites/Core/Core_AllocatorOverride.c` drives `LUGA2_AllocatorOverrideSet`, `LUGA2_AllocatorReset` and the allocation entry points directly, one case per thread included, `test/Suites/Core/Core_F_Functional.cf` drives the Fortran face of the same override through the generic and through `FortranMalloc`/`FortranFree`, and the modules exercise the rest of `src/Core` through their own code.

## 12. Commits and review

- Commit subjects are one line, in the imperative or the descriptive voice the history uses, ending with a period: `Powell's algorithm implementation.`, `State the GRTP negative weight contract on Dijkstra's algorithms.`, `Rationalize test goals.` A body is optional and rare; when there is one, it explains the why.
- One concern per change. A documentation fix that rides along with a new algorithm is two commits, or at least two clearly separated halves.
- Leave the working tree in a state where `git status --short` lists exactly the intended files, and say in the summary what was changed, what was validated, and what was deliberately left alone.
