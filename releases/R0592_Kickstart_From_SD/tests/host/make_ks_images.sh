#!/usr/bin/env bash
#
# make_ks_images.sh - R0592 AT-2 (spec KS-2, KS-13): the card images the Kickstart ROM reader is driven against, built with the PINNED independent tools
# (R0463's and R0571's method: dosfstools 4.2 and mtools 4.0.48, never FatFs's own f_mkfs), from payloads the test writes into OUTDIR:
#   rom.bin (the ROM, copied from its path into the scratch directory ONLY), rom_changed.bin (one byte changed), s0.bin s262143.bin s262145.bin s524288.bin
#   (synthetic), marker.bin, d3.txt d4096.txt d4097.txt (drives.txt payloads)
# Each image is MBR-partitioned at sector 2048. Beside each image that holds the ROM file, <image>.chain holds "first last" data clusters of the file
# (mshowfat), so the test can aim a read error at the first, a middle and the last data block.
#   k_ok.img        FAT32, 512-byte clusters: /aminds/ROM/Kickstart_A500.ROM = rom.bin
#   k_ok64.img      FAT32, 32 KiB clusters (the card's usual shape; a sparse 2.1 GiB file): the same
#   k_lower.img     /aminds/rom/kickstart_a500.rom (a different case)
#   k_nofile.img    /aminds/ROM exists, empty;  k_nodir.img /aminds only;  k_noaminds.img nothing
#   k_isdir.img     a DIRECTORY named Kickstart_A500.ROM
#   k_s0 k_s262143 k_s262145 k_s524288 .img   the file with that many bytes
#   k_changed.img   rom_changed.bin
#   k_dot_only.img  only ._Kickstart_A500.ROM beside nothing;  k_dot_ok.img  ._Kickstart_A500.ROM beside the right file
#   k_fat16.img     a FAT16 volume;  k_zero.img  32 MiB of zero bytes (no filesystem)
#   k_cfg3.img k_cfg4096.img k_cfg4097.img   /aminds/drives.txt of 3, 4,096 and 4,097 bytes (and the ROM folder with the ROM)
# Usage: make_ks_images.sh OUTDIR [only-ok]   (only-ok: build k_ok.img alone, which needs rom.bin only: AT-3's use)
set -u
MKFS=/usr/sbin/mkfs.fat
FSCK=/usr/sbin/fsck.fat
WANT_DOSFSTOOLS="4.2"
WANT_MTOOLS="4.0.48"
PART_OFFSET=2048
die() { echo "  [FAIL] make_ks_images.sh: $*" >&2; exit 1; }
[ "$#" -ge 1 ] && [ "$#" -le 2 ] || die "usage: make_ks_images.sh OUTDIR [only-ok]"
OUT="$1"; ONLY="${2:-}"; [ -d "${OUT}" ] || die "OUTDIR ${OUT} does not exist"
for t in "${MKFS}" "${FSCK}" mpartition mmd mcopy mshowfat dd truncate; do
    command -v "${t}" >/dev/null 2>&1 || die "required tool '${t}' not found - install dosfstools and mtools (this check never skips)"
done
V=$(truncate -s 1M "${OUT}/.version_probe.img" && "${MKFS}" -F 16 "${OUT}/.version_probe.img" 2>/dev/null | head -1); rm -f "${OUT}/.version_probe.img"
case "${V}" in *"${WANT_DOSFSTOOLS}"*) ;; *) die "dosfstools is '${V}', the pinned version is ${WANT_DOSFSTOOLS}";; esac
V=$(mcopy --version 2>&1 | head -1)
case "${V}" in *"${WANT_MTOOLS}"*) ;; *) die "mtools is '${V}', the pinned version is ${WANT_MTOOLS}";; esac
[ -z "${ONLY}" ] || { [ "${ONLY}" = only-ok ] && [ -e "${OUT}/rom.bin" ] || die "only-ok needs rom.bin"; }
for f in rom.bin rom_changed.bin s0.bin s262143.bin s262145.bin s524288.bin marker.bin d3.txt d4096.txt d4097.txt; do
    [ -n "${ONLY}" ] && break
    [ -e "${OUT}/${f}" ] || die "${OUT}/${f} missing - the test writes the payloads"
