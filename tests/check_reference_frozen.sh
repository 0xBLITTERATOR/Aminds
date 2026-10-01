#!/usr/bin/env bash
# R0511: the Frozen Reference's copy under reference/ must equal its manifest
# AND the named commit, byte for byte. Fails verify on any drift.
set -u
cd "$(dirname "$0")/.." || exit 2
NAMED=$(sed -n 's/^\*\*Named commit: `\([0-9a-f]*\)`.*/\1/p' reference/README.md | head -1)
[ -n "$NAMED" ] || { echo "check_reference_frozen: no named commit in reference/README.md"; exit 1; }
fail=0
( cd reference && sha256sum --quiet -c MANIFEST.sha256 ) || { echo "check_reference_frozen: MANIFEST.sha256 mismatch"; fail=1; }
if git rev-parse --verify -q "$NAMED^{commit}" >/dev/null 2>&1; then
    while read -r f; do
        if ! git show "$NAMED:$f" 2>/dev/null | cmp -s - "reference/$f"; then echo "check_reference_frozen: reference/$f differs from $NAMED:$f"; fail=1; fi
    done < <(cd reference && find src include -type f | sort)
    n_named=$(git ls-tree -r --name-only "$NAMED" -- src/machine include/aminds | wc -l)
    n_copy=$(cd reference && find src include -type f | wc -l)
    [ "$n_named" = "$n_copy" ] || { echo "check_reference_frozen: file count $n_copy vs $n_named at $NAMED"; fail=1; }
else
    echo "check_reference_frozen: commit $NAMED not in this clone; manifest check only"
fi
[ $fail = 0 ] && echo "check_reference_frozen: reference/ equals commit $NAMED ($(wc -l < reference/MANIFEST.sha256) files)"
exit $fail
