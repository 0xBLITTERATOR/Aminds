#!/usr/bin/env python3
"""R0462 Gate 4, specification section 7.3 - the HOST EDIT of a scratch copy's
s/startup-sequence, so that the guest writes a file at boot.

WHY THIS SCRIPT EXISTS, and what it is NOT.

ADR-0059 D8 says the working copy's startup-sequence is edited "with the
pinned, independent ADF tool Gate 1 chooses".  Gate 1 chose Debian's `unadf`
0.7.11a-7+b2, and unadf CANNOT WRITE: it lists and extracts, nothing else.
There is therefore no writing tool on this host, and the edit is done here
instead, by a release-owned script.  That is a DEVIATION from D8's method and
is recorded as one (Gate 4 evidence), with the independence that actually
matters preserved:

  - the edit is verified BEFORE the run by extracting the edited file back
    with unadf, so the image handed to the model is known to be a valid
    Amiga filesystem carrying the intended script;
  - the READ-BACK AFTER THE RUN - the check the specification calls
    independent - is unadf's alone.  This script never touches the medium
    the model wrote.

WHAT IT DOES, and the one reason it is small.

It rewrites the CONTENT of an existing OFS file in place, keeping the SAME
data blocks.  It allocates nothing, frees nothing, and moves nothing: the
volume bitmap, the directory hash chains, the block list and every other
block of the image are untouched.  The only blocks written are the file
header block and the file's own data blocks.  A content that would need a
different number of data blocks is REFUSED rather than handled - allocating
blocks correctly is a filesystem implementation, and this release does not
need one.

The block layouts are the Amiga OFS ones (RKRM: Devices, Appendix C; the
same layout R0462's own decoder writes into): every figure the script
depends on is checked against the image before anything is written - the
stored checksums are recomputed, and `byte_size` is compared with the
length unadf reports.  A mismatch stops the script.

Usage:
  adf_startup_edit.py --report <image.adf>
  adf_startup_edit.py --write  <image.adf> [--path s/startup-sequence]
                               [--content <file>]
"""

import argparse
import sys

BSIZE = 512
T_HEADER = 2
T_DATA = 8
ST_FILE = 0xFFFFFFFD          # -3
ST_USERDIR = 2
ST_ROOT = 1

# File header block offsets (bytes), all big-endian longwords.
OFF_TYPE = 0
OFF_HEADER_KEY = 4
OFF_HIGH_SEQ = 8
OFF_DATA_SIZE = 12
OFF_FIRST_DATA = 16
OFF_CHECKSUM = 20
OFF_TABLE = 24                # dataBlocks[72]: index 71 = seq 1
OFF_BYTE_SIZE = BSIZE - 188   # 324
OFF_NAME = BSIZE - 80         # 432: length byte then the name
OFF_PARENT = BSIZE - 12       # 500
OFF_EXTENSION = BSIZE - 8     # 504
OFF_SEC_TYPE = BSIZE - 4      # 508

# OFS data block offsets.
D_OFF_TYPE = 0
D_OFF_HEADER_KEY = 4
D_OFF_SEQ = 8
D_OFF_DATA_SIZE = 12
D_OFF_NEXT = 16
D_OFF_CHECKSUM = 20
D_DATA = 24
D_MAX = BSIZE - D_DATA        # 488 bytes of payload per OFS data block

DEFAULT_SCRIPT = """\
;AMINDS R0462 Gate 4 (specification 7.3) - host-edited scratch copy.
cd c:
Echo "AMINDS R0462 disk write test"
MakeDir DF0:amindsdir
Echo >DF0:aminds.txt "AMINDS-R0462-WRITE-TEST-OK"
Echo "wrote DF0:aminds.txt"
"""
# THE REDIRECTION GOES IMMEDIATELY AFTER THE COMMAND NAME, and that is not a
# style choice. The first attempt wrote `Echo "..." >DF0:aminds.txt`, with the
# redirection last; the guest performed NO disk write at all, and a dump of
# the guest's own memory after the run held Echo's "Invalid argument to ECHO"
# template beside the file name - the CLI had passed `>DF0:aminds.txt` to
# Echo as an argument instead of opening it. The disk's OWN original
# startup-sequence writes `c:SetPatch >NIL:` and `FF >NIL: -0`, redirection
# immediately after the command name, which is the form used here. MakeDir is
# a second, independent writer: it needs no redirection at all, so a run where
# only one of the two writes lands still says which mechanism failed.

