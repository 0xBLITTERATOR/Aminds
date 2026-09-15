#!/usr/bin/env bash
#
# check_fatfs_call_sites.sh - R0463 (ADR-0060 S3.4, S3.7; ADR-0059 D4).
#
#   1. Every FatFs API name used anywhere in src/ or include/ is used in ONE
#      file, src/hal/rpi4/am_storage_rpi4.c (S3.4: the module is not
#      re-entrant and its long-name buffer is static).
#   2. That file uses only ADR-0059 D4's complete call list: f_mount,
#      f_opendir, f_readdir, f_closedir, f_open, f_read, f_lseek, f_write,
#      f_sync, f_close (S3.7: "A check restricts the f_* symbols used to a
#      listed set").
#   3. Every f_open passes FA_READ, or FA_OPEN_EXISTING | FA_WRITE (D4, S3.7).
#   4. FA_CREATE_ALWAYS, FA_CREATE_NEW, FA_OPEN_ALWAYS and FA_OPEN_APPEND
#      appear nowhere (S3.7's excluded calls; f_truncate and f_expand are
#      excluded by clause 2).
#
# The API names are read from the pinned ff.h itself (its prototypes and
# function-like macros), so the check cannot drift from the library.
#
# TODAY (R0463 Gate 3 part 1) there are ZERO call sites: am_storage_rpi4.c
# does not exist yet. The check passes on that, and says so. Whether each
# entry point is called only at a stop point, and whether f_lseek ever goes
# past the file's size, are not static properties: they are the storage
# file's host tests (ADR-0059 D8).
#
# Comments and string literals are stripped first. AMINDS_CHECK_ROOT points
# it at another tree.
set -u
ROOT="${AMINDS_CHECK_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
FFH="${ROOT}/third_party/fatfs/ff.h"
ALLOWED_FILE="src/hal/rpi4/am_storage_rpi4.c"
ALLOWED_CALLS="f_mount f_opendir f_readdir f_closedir f_open f_read f_lseek f_write f_sync f_close"
FAIL=0

for t in perl grep sed find sort; do
    command -v "${t}" >/dev/null 2>&1 || { echo "  [FAIL] required tool '${t}' not found"; exit 1; }
done

echo "=== Checking FatFs call sites (R0463, ADR-0060 S3.4/S3.7, ADR-0059 D4) ==="
API=$(perl -0777 -ne 's{/\*.*?\*/}{}gs; while (/\b(f_[a-z]+)\s*\(/g) { print "$1\n" }' "${FFH}" 2>/dev/null | LC_ALL=C sort -u)
NAPI=$(printf '%s\n' "${API}" | grep -c . || true)
if [ "${NAPI}" -lt 10 ]; then
    echo "  [FAIL] read only ${NAPI} f_* names from ${FFH} - refusing to pass vacuously"
    exit 1
fi
for c in ${ALLOWED_CALLS}; do
    printf '%s\n' "${API}" | grep -qx "${c}" || { echo "  [FAIL] the allowed call ${c} is not in ff.h"; FAIL=1; }
done

strip() { perl -0777 -pe 's{/\*.*?\*/}{}gs; s{//[^\n]*}{}g; s{"(?:\\.|[^"\\])*"}{""}g' "$1"; }

N_SITES=0
while IFS= read -r f; do
    rel="${f#${ROOT}/}"
    CODE=$(strip "${f}")
    for name in ${API}; do
        n=$(printf '%s\n' "${CODE}" | grep -oE "\\b${name}[[:space:]]*\\(" | wc -l)
        [ "${n}" -eq 0 ] && continue
        N_SITES=$((N_SITES + n))
        if [ "${rel}" != "${ALLOWED_FILE}" ]; then
            echo "  [FAIL] ${rel} uses ${name} (${n}x) - every f_* call lives in ${ALLOWED_FILE}"
            FAIL=1
        else
            case " ${ALLOWED_CALLS} " in
                *" ${name} "*) ;;
                *) echo "  [FAIL] ${rel} uses ${name}, which is not in ADR-0059 D4's call list"; FAIL=1;;
            esac
        fi
    done
    for tok in FA_CREATE_ALWAYS FA_CREATE_NEW FA_OPEN_ALWAYS FA_OPEN_APPEND; do
        if printf '%s\n' "${CODE}" | grep -qw "${tok}"; then
            echo "  [FAIL] ${rel} names ${tok}, an excluded open mode (ADR-0060 S3.7)"
            FAIL=1
        fi
    done
    if [ "${rel}" = "${ALLOWED_FILE}" ]; then
        # The third argument of every f_open, parentheses balanced.
        while IFS= read -r mode; do
            m=$(printf '%s' "${mode}" | tr -d '[:space:]')
            if [ "${m}" != "FA_READ" ] && [ "${m}" != "FA_OPEN_EXISTING|FA_WRITE" ]; then
                echo "  [FAIL] ${rel}: f_open with mode '${m}' - only FA_READ or FA_OPEN_EXISTING | FA_WRITE"
                FAIL=1
            fi
        done < <(printf '%s\n' "${CODE}" | perl -0777 -ne '
            while (/\bf_open\s*\(/g) {
                my $i = pos; my $d = 1; my $s = "";
                while ($i < length($_) && $d > 0) {
                    my $ch = substr($_, $i, 1); $i++;
                    $d++ if $ch eq "("; $d-- if $ch eq ")";
                    $s .= $ch if $d > 0;
                }
                my @a = (); my $cur = ""; my $e = 0;
                for my $ch (split //, $s) {
                    if ($ch eq "(") { $e++ } elsif ($ch eq ")") { $e-- }
                    if ($ch eq "," && $e == 0) { push @a, $cur; $cur = "" } else { $cur .= $ch }
                }
                push @a, $cur;
                print((defined $a[2] ? $a[2] : "<missing>"), "\n");
            }')
    fi
done < <(find "${ROOT}/src" "${ROOT}/include" -type f \( -name '*.c' -o -name '*.h' \))

if [ "${FAIL}" -eq 0 ]; then
    if [ -f "${ROOT}/${ALLOWED_FILE}" ]; then
        echo "  [PASS] ${N_SITES} f_* call site(s), all in ${ALLOWED_FILE}, all in the listed set, open modes as allowed (${NAPI} API names read from ff.h)"
    else
        echo "  [PASS] 0 f_* call sites in src/ and include/ (${ALLOWED_FILE} does not exist yet; ${NAPI} API names read from ff.h)"
    fi
fi
exit "${FAIL}"
