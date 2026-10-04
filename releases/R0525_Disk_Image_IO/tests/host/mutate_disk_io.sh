#!/usr/bin/env bash
#
# R0525 (specs/disk_io.md Sec 6, T-V) - THE HARNESS'S SENSITIVITY: twenty-one variants of the disk unit
# (src/hal/am_disk_io.c) and of the driver text the board carries (the functions extract_new_driver.sh pulls from
# main.c) are built into scratch copies of test_disk_io and test_disk_io_diff; EACH VARIANT MUST BE KILLED BY AT
# LEAST ONE TEST, and the kill table is printed. An edit whose anchor is not found is an ERROR of the runner, never
# a kill. An unkilled variant is a defect of the tests: they are strengthened until it is killed.
#
#   mutate_disk_io.sh <repo-root> <build-dir> [diff-seeds-hi]
#     <build-dir>   a configured and built tree holding libaminds_machine.a (build-r0525)
#     diff-seeds-hi T-DIFF runs seeds 1..N per variant (default 16; the full 400-seed run is the test itself)
# The repository is never modified. Exit 0 iff all 21 variants are killed.
set -u
ROOT="$(cd "${1:-.}" && pwd)"
BUILD="$(cd "${2:?build dir}" && pwd)"
SEEDS="${3:-16}"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0525_tv.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
TH="${ROOT}/releases/R0525_Disk_Image_IO/tests/host"
LIB="${BUILD}/libaminds_machine.a"
[ -f "${LIB}" ] || { echo "ERROR (runner): ${LIB} not found"; exit 2; }
HEADSHA="$(sha256sum "${TH}/ref/ks_disk_head.inc" | cut -d' ' -f1)"
UNIT_SRC="${ROOT}/src/hal/am_disk_io.c"
die() { echo "ERROR (runner, not a kill): $*"; exit 2; }

# the pristine texts
cp "${UNIT_SRC}" "${WORK}/unit.c"
bash "${TH}/extract_new_driver.sh" "${ROOT}/src/hal/rpi4/main.c" "${WORK}/new.inc" || die "the driver text could not be extracted"

# edit <file> <old> <new> [count]: a literal replacement, the anchor exactly <count> times (default 1)
edit() {
    OLD="$2" NEW="$3" CNT="${4:-1}" perl -0777 -i -pe '
        BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; $want = $ENV{CNT}; }
        $c = () = /\Q$o\E/g;
        die "anchor found $c time(s), want $want: $o\n" if $c != $want;
        s/\Q$o\E/$n/g;' "$1" || die "an anchor did not match in $1"
}

