#!/usr/bin/env bash
#
# make_storage_images.sh - R0463 Gate 3 part 2 (specs/sd_storage_path.md §8.2,
# ADR-0059 D8, ADR-0060 S2 "Test independence").
#
# Builds the FAT card images the host test drives am_storage_rpi4 against,
# with an INDEPENDENT, PINNED tool: Debian's dosfstools and mtools, never
# FatFs's own f_mkfs and never the archive's mkfatimg.
#
#   make_storage_images.sh OUTDIR
#
# OUTDIR must already hold the synthetic payloads the test writes:
#   adf1.bin, adf2.bin  901,120 bytes each  (DD-sized, every sector distinct)
#   kernel8.bin         a kernel8.img-sized sibling file (ADR-0059 D8: "a
#                       kernel8.img-sized file included")
# NOTHING here ever reads an ADF or a ROM: the payloads are synthetic
# (~/Amiga_Floppy and ~/Amiga_ROM are never touched).
#
# It writes three images, all MBR-partitioned at sector 2048:
#   base.img   64 MiB, FAT32, 512-byte clusters. /aminds/disks holds an 8.3
#              name, a long name and twelve small files - enough entries to
#              make the directory span TWO clusters, which is what the
#              relocated-directory-entry corruption needs. The root holds the
#              kernel8.img-sized file.
#   frag.img   34 MiB, FAT32. The volume is filled, alternate fillers are
#              deleted, and the ADF is copied last, so mtools' allocator wraps
#              and the file comes out FRAGMENTED (ADR-0059 D8's read path and
#              write path both ask for a fragmented chain).
#   csize8.img 320 MiB, FAT32, EIGHT-sector (4 KiB) clusters - R0466's, so the
#              multi-sector seam paths are exercised at all (spec §6.1 C). It
#              is large because FAT32 needs > 65,525 clusters; see below.
#   fat16.img  32 MiB, FAT16 - the volume ADR-0059 D4 must refuse.
#
# The versions are PINNED (§8.2). A different version builds a different
# layout, and these tests were written against this one; re-pin deliberately
# rather than let a layout change pass unnoticed.
set -u

MKFS=/usr/sbin/mkfs.fat
FSCK=/usr/sbin/fsck.fat
WANT_DOSFSTOOLS="4.2"
WANT_MTOOLS="4.0.48"
PART_OFFSET=2048          # sectors; the test knows this number too

die() { echo "  [FAIL] make_storage_images.sh: $*" >&2; exit 1; }

[ "$#" -eq 1 ] || die "usage: make_storage_images.sh OUTDIR"
OUT="$1"
[ -d "${OUT}" ] || die "OUTDIR ${OUT} does not exist"

# --- the tools, present and at the pinned versions -----------------------
for t in "${MKFS}" "${FSCK}" mpartition mmd mcopy mdel mdir dd truncate; do
    command -v "${t}" >/dev/null 2>&1 || die "required tool '${t}' not found - install dosfstools and mtools (spec §8.2); this check never skips"
done
# mkfs.fat 4.2 has no --version and its --help prints no banner: the banner
# goes to stdout at the start of a real run. A one-megabyte target is refused
# ("too small or too large"), which prints the banner and creates nothing.
V=$(truncate -s 1M "${OUT}/.version_probe.img" && "${MKFS}" -F 16 "${OUT}/.version_probe.img" 2>/dev/null | head -1)
rm -f "${OUT}/.version_probe.img"
case "${V}" in
    *"${WANT_DOSFSTOOLS}"*) ;;
    *) die "dosfstools is '${V}', the pinned version is ${WANT_DOSFSTOOLS} (spec §8.2) - re-pin deliberately";;
esac
DOSFSTOOLS_V="${V}"
V=$(mcopy --version 2>&1 | head -1)
case "${V}" in
    *"${WANT_MTOOLS}"*) ;;
    *) die "mtools is '${V}', the pinned version is ${WANT_MTOOLS} (spec §8.2) - re-pin deliberately";;
esac

for f in adf1.bin adf2.bin kernel8.bin; do
    [ -s "${OUT}/${f}" ] || die "${OUT}/${f} missing - the test writes the synthetic payloads"
done

# mtools drive z: is whichever image the current step is building.
MTOOLSRC="${OUT}/mtoolsrc"
export MTOOLSRC

use_image() {                      # use_image PATH
    cat > "${MTOOLSRC}" <<EOF
drive z: file="$1" partition=1
mtools_skip_check=1
EOF
}

make_volume() {                    # make_volume PATH SECTORS FATBITS TYPE CLUSTER_SECTORS
    local img="$1" sectors="$2" bits="$3" type="$4" spc="$5"
    rm -f "${img}"
    truncate -s $((sectors * 512)) "${img}" || die "truncate ${img}"
    use_image "${img}"
    mpartition -I -c -b "${PART_OFFSET}" -l $((sectors - PART_OFFSET)) -T "${type}" z: \
        || die "mpartition ${img}"
    "${MKFS}" -F "${bits}" -s "${spc}" -S 512 --offset "${PART_OFFSET}" -n AMINDS \
        "${img}" $(((sectors - PART_OFFSET) / 2)) >/dev/null || die "mkfs.fat ${img}"
}

