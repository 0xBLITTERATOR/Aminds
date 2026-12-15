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
#   5. Each listed call appears EXACTLY the number of times below, so that a
#      new call site has to be added here, with its reason, rather than
#      appearing unnoticed (ADR-0060 Register: "any new f_* call site or
#      directory-listing code" is the CVE rows' own trigger). R0463 Gate 3
#      part 2's eleven sites, each once except f_open - twelve since
#      R0480 added the write-through span's seek:
#
#        f_mount    1  mount_fat32(), the one mount: FAT32-only lives with it
#                      (ADR-0059 D4). The listing, the load and guard 1's
#                      re-mount all go through it.
#        f_opendir  1  am_storage_list(): /aminds/disks (D6)
#        f_readdir  1  am_storage_list()'s loop; its FILINFO name is copied
#                      out bounded (S3.7, CVE-2026-6688)
#        f_closedir 1  am_storage_list(), one exit for both the clean end and
#                      a readdir failure
#        f_open     2  open_read() with FA_READ - the load AND guard 1's walk;
#                      open_write() with FA_OPEN_EXISTING | FA_WRITE - the
#                      write-back only (S3.7 bounds CVE-2026-6686 here)
#        f_read     2  the load's one-cluster-at-a-time loop (D5); and [R0571, ADR-0092 D2.2, ADR-0059
#                      Amendment A4 D4, RATIFIED 2026-11-24] am_storage_read_config(), the ONE read of
#                      /aminds/drives.txt at the card's boot stop, at most 4,096 bytes, the whole file
#                      in one call (an image built with AMINDS_EXT_DRIVES only; it reuses open_read(),
#                      so f_open's count is unchanged, and am_storage_identify adds no f_* site).
#                      ADR-0060's trigger fired: R-XD-FATFS (the known-problems page re-read before
#                      R0571's freeze).
#                      [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15, KS-2.5, KS-7: the second f_read is now read_whole(), the ONE
#                      static helper both small files go through - /aminds/drives.txt (am_storage_read_config) and the Kickstart ROM (am_storage_read_rom):
#                      f_read stays at 2 in every view and image, the count is unchanged, no third site exists; ADR-0060's trigger is the reader's new
#                      CALLER, not a new site (the known-problems page re-read at R0592's Gate 3, record section on R-KS-FATFS).]
#        f_lseek    2  guard 1's walk, read-only, never past the size (D5);
#                      and R0480's WRITE-THROUGH SPAN - the write-back now
#                      writes only the sectors the guest changed, so it must
#                      position the file at the span's offset before f_write.
#                      ADMITTED under ADR-0060's terms, with its reason stated
#                      here rather than counted: the span is validated against
#                      AM_STORAGE_DD_BYTES before the seek (an offset past the
#                      image, or an empty span, is refused, not clamped), so
#                      this site cannot seek past the size either.
#        f_write    1  the write-back's single write (D5). R0480: its LENGTH
#                      is now the span's, not always 901,120 - one call site
#                      still, writing only the sectors the guest changed
#        f_sync     1  guard 5
#        f_close    1  close_file(), used by every path including the
#                      cleanup close after a refusal
#
# Whether each entry point is called only at a stop point, and whether
# f_lseek ever goes past the file's size, are not static properties: they are
# the storage file's host tests (ADR-0059 D8, spec §8.1 item 7).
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

# --- 5. the expected number of call sites, one line each in the header ---
# [R0571, ADR-0092 D11; spec 11.2] COUNTED IN EACH VIEW OF AM_EXT_DRIVES: the storage file's AM_EXT_DRIVES arms are written whole
# (spec 1.1: #else keeps today's text), so a call inside an arm is in the text twice and compiled once. The default view (the option
# undefined) must give R0463-R0480's counts exactly; the XD view (defined) the same with f_read 2 (the header's reason above).
EXPECTED_SITES="f_mount:1 f_opendir:1 f_readdir:1 f_closedir:1 f_open:2 f_read:2 f_lseek:2 f_write:1 f_sync:1 f_close:1"   # [R0592: f_read 2 in the default view too - read_whole() is in every Kickstart image, not only the XD one]
EXPECTED_SITES_XD="f_mount:1 f_opendir:1 f_readdir:1 f_closedir:1 f_open:2 f_read:2 f_lseek:2 f_write:1 f_sync:1 f_close:1"
xd_view() {   # xd_view FILE 0|1: the file with #ifdef/#ifndef AM_EXT_DRIVES resolved (1 = defined), every other directive kept
    perl -e 'my $d = $ARGV[1]; open(my $f, "<", $ARGV[0]) or die; my @st; my $act = 1;
        while (my $l = <$f>) {
            if ($l =~ /^\s*#\s*(ifdef|ifndef)\s+AM_EXT_DRIVES\b/) { my $c = ($1 eq "ifdef") ? $d : !$d; push @st, [1, $act, $c]; $act = $act && $c; print "\n"; next; }
            if ($l =~ /^\s*#\s*(if|ifdef|ifndef)\b/) { push @st, [0]; print($act ? $l : "\n"); next; }
            if ($l =~ /^\s*#\s*else\b/ && @st && $st[-1][0]) { my $s = $st[-1]; $act = $s->[1] && !$s->[2]; print "\n"; next; }
            if ($l =~ /^\s*#\s*endif\b/ && @st) { my $s = pop @st; if ($s->[0]) { $act = $s->[1]; print "\n"; next; } }
            print($act ? $l : "\n");
        }' "$1" "$2"
}
if [ -f "${ROOT}/${ALLOWED_FILE}" ]; then
    for V in 0 1; do
        if [ "${V}" -eq 0 ]; then SITES="${EXPECTED_SITES}"; VN="default view"; else SITES="${EXPECTED_SITES_XD}"; VN="AM_EXT_DRIVES view"; fi
        ACODE=$(xd_view "${ROOT}/${ALLOWED_FILE}" "${V}" | perl -0777 -pe 's{/\*.*?\*/}{ }gs; s{//[^\n]*}{}g; s{"(\\.|[^"\\\n])*"}{""}g')
        for kv in ${SITES}; do
            name="${kv%%:*}"; want="${kv#*:}"
            got=$(printf '%s\n' "${ACODE}" | grep -oE "\\b${name}[[:space:]]*\\(" | wc -l)
            if [ "${got}" -ne "${want}" ]; then
                echo "  [FAIL] ${ALLOWED_FILE} (${VN}): ${name} appears ${got} time(s), this check's header lists ${want} - add or remove the call site THERE, with its reason (ADR-0060 Register: a new f_* call site is the CVE rows' trigger)"
                FAIL=1
            fi
        done
    done
    if [ "${FAIL}" -eq 0 ]; then
        echo "  [PASS] the twelve call sites are exactly the ones this check's header lists, with their reasons"
        echo "  [PASS] [R0571, R0592] f_read twice in both views: the load's loop and read_whole(), the one whole-file read (drives.txt and the Kickstart ROM) the header names"
    fi
fi

if [ "${FAIL}" -eq 0 ]; then
    if [ -f "${ROOT}/${ALLOWED_FILE}" ]; then
        echo "  [PASS] ${N_SITES} f_* call site(s), all in ${ALLOWED_FILE}, all in the listed set, open modes as allowed (${NAPI} API names read from ff.h)"
    else
        echo "  [PASS] 0 f_* call sites in src/ and include/ (${ALLOWED_FILE} does not exist yet; ${NAPI} API names read from ff.h)"
    fi
fi
exit "${FAIL}"
