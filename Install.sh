#!/usr/bin/env bash

# LUGA2 installation script.

set -euo pipefail

# Modules, in the canonical order; every one is built and installed by default.
KNOWNMODULES="EINT FOA GRTP LDW MAC MCI TBCI"

# Defaults.
MODULES="$KNOWNMODULES"
PREFIX="/usr/local"
DESTDIR=""
CC=""
FC=""
CFLAGS=""
FFLAGS=""

Usage() {
	cat <<EOF
Usage: $0 [VAR=VALUE ...]

Initializes external tools, builds the library in release mode with the
selected modules, and installs the libraries into \${DESTDIR}\${LIBDIR}
and the public headers and Fortran interface modules of those modules
into \${DESTDIR}\${INCDIR}.

Requires GNU Make, GNU Binutils (ar, nm, objcopy), a GCC-compatible C and
Fortran toolchain (e.g. GCC/GFortran), Bash, nproc, and standard
utilities (mkdir, cp, mv, rm, printf, sed, awk). Dependency generation
invokes gcc directly.

Recognized variables:
  PREFIX   Installation prefix.                (default: /usr/local)
  DESTDIR  Staging directory, for packagers.   (default: empty)
  LIBDIR   Library destination.                (default: \$PREFIX/lib)
  INCDIR   Header destination.                 (default: \$PREFIX/include)
  MODULES  Modules to build and install.       (default: all)
           Space-separated codes: EINT FOA GRTP LDW MAC MCI TBCI.
           TBCI also selects MAC, whose container routines it calls.
  CC       C compiler (forwarded to make).     (default: make's default)
  FC       Fortran compiler (forwarded).       (default: make's default)
  CFLAGS   C compiler flags (forwarded).       (default: make's default)
  FFLAGS   Fortran compiler flags (forwarded). (default: make's default)

Values containing spaces must be quoted, e.g.:
  ./Install.sh 'CFLAGS=-O2 -g -Werror'
  ./Install.sh MODULES="MAC FOA"

A CFLAGS or FFLAGS given here replaces the flags of the release profile; the
flags the build requires (-std=gnu23 and -fPIC for C, -fPIC and -funsigned for
Fortran) are appended to it, so they cannot be dropped. The same variables in
the environment are ignored: only the argument is forwarded.

The library holds only the selected modules; installing a different
selection over the same PREFIX replaces it.
EOF
}

for Arg in "$@"; do
	case "$Arg" in
	PREFIX=*) PREFIX="${Arg#PREFIX=}" ;;
	DESTDIR=*) DESTDIR="${Arg#DESTDIR=}" ;;
	LIBDIR=*) LIBDIR="${Arg#LIBDIR=}" ;;
	INCDIR=*) INCDIR="${Arg#INCDIR=}" ;;
	MODULES=*) MODULES="${Arg#MODULES=}" ;;
	CC=*) CC="${Arg#CC=}" ;;
	FC=*) FC="${Arg#FC=}" ;;
	CFLAGS=*) CFLAGS="${Arg#CFLAGS=}" ;;
	FFLAGS=*) FFLAGS="${Arg#FFLAGS=}" ;;
	-h | --help)
		Usage
		exit 0
		;;
	*)
		echo "Error: unrecognized argument: '$Arg'." >&2
		echo "Run '$0 --help' for usage." >&2
		exit 1
		;;
	esac
done

# Run from the repository root, wherever the script is invoked from.
cd "$(cd "$(dirname "$0")" && pwd -P)"

# Sanity checks.
command -v make >/dev/null 2>&1 || {
	echo "Error: 'make' not found." >&2
	exit 1
}
# The build is sized by nproc; without it the argument would expand to nothing
# and make -j would have no limit.
command -v nproc >/dev/null 2>&1 || {
	echo "Error: 'nproc' not found." >&2
	exit 1
}
if [ -n "$CC" ] && ! command -v "${CC%% *}" >/dev/null 2>&1; then
	echo "Error: compiler '$CC' not found." >&2
	exit 1
fi
if [ -n "$FC" ] && ! command -v "${FC%% *}" >/dev/null 2>&1; then
	echo "Error: compiler '$FC' not found." >&2
	exit 1
fi

# Public interface module of a module code.
InterfaceModule() {
	case "$1" in
	EINT) echo "ExtrapolationIntegration" ;;
	FOA)  echo "FunctionalOptimizationAlgorithms" ;;
	GRTP) echo "GraphUtilities" ;;
	LDW)  echo "LapackDeferredWrappers" ;;
	MAC)  echo "MultidimensionalArrayContainers" ;;
	MCI)  echo "MessageCodingInterface" ;;
	TBCI) echo "TightBindingCrystalInterpolation" ;;
	esac
}