check_clean() {                    # check_clean PATH SECTORS - fsck on an extracted copy
    local img="$1" sectors="$2" part="${OUT}/.fsck_part.img"
    dd if="${img}" of="${part}" bs=512 skip="${PART_OFFSET}" count=$((sectors - PART_OFFSET)) status=none
    "${FSCK}" -n "${part}" >/dev/null 2>&1 || die "fsck.fat refuses the freshly built ${img}"
    rm -f "${part}"
}

# --- base.img ------------------------------------------------------------
BASE_SECTORS=$((64 * 2048))
make_volume "${OUT}/base.img" "${BASE_SECTORS}" 32 0x0c 1
mmd z:/aminds || die "mmd /aminds"
mmd z:/aminds/disks || die "mmd /aminds/disks"
mcopy "${OUT}/adf1.bin" z:/aminds/disks/SYNTH1.ADF || die "mcopy SYNTH1.ADF"
mcopy "${OUT}/adf2.bin" "z:/aminds/disks/Synthetic long name disk two.adf" || die "mcopy long name"
# Twelve more entries, so the directory spans two clusters (16 entries each:
# "." "..", the 8.3 ADF, three for the long name, and these twelve = 18).
printf 'R0463\n' > "${OUT}/note.txt"
for i in 01 02 03 04 05 06 07 08 09 10 11 12; do
    mcopy "${OUT}/note.txt" "z:/aminds/disks/NOTE${i}.TXT" || die "mcopy NOTE${i}"
done
mcopy "${OUT}/kernel8.bin" z:/KERNEL8.IMG || die "mcopy KERNEL8.IMG"
check_clean "${OUT}/base.img" "${BASE_SECTORS}"

# --- frag.img ------------------------------------------------------------
FRAG_SECTORS=$((34 * 2048))
make_volume "${OUT}/frag.img" "${FRAG_SECTORS}" 32 0x0c 1
mmd z:/aminds || die "mmd /aminds (frag)"
mmd z:/aminds/disks || die "mmd /aminds/disks (frag)"
dd if=/dev/zero of="${OUT}/filler.bin" bs=1024 count=1024 status=none
n=0
while mcopy "${OUT}/filler.bin" "z:/FILL${n}.BIN" >/dev/null 2>&1; do
    n=$((n + 1))
done
[ "${n}" -gt 4 ] || die "frag.img: only ${n} fillers fitted - the volume is too small to fragment"
i=1
while [ "${i}" -lt "${n}" ]; do
    mdel "z:/FILL${i}.BIN" || die "mdel FILL${i}"
    i=$((i + 2))
done
mcopy "${OUT}/adf1.bin" z:/aminds/disks/SYNTH1.ADF || die "mcopy SYNTH1.ADF (frag)"
check_clean "${OUT}/frag.img" "${FRAG_SECTORS}"

# --- csize8.img (R0466, spec §6.1 C) -------------------------------------
# THE MULTI-SECTOR SEAM PATHS HAVE NEVER BEEN EXERCISED. All three images
# above are built -s 1, so every disk_read and disk_write this suite has ever
# made carried ONE sector - which is also true of the reference card, whose
# every board capture prints clusters=1760 beside sectors=1760.
#
# This fourth image has a cluster of EIGHT sectors (4 KiB), so the same
# 901,120-byte payload occupies 220 clusters and FatFs hands the seam eight
# sectors at a time: f_read reads a whole cluster in one disk_read, and
# f_write reaches the seam with count = 8. That is where guard 2's per-sector
# loop and R0466's run-append rule actually meet.
#
# Same pinned tools, same partitioning, same payload as base.img.
# 320 MiB, and the size is NOT arbitrary: FAT32 needs more than 65,525
# clusters to be FAT32 at all, so 8-sector (4 KiB) clusters need more than
# ~268 MiB of data area. Built at 64 MiB - the size of base.img - this volume
# comes out with ~16,000 clusters, mkfs.fat lays it out as FAT16, and FatFs
# refuses it at mount with ADR-0059 D4's not-fat32. (Found by this release's
# own suite at Gate 3: the first cut of this image did exactly that.) The file
# is sparse, so it costs its real content on disk and nothing else.
CSIZE8_SECTORS=$((320 * 2048))
make_volume "${OUT}/csize8.img" "${CSIZE8_SECTORS}" 32 0x0c 8
mmd z:/aminds || die "mmd /aminds (csize8)"
mmd z:/aminds/disks || die "mmd /aminds/disks (csize8)"
mcopy "${OUT}/adf1.bin" z:/aminds/disks/SYNTH1.ADF || die "mcopy SYNTH1.ADF (csize8)"
check_clean "${OUT}/csize8.img" "${CSIZE8_SECTORS}"

# --- fat16.img -----------------------------------------------------------
FAT16_SECTORS=$((32 * 2048))
make_volume "${OUT}/fat16.img" "${FAT16_SECTORS}" 16 0x06 1
mmd z:/aminds || die "mmd /aminds (fat16)"
mmd z:/aminds/disks || die "mmd /aminds/disks (fat16)"
mcopy "${OUT}/adf1.bin" z:/aminds/disks/SYNTH1.ADF || die "mcopy SYNTH1.ADF (fat16)"
check_clean "${OUT}/fat16.img" "${FAT16_SECTORS}"

rm -f "${OUT}/filler.bin" "${OUT}/note.txt"
echo "  make_storage_images.sh: base.img, frag.img, csize8.img and fat16.img built and fsck-clean (${DOSFSTOOLS_V}, ${V})"
exit 0
