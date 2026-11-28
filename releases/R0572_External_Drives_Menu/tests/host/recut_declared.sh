#!/usr/bin/env bash
# recut_declared.sh - R0572: re-cuts the declared patch of src/hal/rpi4/CMakeLists.txt against B (f53ce3b4) and prints its sha256 (the pin of tests/r0542_frozen_view.py's R0572_DECLARED).
# Run from the repository root after ANY edit of the file. R0570's and R0571's method: git diff --abbrev=7 against the base commit.
set -eu
B=f53ce3b4
OUT=releases/R0572_External_Drives_Menu/tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch
mkdir -p "$(dirname "${OUT}")"
git diff --abbrev=7 "${B}" -- src/hal/rpi4/CMakeLists.txt > "${OUT}"
sha256sum "${OUT}" | cut -d' ' -f1