# Resolve the module selection: reject unknown codes, drop repeats, and add MAC
# when TBCI is selected because TBCI calls the MAC container routines.
SELECTED=""
set -f
for Module in $MODULES; do
	case " $KNOWNMODULES " in
	*" $Module "*) ;;
	*)
		echo "Error: unknown module: '$Module'." >&2
		echo "Known modules: $KNOWNMODULES." >&2
		exit 1
		;;
	esac
	case " $SELECTED " in
	*" $Module "*) ;;
	*) SELECTED="${SELECTED:+$SELECTED }$Module" ;;
	esac
	if [ "$Module" = "TBCI" ]; then
		case " $SELECTED " in
		*" MAC "*) ;;
		*) SELECTED="$SELECTED MAC" ;;
		esac
	fi
done
set +f
if [ -z "$SELECTED" ]; then
	echo "Error: no module selected." >&2
	echo "Known modules: $KNOWNMODULES." >&2
	exit 1
fi

# Defaults derived from PREFIX.
LIBDIR="${LIBDIR:-$PREFIX/lib}"
INCDIR="${INCDIR:-$PREFIX/include}"

# Forward the provided toolchain variables to make.
MAKEVARS=()
[ -n "$CC" ] && MAKEVARS+=("CC=$CC")
[ -n "$FC" ] && MAKEVARS+=("FC=$FC")
[ -n "$CFLAGS" ] && MAKEVARS+=("CFLAGS=$CFLAGS")
[ -n "$FFLAGS" ] && MAKEVARS+=("FFLAGS=$FFLAGS")
MAKEVARS+=("LUGA2MODULES=$SELECTED")

echo "LUGA2 installer"
echo "  PREFIX  : $PREFIX"
echo "  DESTDIR : $DESTDIR"
echo "  LIBDIR  : ${DESTDIR}${LIBDIR}"
echo "  INCDIR  : ${DESTDIR}${INCDIR}"
echo "  MODULES : $SELECTED"
echo "  CC      : ${CC:-make default}"
echo "  FC      : ${FC:-make default}"
echo "  CFLAGS  : ${CFLAGS:-make default}"
echo "  FFLAGS  : ${FFLAGS:-make default}"
echo

# Clean the build tree and build the release profile.
make clean
make -j$(nproc) PROFILE=release ${MAKEVARS[@]+"${MAKEVARS[@]}"}

# Install the libraries.
mkdir -p "${DESTDIR}${LIBDIR}"
cp bin/libLUGA2.a "${DESTDIR}${LIBDIR}/libLUGA2.a"
cp bin/libLUGA2.so "${DESTDIR}${LIBDIR}/libLUGA2.so"
chmod 644 "${DESTDIR}${LIBDIR}/libLUGA2.a" "${DESTDIR}${LIBDIR}/libLUGA2.so"

# Install the public headers and Fortran interface modules of the selected modules.
mkdir -p "${DESTDIR}${INCDIR}/Artifacts"
cp src/Core/OverrideAllocators.h "${DESTDIR}${INCDIR}/OverrideAllocators.h"
cp src/Core/OverrideAllocators.M90 "${DESTDIR}${INCDIR}/OverrideAllocators.F90"
cp discard/OverrideAllocators/*.mod "${DESTDIR}${INCDIR}/Artifacts"
cp obj/OverrideAllocators.def "${DESTDIR}${INCDIR}/Artifacts"
for Module in $SELECTED; do
	Interface=$(InterfaceModule "$Module")
	cp "src/$Module/$Interface.h" "${DESTDIR}${INCDIR}/$Interface.h"
	cp "src/$Module/$Interface.M90" "${DESTDIR}${INCDIR}/$Interface.F90"
	cp "discard/$Interface"/*.mod "${DESTDIR}${INCDIR}/Artifacts"
	cp "obj/$Interface.def" "${DESTDIR}${INCDIR}/Artifacts"
	chmod 644 "${DESTDIR}${INCDIR}/OverrideAllocators.h" \
  "${DESTDIR}${INCDIR}/OverrideAllocators.F90" \
  "${DESTDIR}${INCDIR}/$Interface.h" "${DESTDIR}${INCDIR}/$Interface.F90"
done

echo
echo "Installed:"
echo "  ${DESTDIR}${LIBDIR}/libLUGA2.a"
echo "  ${DESTDIR}${LIBDIR}/libLUGA2.so"
echo "  ${DESTDIR}${INCDIR}/OverrideAllocators.h"
echo "  ${DESTDIR}${INCDIR}/OverrideAllocators.F90"
for Module in $SELECTED; do
	Interface=$(InterfaceModule "$Module")
	echo "  ${DESTDIR}${INCDIR}/$Interface.h"
	echo "  ${DESTDIR}${INCDIR}/$Interface.F90"
done
echo "  Compilation-specific .mod artifacts"
echo "  Interface-only module symbol lists"
echo "  Cleaning..."
echo
make clean
