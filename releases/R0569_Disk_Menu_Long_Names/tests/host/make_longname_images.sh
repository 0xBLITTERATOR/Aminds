#!/usr/bin/env bash
#
# make_longname_images.sh - R0569 T-LN-FAT (ADR-0086 Amendment A2, Acceptance H4; specs/long_names.txt 5.4).
#
#   make_longname_images.sh OUTDIR
#
# Builds ONE FAT32 card image, longnames.img, with the INDEPENDENT, PINNED tools R0463 uses (Debian's dosfstools 4.2 and mtools 4.0.48,
# never FatFs's own f_mkfs; the recipe of R0463's make_storage_images.sh, base.img: 64 MiB, MBR partition at sector 2048, FAT32,
# 512-byte clusters), holding in /aminds/disks the files the F12 menu could not list at R0564:
#   the three exact names from Francesco's card (R0565 Gate 4 boot 1's log): Altered Beast Disk 1 and Disk 2 (71 characters each) and
#   Samurai (64), whose long-name entries hold '[', ']', '(', ')', '+' and spaces, which an 8.3 name cannot;
#   one name of exactly 255 characters (FatFs's FF_LFN_BUF);
#   a macOS '._' fork (4,096 bytes) and a note, which R0479's filter must drop.
# OUTDIR must already hold the synthetic payloads the test writes: adf_ab1.bin adf_ab2.bin adf_sam.bin adf_255.bin (901,120 bytes
# each, every sector distinct) and fork.bin (4,096 bytes). NOTHING here reads an ADF or a ROM.
set -u

MKFS=/usr/sbin/mkfs.fat
FSCK=/usr/sbin/fsck.fat
WANT_DOSFSTOOLS="4.2"
WANT_MTOOLS="4.0.48"
PART_OFFSET=2048

die() { echo "  [FAIL] make_longname_images.sh: $*" >&2; exit 1; }

[ "$#" -eq 1 ] || die "usage: make_longname_images.sh OUTDIR"
OUT="$1"
[ -d "${OUT}" ] || die "OUTDIR ${OUT} does not exist"

for t in "${MKFS}" "${FSCK}" mpartition mmd mcopy mdir dd truncate; do
    command -v "${t}" >/dev/null 2>&1 || die "required tool '${t}' not found - install dosfstools and mtools (this check never skips)"
done
V=$(truncate -s 1M "${OUT}/.version_probe.img" && "${MKFS}" -F 16 "${OUT}/.version_probe.img" 2>/dev/null | head -1)
rm -f "${OUT}/.version_probe.img"
case "${V}" in
    *"${WANT_DOSFSTOOLS}"*) ;;
    *) die "dosfstools is '${V}', the pinned version is ${WANT_DOSFSTOOLS} - re-pin deliberately";;
esac
V=$(mcopy --version 2>&1 | head -1)
case "${V}" in
    *"${WANT_MTOOLS}"*) ;;
    *) die "mtools is '${V}', the pinned version is ${WANT_MTOOLS} - re-pin deliberately";;
esac
for f in adf_ab1.bin adf_ab2.bin adf_sam.bin adf_255.bin fork.bin; do
    [ -s "${OUT}/${f}" ] || die "${OUT}/${f} missing - the test writes the synthetic payloads"
done

MTOOLSRC="${OUT}/mtoolsrc_ln"
export MTOOLSRC
IMG="${OUT}/longnames.img"
SECTORS=$((64 * 2048))
rm -f "${IMG}"
truncate -s $((SECTORS * 512)) "${IMG}" || die "truncate"
cat > "${MTOOLSRC}" <<EOT
drive z: file="${IMG}" partition=1
mtools_skip_check=1
EOT
mpartition -I -c -b "${PART_OFFSET}" -l $((SECTORS - PART_OFFSET)) -T 0x0c z: || die "mpartition"
"${MKFS}" -F 32 -s 1 -S 512 --offset "${PART_OFFSET}" -n AMINDS "${IMG}" $(((SECTORS - PART_OFFSET) / 2)) >/dev/null || die "mkfs.fat"
mmd z:/aminds || die "mmd /aminds"
mmd z:/aminds/disks || die "mmd /aminds/disks"

AB1='Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).adf'
AB2='Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 2 of 2).adf'
SAM='Samurai - The Way of the Warrior (1992)(Impressions)[cr LSD].adf'
N255="Long255_$(printf 'x%.0s' $(seq 1 243)).adf"
[ "${#AB1}" -eq 71 ] && [ "${#AB2}" -eq 71 ] && [ "${#SAM}" -eq 64 ] && [ "${#N255}" -eq 255 ] || die "a name has the wrong length (${#AB1} ${#AB2} ${#SAM} ${#N255})"

# the Disk 2 first, as the card's own listing order had it (R0565 log lines 50, 53)
mcopy "${OUT}/adf_ab2.bin" "z:/aminds/disks/${AB2}" || die "mcopy Altered Beast Disk 2"
mcopy "${OUT}/adf_ab1.bin" "z:/aminds/disks/${AB1}" || die "mcopy Altered Beast Disk 1"
mcopy "${OUT}/adf_sam.bin" "z:/aminds/disks/${SAM}" || die "mcopy Samurai"
mcopy "${OUT}/adf_255.bin" "z:/aminds/disks/${N255}" || die "mcopy the 255-character name"
mcopy "${OUT}/fork.bin" "z:/aminds/disks/._${AB1}" || die "mcopy the ._ fork"
printf 'R0569\n' > "${OUT}/note_ln.txt"
mcopy "${OUT}/note_ln.txt" "z:/aminds/disks/readme.txt" || die "mcopy readme.txt"

dd if="${IMG}" of="${OUT}/.fsck_part_ln.img" bs=512 skip="${PART_OFFSET}" count=$((SECTORS - PART_OFFSET)) status=none
"${FSCK}" -n "${OUT}/.fsck_part_ln.img" >/dev/null 2>&1 || die "fsck.fat refuses the freshly built longnames.img"
rm -f "${OUT}/.fsck_part_ln.img"
echo "make_longname_images.sh: longnames.img built (dosfstools ${WANT_DOSFSTOOLS}, mtools ${WANT_MTOOLS}), 4 diskettes of 71, 71, 64 and 255 characters, a ._ fork, a note"
