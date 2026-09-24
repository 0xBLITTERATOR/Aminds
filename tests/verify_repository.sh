#!/usr/bin/env bash
#
# verify_repository.sh
#
# Host-Side Automated Validation for R0001 - Project Foundation.
# Checks repository integrity and build determinism, per the acceptance
# criteria in releases/R0001_Project_Foundation/R0001_Project_Foundation.md.
#
# This script is written to be readable and runnable by someone with no
# prior build-engineering experience: every check prints a plain-language
# PASS/FAIL line. If something fails, copy the full output and share it
# with your AI Engineering Partner.

set -u
FAIL=0

pass() { echo "  [PASS] $1"; }
fail() { echo "  [FAIL] $1"; FAIL=1; }

echo "=== Aminds R0001 verification ==="
echo ""
echo "1. Repository structure"

REQUIRED_PATHS=(
    "README.md"
    "LICENSE"
    "CMakeLists.txt"
    "docs"
    "docs/adr"
    "releases"
    "releases/R0001_Project_Foundation"
    "src"
    "tests"
    "tools"
)

for p in "${REQUIRED_PATHS[@]}"; do
    if [ -e "$p" ]; then
        pass "found: $p"
    else
        fail "missing: $p"
    fi
done

echo ""
echo "2. Build"

rm -rf build_verify
mkdir -p logs   # R0498/2026-09-24: every log this script writes lives in logs/
if cmake -S . -B build_verify -DCMAKE_BUILD_TYPE=Debug > logs/build_verify_configure.log 2>&1; then
    pass "cmake configure succeeded"
else
    fail "cmake configure failed - see logs/build_verify_configure.log"
fi

if cmake --build build_verify > logs/build_verify_build.log 2>&1; then
    pass "build succeeded"
else
    fail "build failed - see logs/build_verify_build.log"
fi

echo ""
echo "3. Placeholder program runs"

if [ -x build_verify/amcheck ]; then
    if ./build_verify/amcheck > logs/build_verify_run.log 2>&1; then
        pass "amcheck ran successfully"
        echo "       output: $(cat logs/build_verify_run.log)"
    else
        fail "amcheck did not run cleanly - see logs/build_verify_run.log"
    fi
else
    fail "amcheck binary not found after build"
fi

echo ""
if [ "$FAIL" -eq 0 ]; then
    echo "=== RESULT: ALL CHECKS PASSED ==="
    echo "Record this in releases/R0001_Project_Foundation/host/validation_report_template.md"
else
    echo "=== RESULT: ONE OR MORE CHECKS FAILED ==="
    echo "Do not mark R0001 as validated. Share the .log files above with your AI Engineering Partner."
fi

exit $FAIL