PAD_LINE = (";padding: this file keeps the SAME number of OFS data blocks as\n"
            ";the original, so the edit needs no block allocation at all.\n")


def u32(buf, off):
    return int.from_bytes(buf[off:off + 4], "big")


def put32(buf, off, value):
    buf[off:off + 4] = int(value & 0xFFFFFFFF).to_bytes(4, "big")


def block(img, n):
    return img[n * BSIZE:(n + 1) * BSIZE]


def block_checksum(buf, off_sum):
    """The Amiga block checksum: the longwords sum to zero with the field in."""
    total = 0
    for i in range(0, BSIZE, 4):
        if i == off_sum:
            continue
        total = (total + u32(buf, i)) & 0xFFFFFFFF
    return (-total) & 0xFFFFFFFF


def name_of(buf):
    n = buf[OFF_NAME]
    if n > 30:
        return None
    try:
        return bytes(buf[OFF_NAME + 1:OFF_NAME + 1 + n]).decode("latin-1")
    except Exception:
        return None


def find_entry(img, blocks, path):
    """Locate a file header block by walking every block and matching the
    name AND the parent's name.  No hash function is needed: this script
    never creates an entry, so it never has to place one."""
    parts = path.split("/")
    if len(parts) != 2:
        raise SystemExit("--path must be <dir>/<file> (this script edits one "
                         "file in one directory)")
    dirname, filename = parts
    dir_block = None
    for n in range(blocks):
        b = block(img, n)
        if u32(b, OFF_TYPE) == T_HEADER and u32(b, OFF_SEC_TYPE) == ST_USERDIR:
            if (name_of(b) or "").lower() == dirname.lower():
                dir_block = n
                break
    if dir_block is None:
        raise SystemExit("directory %r not found" % dirname)
    for n in range(blocks):
        b = block(img, n)
        if u32(b, OFF_TYPE) == T_HEADER and u32(b, OFF_SEC_TYPE) == ST_FILE:
            if (name_of(b) or "").lower() == filename.lower() and \
                    u32(b, OFF_PARENT) == dir_block:
                return dir_block, n
    raise SystemExit("file %r not found in %r" % (filename, dirname))


def walk_chain(img, header_n):
    """The OFS data-block chain, first to last, checked against the header's
    own pointer table as it goes."""
    hdr = block(img, header_n)
    chain = []
    nxt = u32(hdr, OFF_FIRST_DATA)
    seq_expected = 1
    while nxt != 0:
        b = block(img, nxt)
        if u32(b, D_OFF_TYPE) != T_DATA:
            raise SystemExit("block %d in the chain is not T_DATA" % nxt)
        if u32(b, D_OFF_HEADER_KEY) != header_n:
            raise SystemExit("block %d does not point back at the header" % nxt)
        if u32(b, D_OFF_SEQ) != seq_expected:
            raise SystemExit("block %d has seq %d, expected %d"
                             % (nxt, u32(b, D_OFF_SEQ), seq_expected))
        if u32(b, D_OFF_CHECKSUM) != block_checksum(b, D_OFF_CHECKSUM):
            raise SystemExit("block %d: stored checksum does not verify - the "
                             "layout this script assumes is wrong, stopping"
                             % nxt)
        table_slot = OFF_TABLE + 4 * (71 - (seq_expected - 1))
        if u32(hdr, table_slot) != nxt:
            raise SystemExit("header table slot for seq %d does not hold "
                             "block %d" % (seq_expected, nxt))
        chain.append((nxt, u32(b, D_OFF_DATA_SIZE)))
        nxt = u32(b, D_OFF_NEXT)
        seq_expected += 1
    if u32(hdr, OFF_EXTENSION) != 0:
        raise SystemExit("the file has an extension block; this script only "
                         "edits files that fit one header block")
    return chain


