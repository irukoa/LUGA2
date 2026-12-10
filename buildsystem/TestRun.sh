#!/usr/bin/env bash

# LUGA2 test, coverage, and valgrind pipeline.

set -euo pipefail

USAGE="Usage: $0 TESTREP OBJ TESTEXE [TESTARGS ...]"
if [ "$#" -lt 3 ]; then
	echo "$USAGE" >&2
	exit 1
fi
TESTREP=$1
OBJ=$2
TESTEXE=$3
shift 3

ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
cd "$ROOT"

rm -rf "$TESTREP"
mkdir -p "$TESTREP"
rm -f "$OBJ"/*.gcda

# Run the suite even if it fails, so coverage is still produced.
TestsStatus=0
"$TESTEXE" "$@" 2>&1 | tee "$TESTREP/TestRun.log" || TestsStatus=$?

# The Core unit has no meaningful coverage; keep the historical exclusion.
rm -f "$OBJ/Core.gcda"

CoverageStatus=0
GcovTool=""
if [ -n "${GCOV:-}" ] && [ -x "${GCOV}" ]; then
	GcovTool="--gcov-tool $ROOT/${GCOV#./}"
fi
lcov --capture --directory "$OBJ" --rc branch_coverage=1 \
	--ignore-errors inconsistent $GcovTool --output-file="$TESTREP/coverage.info" &&
	awk -f buildsystem/OmitTerminatorLines.awk "$TESTREP/coverage.info" >"$TESTREP/coverage.filtered.info" &&
	mv "$TESTREP/coverage.filtered.info" "$TESTREP/coverage.info" &&
	genhtml "$TESTREP/coverage.info" --output-directory="$TESTREP" || CoverageStatus=$?

# Valgrind propagates the client's exit status by default. Since the test runner
# exits nonzero whenever a test fails, that status must not be mistaken for a
# memory problem: reserve this code for Valgrind-reported errors instead.
VALGRIND_ERROR_EXIT=99
ValgrindStatus=0
valgrind --leak-check=full --show-leak-kinds=all \
	--error-exitcode="$VALGRIND_ERROR_EXIT" "$TESTEXE" "$@" 2>&1 |
	tee "$TESTREP/ValgrindTestRun.log" || ValgrindStatus=$?

Tests=FAIL
if [ "$TestsStatus" -eq 0 ] && grep -q '^0 test(s) failed\.$' "$TESTREP/TestRun.log"; then
	Tests=OK
fi
Coverage=FAIL
if [ "$CoverageStatus" -eq 0 ] && [ -f "$TESTREP/index.html" ]; then
	Coverage=OK
fi
Valgrind=FAIL
if [ "$ValgrindStatus" -ne "$VALGRIND_ERROR_EXIT" ] &&
	[ -f "$TESTREP/ValgrindTestRun.log" ] &&
	grep -q 'ERROR SUMMARY: 0 errors' "$TESTREP/ValgrindTestRun.log"; then
	Valgrind=OK
fi

echo
echo "Summary:"
echo "  tests    : $Tests"
echo "  coverage : $Coverage"
echo "  valgrind : $Valgrind"

if [ "$Tests" = FAIL ] || [ "$Coverage" = FAIL ] || [ "$Valgrind" = FAIL ]; then
	exit 1
fi
exit 0