OK=0; BAD=0; TOTAL=0
KILLTAB=""
build_and_run() {   # id label
    local id="$1" label="$2" ku=0 kd=0 how=""
    TOTAL=$((TOTAL + 1))
    # test_disk_io (T-U, T-G)
    if cc -O2 -std=c17 -w -I "${ROOT}/include" -I "${ROOT}/src" -I "${ROOT}/releases/R0462_Drive_And_Medium/docs/analysis" \
          "${TH}/test_disk_io.c" "${WORK}/unit.c" "${LIB}" -o "${WORK}/var_u" 2> "${WORK}/cc_u.log"; then
        if timeout 600 "${WORK}/var_u" > "${WORK}/u.out" 2>&1; then ku=0; else ku=1; fi
    else ku=2; fi
    # test_disk_io_diff (T-DIFF), seeds 1..SEEDS
    if cc -O2 -std=c17 -w -I "${ROOT}/src" -I "${ROOT}/src/hal/rpi4" -I "${ROOT}/third_party/fatfs" -I "${ROOT}/include" -I "${WORK}" \
          -DAM_STORAGE_TEST_DIR="\"${WORK}/img\"" \
          -DAM_STORAGE_TEST_GENERATOR="\"${ROOT}/releases/R0463_SD_Storage_Path/tests/host/make_storage_images.sh\"" \
          -DAM_DIO_IMAGE_GENERATOR="\"${TH}/make_disk_io_images.sh\"" \
          -DDIO_NEW_INC="\"${WORK}/new.inc\"" -DDIO_UNIT_C="\"${WORK}/unit.c\"" -DR0525_HEAD_DISK_SHA256="\"${HEADSHA}\"" \
          "${TH}/test_disk_io_diff.c" "${ROOT}/src/hal/rpi4/am_storage_rpi4.c" "${ROOT}/src/hal/rpi4/am_sha256.c" \
          "${ROOT}/third_party/fatfs/ff.c" "${ROOT}/third_party/fatfs/ffunicode.c" "${LIB}" -o "${WORK}/var_d" 2> "${WORK}/cc_d.log"; then
        if timeout 900 "${WORK}/var_d" 1 "${SEEDS}" > "${WORK}/d.out" 2>&1; then kd=0; else kd=1; fi
    else kd=2; fi
    [ "${ku}" = 2 ] && { echo "ERROR: ${id} does not compile in test_disk_io:"; head -5 "${WORK}/cc_u.log"; exit 2; }
    [ "${kd}" = 2 ] && { echo "ERROR: ${id} does not compile in test_disk_io_diff:"; head -5 "${WORK}/cc_d.log"; exit 2; }
    [ "${ku}" = 1 ] && how="test_disk_io"
    [ "${kd}" = 1 ] && how="${how:+${how} + }test_disk_io_diff"
    if [ -n "${how}" ]; then
        OK=$((OK + 1)); printf '  killed   %-3s %-70s by %s\n' "${id}" "${label}" "${how}"
        if [ "${ku}" = 1 ]; then grep -E '^\s+\[FAIL\]' "${WORK}/u.out" | head -2 | cut -c1-150 | sed 's/^/             u: /'; fi
        if [ "${kd}" = 1 ]; then grep -E '\[FAIL\]|diverge' "${WORK}/d.out" | head -2 | cut -c1-170 | sed 's/^/             d: /'; fi
    else
        BAD=1; printf '  SURVIVED %-3s %s\n' "${id}" "${label}"
    fi
    KILLTAB="${KILLTAB}${id}|${how:-NONE}\n"
    cp "${UNIT_SRC}" "${WORK}/unit.c"
    bash "${TH}/extract_new_driver.sh" "${ROOT}/src/hal/rpi4/main.c" "${WORK}/new.inc"
}

echo "=== R0525 T-V: the harness's sensitivity - 21 variants, each must be killed by at least one test (T-DIFF seeds 1..${SEEDS}) ==="
# the pristine pair first: both tests pass
cc -O2 -std=c17 -w -I "${ROOT}/include" -I "${ROOT}/src" -I "${ROOT}/releases/R0462_Drive_And_Medium/docs/analysis" "${TH}/test_disk_io.c" "${WORK}/unit.c" "${LIB}" -o "${WORK}/ctl_u" || die "control build"
"${WORK}/ctl_u" > "${WORK}/ctl_u.out" 2>&1 && echo "  as required  control: the unmutated unit passes test_disk_io" || { echo "  UNEXPECTED   control: the unmutated unit fails test_disk_io"; exit 1; }

U="${WORK}/unit.c"; N="${WORK}/new.inc"
# V1 persist hands the card the live bytes instead of the mirror
edit "$U" 'io->card.write(io->card.ctx, io->mirror, run_first, run_len)' 'io->card.write(io->card.ctx, io->medium->bytes, run_first, run_len)'; build_and_run V1 "persist hands the card medium->bytes instead of mirror"
# V2 eject publishes before the machine's eject (the decode misses the mirror)
edit "$U" '    am_status_t st = am_machine_disk_eject(m);    /* decodes the pending track */' '    am_status_t st;
    io_publish_step(io, m);
    st = am_machine_disk_eject(m);    /* decodes the pending track */'