done
SECT32=$((64 * 2048))
vol() {   # vol <image> <sectors> <fatbits> <type> <spc>
    local img="${OUT}/$1" rc="${OUT}/mtoolsrc_$1"
    rm -f "${img}"; truncate -s $(($2 * 512)) "${img}" || die "truncate $1"
    printf 'drive z: file="%s" partition=1\nmtools_skip_check=1\n' "${img}" > "${rc}"
    export MTOOLSRC="${rc}"
    mpartition -I -c -b "${PART_OFFSET}" -l $(($2 - PART_OFFSET)) -T "$4" z: || die "mpartition $1"
    "${MKFS}" -F "$3" -s "$5" -S 512 --offset "${PART_OFFSET}" -n AMINDS "${img}" $((($2 - PART_OFFSET) / 2)) >/dev/null 2>&1 || die "mkfs.fat $1"
}
chain() {   # chain <image> <path on z:>
    local c; c=$(mshowfat "z:$2" 2>/dev/null | sed -n 's/.*<\([0-9]*\)-\([0-9]*\)>.*/\1 \2/p')
    [ -n "${c}" ] && echo "${c}" > "${OUT}/$1.chain" || echo none > "${OUT}/$1.chain"
}
clean() { # clean <image> <sectors>
    dd if="${OUT}/$1" of="${OUT}/.fsck_$1" bs=512 skip="${PART_OFFSET}" count=$(($2 - PART_OFFSET)) status=none
    "${FSCK}" -n "${OUT}/.fsck_$1" >/dev/null 2>&1 || die "fsck.fat refuses the freshly built $1"
    rm -f "${OUT}/.fsck_$1"
}
rom_img() {   # rom_img <image> <payload> [sectors bits type spc]
    vol "$1" "${3:-${SECT32}}" "${4:-32}" "${5:-0x0c}" "${6:-1}"
    mmd z:/aminds z:/aminds/ROM || die "mmd $1"
    mcopy "${OUT}/$2" z:/aminds/ROM/Kickstart_A500.ROM || die "mcopy the ROM into $1"
    chain "$1" /aminds/ROM/Kickstart_A500.ROM
    clean "$1" "${3:-${SECT32}}"
}
rom_img k_ok.img rom.bin
[ "${ONLY}" = only-ok ] && { echo "  make_ks_images.sh: k_ok.img built"; exit 0; }
rom_img k_ok64.img rom.bin $((2200 * 2048)) 32 0x0c 64
rom_img k_changed.img rom_changed.bin
rom_img k_s0.img s0.bin
rom_img k_s262143.img s262143.bin
rom_img k_s262145.img s262145.bin
rom_img k_s524288.img s524288.bin
rom_img k_fat16.img rom.bin $((32 * 2048)) 16 0x06 1
# a different case
vol k_lower.img "${SECT32}" 32 0x0c 1
mmd z:/aminds z:/aminds/rom || die "mmd k_lower"
mcopy "${OUT}/rom.bin" z:/aminds/rom/kickstart_a500.rom || die "mcopy k_lower"
chain k_lower.img /aminds/rom/kickstart_a500.rom; clean k_lower.img "${SECT32}"
# absent in three ways
vol k_nofile.img "${SECT32}" 32 0x0c 1; mmd z:/aminds z:/aminds/ROM || die "mmd k_nofile"; echo none > "${OUT}/k_nofile.img.chain"; clean k_nofile.img "${SECT32}"
vol k_nodir.img "${SECT32}" 32 0x0c 1; mmd z:/aminds || die "mmd k_nodir"; echo none > "${OUT}/k_nodir.img.chain"; clean k_nodir.img "${SECT32}"
vol k_noaminds.img "${SECT32}" 32 0x0c 1; echo none > "${OUT}/k_noaminds.img.chain"; clean k_noaminds.img "${SECT32}"
# a directory of the file's name
vol k_isdir.img "${SECT32}" 32 0x0c 1; mmd z:/aminds z:/aminds/ROM z:/aminds/ROM/Kickstart_A500.ROM || die "mmd k_isdir"; echo none > "${OUT}/k_isdir.img.chain"; clean k_isdir.img "${SECT32}"
# a macOS resource-fork name
vol k_dot_only.img "${SECT32}" 32 0x0c 1; mmd z:/aminds z:/aminds/ROM || die "mmd k_dot_only"
mcopy "${OUT}/marker.bin" z:/aminds/ROM/._Kickstart_A500.ROM || die "mcopy k_dot_only"; echo none > "${OUT}/k_dot_only.img.chain"; clean k_dot_only.img "${SECT32}"
vol k_dot_ok.img "${SECT32}" 32 0x0c 1; mmd z:/aminds z:/aminds/ROM || die "mmd k_dot_ok"
mcopy "${OUT}/marker.bin" z:/aminds/ROM/._Kickstart_A500.ROM && mcopy "${OUT}/rom.bin" z:/aminds/ROM/Kickstart_A500.ROM || die "mcopy k_dot_ok"
chain k_dot_ok.img /aminds/ROM/Kickstart_A500.ROM; clean k_dot_ok.img "${SECT32}"
# no filesystem
rm -f "${OUT}/k_zero.img"; truncate -s $((32 * 1024 * 1024)) "${OUT}/k_zero.img" || die "truncate k_zero"; echo none > "${OUT}/k_zero.img.chain"
# the configuration's path (want 0)
for c in 3 4096 4097; do
    vol "k_cfg${c}.img" "${SECT32}" 32 0x0c 1; mmd z:/aminds z:/aminds/ROM || die "mmd cfg${c}"
    mcopy "${OUT}/d${c}.txt" z:/aminds/drives.txt || die "mcopy cfg${c}"; echo none > "${OUT}/k_cfg${c}.img.chain"; clean "k_cfg${c}.img" "${SECT32}"
done
echo "  make_ks_images.sh: the Kickstart ROM card images built and fsck-clean (dosfstools ${WANT_DOSFSTOOLS}, mtools ${WANT_MTOOLS})"
exit 0
