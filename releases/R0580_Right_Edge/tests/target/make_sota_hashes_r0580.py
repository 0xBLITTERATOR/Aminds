#!/usr/bin/env python3
"""make_sota_hashes_r0580.py - R0580 Gate 3 (Opus 5.5): writes tests/target/sota_hashes_r0580.txt, the table both sitting readers compare the H capture's [BF] lines
against beyond the NEW golden (spec 9.1 rows 4, 4b; 9.3 I-ORACLE-OLD, I-ORACLE-B30):
  #= new_total   the NEW golden's END total (the readers refuse a table made against another golden)
  #= FIRST_OLD   the first field where the OLD (pre-R0580) golden's frame hash differs from the NEW one's
  #= F_B30       the first field where the B = 30 decomposition build's (goldens_r0580.sh R-B30, with the gate) frame hash differs from the NEW one's (RE-11.5, REVISION 5 m-3)
  #= H_NEED      the field the H capture must reach: the first stage anchor of the NEW golden after F_B30 (TA-15: spec 9.3 I-ORACLE-SHORT "ends before the last stage";
                 I-ORACLE-B30 "the H leg must run past F_B30")
  then "n old b30" for every field where either differs from the new hash ('-' = equal to the new one).
Frame hashes are FNV-1a 64 over the rows (refexport's own column), never ADF bytes.
Usage: python3 -I -B make_sota_hashes_r0580.py <old manifest> <new manifest> <B30 manifest> <out>
"""
import sys


def frames(path):
    f, s, total = {}, [], None
    for l in open(path, encoding="latin-1"):
        p = l.split()
        if not p:
            continue
        if p[0] == "F":
            f[int(p[1])] = p[2]
        elif p[0] == "S":
            s.append(int(p[2]))
        elif p[0] == "END":
            total = p[-1]
    return f, s, total


def main(argv):
    if len(argv) != 5:
        print(__doc__); return 2
    old, _, _ = frames(argv[1])
    new, anchors, total = frames(argv[2])
    b30, _, _ = frames(argv[3])
    if not (len(old) == len(new) == len(b30)):
        sys.exit("[FAIL] the three manifests have %d, %d, %d fields" % (len(old), len(new), len(b30)))
    first_old = min(n for n in new if old[n] != new[n])
    f_b30 = min(n for n in new if b30[n] != new[n])
    h_need = min(a for a in anchors if a > f_b30)
    rows = []
    for n in sorted(new):
        o = old[n] if old[n] != new[n] else "-"
        b = b30[n] if b30[n] != new[n] else "-"
        if o != "-" or b != "-":
            rows.append("%d %s %s" % (n, o, b))
    with open(argv[4], "w") as fh:
        fh.write("# R0580 sota_hashes_r0580.txt (make_sota_hashes_r0580.py): State of the Art's frame hashes where the OLD golden or the B = 30 build differs from the NEW golden\n")
        fh.write("# old: %s\n# new: %s\n# b30: %s\n" % tuple(a.replace("\n", " ") for a in argv[1:4]))
        fh.write("#= new_total %s\n#= FIRST_OLD %d\n#= F_B30 %d\n#= H_NEED %d\n" % (total, first_old, f_b30, h_need))
        fh.write("\n".join(rows) + "\n")
    print("FIRST_OLD %d F_B30 %d H_NEED %d rows %d (old differs %d, b30 differs %d)" % (first_old, f_b30, h_need, len(rows),
          sum(1 for n in new if old[n] != new[n]), sum(1 for n in new if b30[n] != new[n])))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