edit "$U" '    io_publish_step(io, m);              /* what the eject decoded, BEFORE the lend */
' ''; build_and_run V2 "eject publishes before the machine's eject"
# V3 card_gen advanced on a failed write
edit "$U" '            io->failures++;
            failed = 1;' '            io->failures++;
            failed = 1;
            for (k = 0u; k < run_len; k++) { io->card_gen[run_first + k] = io->pub_gen[run_first + k]; }'; build_and_run V3 "card_gen advanced on a failed write"
# V4 the retry cadence removed
edit "$U" '    if (io->card_seq == io->pub_seq
            && !(io->retry && (io->pub_frame % AM_DISK_IO_RETRY_FIELDS) == 0u)) {' '    if (io->card_seq == io->pub_seq) {'; build_and_run V4 "the retry cadence removed"
# V5 reinsert re-seeds (zeroes pub_gen)
edit "$U" '        io->lent = NULL;                 /* the same diskette: nothing re-seeded (I6) */' '        io->lent = NULL;
        { uint32_t i; for (i = 0u; i < AM_DISK_IO_SECTORS; i++) { io->pub_gen[i] = 0u; } }'; build_and_run V5 "reinsert re-seeds (zeroes pub_gen)"
# V6 insert does not zero pub_gen / load does not zero card_gen
edit "$U" '    for (i = 0u; i < AM_DISK_IO_SECTORS; i++) {
        io->pub_gen[i] = 0u;
    }
    io->pub_mark = io->medium->generation;' '    io->pub_mark = io->medium->generation;'
edit "$U" '    for (i = 0u; i < AM_DISK_IO_SECTORS; i++) {
        io->card_gen[i] = 0u;
    }
    io->card_seq = io->pub_seq;' '    io->card_seq = io->pub_seq;'; build_and_run V6 "insert does not zero pub_gen / load does not zero card_gen"
# V7 load does not check lent
edit "$U" '    if (io->lent == NULL) {
        return AM_DISK_IO_ERR_NOT_LENT;  /* a diskette is in: the buffer is the machine'"'"'s */
    }' '    if (0) {
        return AM_DISK_IO_ERR_NOT_LENT;
    }'; build_and_run V7 "load does not check lent"
