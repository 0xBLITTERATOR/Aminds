#!/usr/bin/env bash
#
# make_xd_images.sh - R0571 T-STOR's card images (specs/external_drives_board.txt 13.4; R0569's make_longname_images.sh method, pinned
# dosfstools and mtools, FAT32 with 512-byte clusters so each diskette is 1,760 clusters). Synthetic payloads only (written by the test):
#   xd.img        /aminds/disks/{A.adf, B.adf, C.adf, W.adf (a wrong size)} and /aminds/drives.txt (cfg.txt's bytes)
#   xd_nocfg.img  the same disks, no /aminds/drives.txt
#   xd_long.img   the same disks, a /aminds/drives.txt of 4,097 bytes (cfg_long.txt)
#   xd_edge.img   the same disks, a /aminds/drives.txt of exactly 4,096 bytes (cfg_edge.txt)
# Usage: make_xd_images.sh OUTDIR
set -u
MKFS=/usr/sbin/mkfs.fat
FSCK=/usr/sbin/fsck.fat
WANT_DOSFSTOOLS="4.2"
WANT_MTOOLS="4.0.48"
PART_OFFSET=2048
die() { echo "  [FAIL] make_xd_images.sh: $*" >&2; exit 1; }
[ "$#" -eq 1 ] || die "usage: make_xd_images.sh OUTDIR"
OUT="$1"; [ -d "${OUT}" ] || die "OUTDIR ${OUT} does not exist"
for t in "${MKFS}" "${FSCK}" mpartition mmd mcopy dd truncate; do
    command -v "${t}" >/dev/null 2>&1 || die "required tool '${t}' not found - install dosfstools and mtools (this check never skips)"
done
V=$(truncate -s 1M "${OUT}/.version_probe.img" && "${MKFS}" -F 16 "${OUT}/.version_probe.img" 2>/dev/null | head -1); rm -f "${OUT}/.version_probe.img"
case "${V}" in *"${WANT_DOSFSTOOLS}"*) ;; *) die "dosfstools is '${V}', the pinned version is ${WANT_DOSFSTOOLS}";; esac
V=$(mcopy --version 2>&1 | head -1)
case "${V}" in *"${WANT_MTOOLS}"*) ;; *) die "mtools is '${V}', the pinned version is ${WANT_MTOOLS}";; esac
for f in adf_a.bin adf_b.bin adf_c.bin small.bin cfg.txt cfg_long.txt cfg_edge.txt; do
    [ -s "${OUT}/${f}" ] || die "${OUT}/${f} missing - the test writes the synthetic payloads"
done
SECTORS=$((64 * 2048))
mk() {   # mk <image> <drives.txt source or ->
    local img="${OUT}/$1" rc="${OUT}/mtoolsrc_$1"
    rm -f "${img}"; truncate -s $((SECTORS * 512)) "${img}" || die "truncate $1"
    printf 'drive z: file="%s" partition=1\nmtools_skip_check=1\n' "${img}" > "${rc}"
    export MTOOLSRC="${rc}"
    mpartition -I -c -b "${PART_OFFSET}" -l $((SECTORS - PART_OFFSET)) -T 0x0c z: || die "mpartition $1"
    "${MKFS}" -F 32 -s 1 -S 512 --offset "${PART_OFFSET}" -n AMINDS "${img}" $(((SECTORS - PART_OFFSET) / 2)) >/dev/null || die "mkfs.fat $1"
    mmd z:/aminds && mmd z:/aminds/disks || die "mmd $1"
    mcopy "${OUT}/adf_a.bin" z:/aminds/disks/A.adf && mcopy "${OUT}/adf_b.bin" z:/aminds/disks/B.adf \
        && mcopy "${OUT}/adf_c.bin" z:/aminds/disks/C.adf && mcopy "${OUT}/small.bin" z:/aminds/disks/W.adf || die "mcopy the disks into $1"
    [ "$2" = - ] || mcopy "${OUT}/$2" z:/aminds/drives.txt || die "mcopy drives.txt into $1"
    dd if="${img}" of="${OUT}/.fsck_$1" bs=512 skip="${PART_OFFSET}" count=$((SECTORS - PART_OFFSET)) status=none
    "${FSCK}" -n "${OUT}/.fsck_$1" >/dev/null 2>&1 || die "fsck.fat refuses the freshly built $1"
    rm -f "${OUT}/.fsck_$1"
}
mk xd.img cfg.txt
mk xd_nocfg.img -
mk xd_long.img cfg_long.txt
mk xd_edge.img cfg_edge.txt
echo "make_xd_images.sh: xd.img, xd_nocfg.img, xd_long.img, xd_edge.img built (dosfstools ${WANT_DOSFSTOOLS}, mtools ${WANT_MTOOLS})"
