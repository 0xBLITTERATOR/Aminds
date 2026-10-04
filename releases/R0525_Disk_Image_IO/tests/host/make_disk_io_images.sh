#!/usr/bin/env bash
#
# make_disk_io_images.sh - R0525 (specs/disk_io.md Sec 6, T-DIFF): the card images the
# differential harness drives HEAD's disk code and the new unit against, over the REAL
# storage unit.
#
#   make_disk_io_images.sh OUTDIR
#
# OUTDIR must already hold what R0463's make_storage_images.sh produced (base.img and
# frag.img, each with SYNTH1.ADF in /aminds/disks) and the synthetic payloads the harness
# wrote (adf1.bin, adf2.bin; dio_b.bin and dio_c.bin are written here). It writes
#   dio_base.img   a copy of base.img (contiguous) with DISKB.ADF and DISKC.ADF added
#   dio_frag.img   a copy of frag.img (fragmented) with DISKB.ADF and DISKC.ADF added
# by the same pinned independent tool (mtools), never by FatFs. R0463's generator is not
# edited. Nothing here reads an ADF or a ROM: the payloads are synthetic (the same xorshift
# the harness uses, distinct ids).
set -u
PART_OFFSET=2048
die() { echo "  [FAIL] make_disk_io_images.sh: $*" >&2; exit 1; }
[ "$#" -eq 1 ] || die "usage: make_disk_io_images.sh OUTDIR"
OUT="$1"
for f in base.img frag.img; do [ -s "${OUT}/${f}" ] || die "${OUT}/${f} missing - run R0463's generator first"; done
for t in mcopy mdir cp python3; do command -v "${t}" >/dev/null 2>&1 || die "required tool '${t}' not found"; done
python3 - "${OUT}" <<'PY' || die "cannot write the payloads"
import sys
out = sys.argv[1]
def payload(ident):
    b = bytearray()
    for s in range(1760):
        x = ((ident * 2654435761) ^ (s * 2246822519) ^ 0x9E3779B9) & 0xFFFFFFFF
        for _ in range(512):
            x ^= (x << 13) & 0xFFFFFFFF
            x ^= x >> 17
            x ^= (x << 5) & 0xFFFFFFFF
            b.append(x & 0xFF)
    return bytes(b)
open(out + "/dio_b.bin", "wb").write(payload(11))
open(out + "/dio_c.bin", "wb").write(payload(12))
PY
MTOOLSRC="${OUT}/mtoolsrc.dio"
export MTOOLSRC
for img in base frag; do
    cp --sparse=always -f "${OUT}/${img}.img" "${OUT}/dio_${img}.img" || die "cp ${img}"
    cat > "${MTOOLSRC}" <<EOT
drive z: file="${OUT}/dio_${img}.img" partition=1
mtools_skip_check=1
EOT
    mcopy "${OUT}/dio_b.bin" z:/aminds/disks/DISKB.ADF || die "mcopy DISKB.ADF (${img})"
    mcopy "${OUT}/dio_c.bin" z:/aminds/disks/DISKC.ADF || die "mcopy DISKC.ADF (${img})"
    mdir z:/aminds/disks/ 2>/dev/null | grep -q DISKC || die "DISKC.ADF is not in dio_${img}.img"
done
# dio_frag.img: DISKB.ADF and DISKC.ADF are re-placed by RAW FAT edits (never FatFs), each cut into
# extents of 1..32 sectors interleaved with the other's, so that a write of an eleven-sector track
# splits into several device writes and a card that refuses one of them leaves a PARTIAL failure.
# Both FATs and the directory entries are updated; the data is rewritten; fsck is not run on it.
python3 - "${OUT}/dio_frag.img" "${OUT}/dio_b.bin" "${OUT}/dio_c.bin" "${PART_OFFSET}" <<'PY' || die "cannot fragment dio_frag.img"
import sys, struct, random
img, fb, fc, part = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
f = open(img, "r+b")
def rd(off, n): f.seek(off); return f.read(n)
def wr(off, d): f.seek(off); f.write(d)
bs = rd(part * 512, 512)
spc = bs[13]; rsvd = struct.unpack_from("<H", bs, 14)[0]; nfat = bs[16]
fatsz = struct.unpack_from("<I", bs, 36)[0]; root = struct.unpack_from("<I", bs, 44)[0]
assert spc == 1
fatbase = part + rsvd
database = part + rsvd + nfat * fatsz
def fat_get(c): return struct.unpack("<I", rd(fatbase * 512 + c * 4, 4))[0] & 0x0FFFFFFF
def fat_set(c, v):
    for k in range(nfat):
        wr((fatbase + k * fatsz) * 512 + c * 4, struct.pack("<I", v & 0x0FFFFFFF))
def chain(c):
    out = []
    while 2 <= c < 0x0FFFFFF8:
        out.append(c); c = fat_get(c)
    return out
def find(dirclus, name11):
    for c in chain(dirclus):
        for s in range(spc):
            lba = database + (c - 2) * spc + s
            blk = rd(lba * 512, 512)
            for o in range(0, 512, 32):
                if blk[o] == 0: return None
                if blk[o] == 0xE5 or (blk[o + 11] & 0x0F) == 0x0F or (blk[o + 11] & 0x08): continue
                if blk[o:o + 11] == name11:
                    return (lba, o, (struct.unpack_from("<H", blk, o + 20)[0] << 16) | struct.unpack_from("<H", blk, o + 26)[0])
    return None
am = find(root, b"AMINDS     "); dk = find(am[2], b"DISKS      ")
ents = {n: find(dk[2], n) for n in (b"DISKB   ADF", b"DISKC   ADF")}
assert all(ents.values())
for n, e in ents.items():
    for c in chain(e[2]): fat_set(c, 0)
# the free clusters, from the lowest: enough for both files
free = []
c = 2
total_clus = (fatsz * 512) // 4
while len(free) < 2 * 1760 and c < total_clus:
    if fat_get(c) == 0: free.append(c)
    c += 1
assert len(free) == 2 * 1760
random.seed(525)
newc = {b"DISKB   ADF": [], b"DISKC   ADF": []}
order = [b"DISKB   ADF", b"DISKC   ADF"]
i = t = 0
while i < len(free):
    ln = random.randint(1, 32)
    newc[order[t % 2]].extend(free[i:i + ln]); i += ln; t += 1
# the two lists may be unequal in length by one extent: rebalance by taking from the longer's tail into the shorter
while len(newc[order[0]]) != 1760:
    a, b = (order[0], order[1]) if len(newc[order[0]]) > 1760 else (order[1], order[0])
    newc[b].append(newc[a].pop())
for name, path in ((b"DISKB   ADF", fb), (b"DISKC   ADF", fc)):
    data = open(path, "rb").read()
    cl = newc[name]
    assert len(cl) == 1760 and len(data) == 1760 * 512
    for k, c in enumerate(cl):
        wr((database + (c - 2) * spc) * 512, data[k * 512:(k + 1) * 512])
        fat_set(c, cl[k + 1] if k + 1 < len(cl) else 0x0FFFFFFF)
    lba, o, _ = ents[name]
    blk = bytearray(rd(lba * 512, 512))
    struct.pack_into("<H", blk, o + 20, cl[0] >> 16); struct.pack_into("<H", blk, o + 26, cl[0] & 0xFFFF)
    wr(lba * 512, bytes(blk))
f.close()
PY
echo "  make_disk_io_images.sh: dio_base.img and dio_frag.img built (SYNTH1.ADF, DISKB.ADF, DISKC.ADF; DISKB and DISKC fragmented in dio_frag.img)"
exit 0