# V8 insert does not clear lent / eject does not set it
edit "$U" '    io->lent = NULL;
    /*
     * SEEDING THE SHADOW' '    /*
     * SEEDING THE SHADOW'
edit "$U" '    if (io->medium != NULL) {
        io->lent = io->medium->bytes;
    }
    return AM_OK;' '    return AM_OK;'; build_and_run V8 "insert does not clear lent / eject does not set it"
# V9 the extracted ks_disk_swap: ks_persist() and am_disk_io_eject( exchanged
edit "$N" '    ks_persist();
    if (am_disk_io_retry_pending' '    if (am_disk_io_retry_pending'
edit "$N" '    st = am_disk_io_eject(&g_disk_io, m);' '    ks_persist();
    st = am_disk_io_eject(&g_disk_io, m);'; build_and_run V9 "the extracted ks_disk_swap: ks_persist() before the eject"
# V10 the extracted ks_persist: gov_prime() removed
edit "$N" '    if (stop_us >= (uint64_t)AM_KS_FIELD_US) {
        gov_prime();
    }' '    (void)stop_us;'; build_and_run V10 "the extracted ks_persist: gov_prime() removed"
# V11 publish runs while lent
edit "$U" '    if (!io->armed || io->lent != NULL) {' '    if (!io->armed) {'; build_and_run V11 "publish runs while lent"
# V12 run grouping merges across a gap
edit "$U" '        if (to_write) {
            if (run_len == 0u) {' '        if (to_write || (run_len > 0u && i + 1u < AM_DISK_IO_SECTORS && io->pub_gen[i + 1u] != io->card_gen[i + 1u])) {
            if (run_len == 0u) {'; build_and_run V12 "run grouping merges across a one-sector gap"
# V13 persist writes the whole image on any pending sector
edit "$U" '        if (to_write) {
            if (run_len == 0u) {' '        if (i < AM_DISK_IO_SECTORS) { to_write = 1; }
        if (to_write) {
            if (run_len == 0u) {'; build_and_run V13 "persist writes the whole image on any scan"
# V14 persist passes first_sector + 1
edit "$U" 'io->card.write(io->card.ctx, io->mirror, run_first, run_len)' 'io->card.write(io->card.ctx, io->mirror, run_first + 1u, run_len)'; build_and_run V14 "persist passes first_sector + 1 to the card"
# V15 the long-stop test > instead of >=
edit "$U" 'if (stop_us >= io->long_stop_us) {' 'if (stop_us > io->long_stop_us) {'; build_and_run V15 "the long-stop test > instead of >="
# V16 publish bumps pub_seq only on a net change (Revision 1's rule)
edit "$U" '    uint32_t gen;
    uint32_t s;
    uint32_t k;

    io->pub_frame' '    uint32_t gen;
    uint32_t s;
    uint32_t k;
    int any_changed = 0;

    io->pub_frame'
edit "$U" '            io->pub_gen[s]++;
        }
    }
    io->pub_seq++;' '            io->pub_gen[s]++;
            any_changed = 1;
        }
    }
    if (any_changed) { io->pub_seq++; }'; build_and_run V16 "publish bumps pub_seq only on a net change"
# V17 persist writes every candidate, with no comparison against card_img
edit "$U" '            if (!to_write) {
                io->card_gen[i] = io->pub_gen[i];     /* the guest restored what the card holds */
            }' '            to_write = 1;'; build_and_run V17 "persist writes every candidate (no comparison against card_img)"
# V18 load does not seed card_img
edit "$U" '    for (i = 0u; i < AM_DISK_MEDIUM_BYTES; i++) {
        io->card_img[i] = io->lent[i];
    }' ''; build_and_run V18 "load does not seed card_img"
# V19 persist does not copy an accepted run into card_img
edit "$U" '            for (k = 0u; k < len; k++) {
                io->card_img[off + k] = io->mirror[off + k];
            }' '            (void)off; (void)len;'; build_and_run V19 "persist does not copy an accepted run into card_img"
# V20 the cadence keyed on a driver count that /KBRST does not rewind
edit "$U" '#include "aminds/am_disk_io.h"' '#include "aminds/am_disk_io.h"
static uint32_t v20_count;'
edit "$U" 'void am_disk_io_publish(am_disk_io_t *io, am_machine_t *m)
{
    io_publish_step(io, m);' 'void am_disk_io_publish(am_disk_io_t *io, am_machine_t *m)
{
    v20_count++;
    io_publish_step(io, m);'
edit "$U" '(io->pub_frame % AM_DISK_IO_RETRY_FIELDS) == 0u)) {' '(v20_count % AM_DISK_IO_RETRY_FIELDS) == 0u)) {'; build_and_run V20 "the cadence keyed on a driver count that /KBRST does not rewind"
# V21 pub_frame copied only while a diskette is held and not lent (an early return before the copy)
edit "$U" '    io->pub_frame = m->timing.frame;
    if (!io->armed || io->lent != NULL) {
        return;
    }' '    if (!io->armed || io->lent != NULL) {
        return;
    }
    io->pub_frame = m->timing.frame;'; build_and_run V21 "pub_frame copied only while a diskette is held and not lent"

echo
echo "kill table:"
printf '%b' "${KILLTAB}" | awk -F'|' '{ printf "  %-4s %s\n", $1, $2 }'
echo
echo "T-V: ${OK} of ${TOTAL} variants killed"
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 21 ]; then echo "ALL KILLED (21 of 21)"; exit 0; fi
echo "FAILED: a variant survived (or the count is not 21)"
exit 1