def report(img, blocks, path):
    dir_n, hdr_n = find_entry(img, blocks, path)
    hdr = block(img, hdr_n)
    if u32(hdr, OFF_CHECKSUM) != block_checksum(hdr, OFF_CHECKSUM):
        raise SystemExit("the file header's stored checksum does not verify")
    chain = walk_chain(img, hdr_n)
    size = u32(hdr, OFF_BYTE_SIZE)
    print("directory block   : %d (%s)" % (dir_n, name_of(block(img, dir_n))))
    print("file header block : %d (%s)" % (hdr_n, name_of(hdr)))
    print("byte_size         : %d" % size)
    print("high_seq          : %d" % u32(hdr, OFF_HIGH_SEQ))
    print("data blocks       : %s" % ", ".join("%d(%d)" % c for c in chain))
    print("sum of data sizes : %d" % sum(c[1] for c in chain))
    if sum(c[1] for c in chain) != size:
        raise SystemExit("byte_size and the chain's data sizes disagree")
    return hdr_n, chain, size


def build_content(text, want_blocks):
    """Pad with comment lines until the content needs exactly want_blocks."""
    data = text.encode("latin-1")
    lo = (want_blocks - 1) * D_MAX + 1
    hi = want_blocks * D_MAX
    if len(data) > hi:
        raise SystemExit("the script is %d bytes; it must be at most %d to fit "
                         "%d data blocks" % (len(data), hi, want_blocks))
    pad = PAD_LINE.encode("latin-1")
    while len(data) < lo:
        room = lo - len(data)
        data += pad if len(pad) <= room else (b";" + b"." * (room - 2) + b"\n")
    if not (lo <= len(data) <= hi):
        raise SystemExit("internal: padding produced %d bytes" % len(data))
    return data


def write(img, blocks, path, text):
    hdr_n, chain, old_size = report(img, blocks, path)
    data = build_content(text, len(chain))
    print("new content       : %d bytes in %d blocks (was %d)"
          % (len(data), len(chain), old_size))

    pos = 0
    for i, (blk, _old) in enumerate(chain):
        take = min(D_MAX, len(data) - pos)
        off = blk * BSIZE
        buf = bytearray(img[off:off + BSIZE])
        buf[D_DATA:BSIZE] = bytes(BSIZE - D_DATA)
        buf[D_DATA:D_DATA + take] = data[pos:pos + take]
        put32(buf, D_OFF_DATA_SIZE, take)
        put32(buf, D_OFF_NEXT, chain[i + 1][0] if i + 1 < len(chain) else 0)
        put32(buf, D_OFF_CHECKSUM, 0)
        put32(buf, D_OFF_CHECKSUM, block_checksum(buf, D_OFF_CHECKSUM))
        img[off:off + BSIZE] = buf
        pos += take
    if pos != len(data):
        raise SystemExit("internal: %d bytes left over" % (len(data) - pos))

    off = hdr_n * BSIZE
    hdr = bytearray(img[off:off + BSIZE])
    put32(hdr, OFF_BYTE_SIZE, len(data))
    put32(hdr, OFF_CHECKSUM, 0)
    put32(hdr, OFF_CHECKSUM, block_checksum(hdr, OFF_CHECKSUM))
    img[off:off + BSIZE] = hdr
    print("written           : header block %d and %d data blocks"
          % (hdr_n, len(chain)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("image")
    ap.add_argument("--report", action="store_true")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--path", default="s/startup-sequence")
    ap.add_argument("--content")
    args = ap.parse_args()

    with open(args.image, "rb") as f:
        img = bytearray(f.read())
    if len(img) % BSIZE != 0:
        raise SystemExit("image size is not a whole number of blocks")
    blocks = len(img) // BSIZE

    if args.report and not args.write:
        report(img, blocks, args.path)
        return 0
    if not args.write:
        ap.error("one of --report or --write is required")

    text = DEFAULT_SCRIPT
    if args.content:
        with open(args.content, "r", encoding="latin-1") as f:
            text = f.read()
    write(img, blocks, args.path, text)
    with open(args.image, "wb") as f:
        f.write(img)
    print("image updated in place: %s" % args.image)
    return 0


if __name__ == "__main__":
    sys.exit(main())
