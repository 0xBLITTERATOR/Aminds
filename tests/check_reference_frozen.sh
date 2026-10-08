#!/usr/bin/env bash
# R0511, retargeted by R0530 (ADR-0023 Amendment A1, A1.D5): the Frozen Reference under reference/ is the
# NAMED COMMIT PLUS THE PATCHES in reference/corrections/ (applied strictly, in file-name order), and nothing
# else. Fails verify on any drift. It checks, in turn:
#   (a) reference/MANIFEST.sha256: every listed hash matches, and the listing equals the files present
#       (corrections/, src/, include/) - so a file added or removed is caught even without the commit;
#   (b) the correction list in reference/README.md equals reference/corrections/ EXACTLY - the same file
#       names and the same sha256 values, none missing, none extra (so a patch, the manifest and the tree
#       cannot be changed together without detection);
#   (c) every patch touches only src/machine/ and include/aminds/ paths;
#   (d) with the named commit in this clone: its src/machine and include/aminds extracted into a temporary
#       directory, every patch applied with `git apply --check` then `git apply` (exact context, no fuzz,
#       all or nothing), and the result equal to reference/src and reference/include byte for byte, file
#       count included. A clone without the commit gets (a)-(c) only, and says so.
# GIT_DIR may be set by a caller that runs this script on a copy of the tree (check_reference_correction.sh).
set -u
cd "$(dirname "$0")/.." || exit 2
NAMED=$(sed -n 's/^\*\*Named commit: `\([0-9a-f]*\)`.*/\1/p' reference/README.md | head -1)
[ -n "$NAMED" ] || { echo "check_reference_frozen: no named commit in reference/README.md"; exit 1; }
fail=0

# (a) the manifest
( cd reference && sha256sum --quiet -c MANIFEST.sha256 ) || { echo "check_reference_frozen: MANIFEST.sha256 mismatch"; fail=1; }
if ! diff <(awk '{print $2}' reference/MANIFEST.sha256 | LC_ALL=C sort) \
          <(cd reference && find corrections src include -type f 2>/dev/null | LC_ALL=C sort) >/dev/null; then
    echo "check_reference_frozen: MANIFEST.sha256 does not list exactly the files under reference/corrections, src and include"; fail=1
fi

# (b) the README's correction list equals reference/corrections/ exactly (names and sha256)
readme_list=$(sed -n 's/^| `\(corrections\/[^`]*\)` | `\([0-9a-f]\{64\}\)`.*/\2  \1/p' reference/README.md | LC_ALL=C sort)
dir_list=$(cd reference && find corrections -type f 2>/dev/null | LC_ALL=C sort | while read -r f; do sha256sum "$f"; done | LC_ALL=C sort)   # R0531: both lists sorted the same way (by hash line); with two patches the name order and the hash order differ
if [ "$readme_list" != "$dir_list" ]; then
    echo "check_reference_frozen: the correction list in reference/README.md differs from reference/corrections/"
    diff <(echo "$readme_list") <(echo "$dir_list") | sed 's/^/    /'
    fail=1
fi

patches=$(cd reference && find corrections -type f -name '*.patch' 2>/dev/null | LC_ALL=C sort)
n_patches=$(echo "$patches" | grep -c . || true)

# (c) every patch touches only the two trees
for p in $patches; do
    paths=$(git apply --numstat "reference/$p" 2>/dev/null | awk '{print $3}')
    [ -n "$paths" ] || { echo "check_reference_frozen: reference/$p is not a readable patch"; fail=1; continue; }
    for f in $paths; do
        case "$f" in
            *..*) echo "check_reference_frozen: reference/$p touches a path with '..': $f"; fail=1 ;;
            src/machine/*|include/aminds/*) ;;
            *) echo "check_reference_frozen: reference/$p touches $f, outside src/machine and include/aminds"; fail=1 ;;
        esac
    done
done

# (d) the named commit plus the patches equals the tree
if git rev-parse --verify -q "$NAMED^{commit}" >/dev/null 2>&1; then
    tmp=$(mktemp -d)
    trap 'rm -rf "$tmp"' EXIT
    if ! git archive "$NAMED" src/machine include/aminds | tar -x -C "$tmp"; then
        echo "check_reference_frozen: cannot extract $NAMED"; fail=1
    fi
    root=$(pwd)
    for p in $patches; do
        if ! ( cd "$tmp" && env -u GIT_DIR -u GIT_WORK_TREE git apply --check "$root/reference/$p" ) 2>/dev/null; then
            echo "check_reference_frozen: reference/$p does not apply strictly to $NAMED plus the patches before it"; fail=1; break
        fi
        ( cd "$tmp" && env -u GIT_DIR -u GIT_WORK_TREE git apply "$root/reference/$p" ) || { echo "check_reference_frozen: reference/$p failed to apply"; fail=1; break; }
    done
    if ! diff -r "$tmp/src/machine" reference/src/machine >/dev/null 2>&1; then
        echo "check_reference_frozen: reference/src/machine differs from $NAMED plus the patches:"; diff -rq "$tmp/src/machine" reference/src/machine | sed 's/^/    /'; fail=1
    fi
    if ! diff -r "$tmp/include/aminds" reference/include/aminds >/dev/null 2>&1; then
        echo "check_reference_frozen: reference/include/aminds differs from $NAMED plus the patches:"; diff -rq "$tmp/include/aminds" reference/include/aminds | sed 's/^/    /'; fail=1
    fi
    n_base=$(cd "$tmp" && find src include -type f | wc -l)
    n_copy=$(cd reference && find src include -type f | wc -l)
    [ "$n_base" = "$n_copy" ] || { echo "check_reference_frozen: file count $n_copy vs $n_base at $NAMED plus the patches"; fail=1; }
else
    echo "check_reference_frozen: commit $NAMED not in this clone; manifest and correction list only"
fi
if [ $fail = 0 ]; then
    echo "check_reference_frozen: reference/ equals commit $NAMED plus $n_patches correction(s) ($(echo $patches)) ($(wc -l < reference/MANIFEST.sha256) listed files)"
fi
exit $fail
