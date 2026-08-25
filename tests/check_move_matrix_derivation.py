#!/usr/bin/env python3
"""R0391 - Tables 8-2 and 8-3, checked against the page images.

Manifest Sec 7.2 and ADR-0014 Decision 4: a constant traces to a source
cell, and a transcription error should have to be made twice,
identically, in two differently-shaped records.

PROVENANCE. Francesco supplied page images of Table 8-2 (Move Byte and
Word Instruction Execution Times) and Table 8-3 (Move Long Instruction
Execution Times) on 2026-08-26. The two grids below are transcribed
from those images. `src/machine/am_cpu.c` holds the same data in a
different shape - two [12][8] matrices with the An column removed
(MOVEA's, a different mnemonic), plus 24 standalone MOVEA constants
that carry that column. This script reconstructs all 216 printed cells
from the source and fails on any disagreement.

WHAT THE IMAGES SETTLED. MOVE.L (d16,PC),(xxx).L - research finding
F-10, flagged at R0325, quarantined at R0326, untouched at R0327,
carried as a withheld {0,0,0} from R0361 - is printed 32(5/2). Its read
count contradicts both the table's own additive structure and the
physical access count, which give 6. ADR-0014 Decision 1 defines r/w as
the DOCUMENTED bus-cycle counts, so the printed 5 is what the field
holds and the anomaly is recorded rather than corrected.
"""
import re
import sys

ROWS = ['Dn', 'An', '(An)', '(An)+', '-(An)', '(d16,An)', '(d8,An,Xn)',
        '(xxx).W', '(xxx).L', '(d16,PC)', '(d8,PC,Xn)', '#<data>']
# printed column order; index 1 (An) is MOVEA's and is carried separately
DEST = ['Dn', 'An', '(An)', '(An)+', '-(An)', '(d16,An)', '(d8,An,Xn)',
        '(xxx).W', '(xxx).L']
# source-mode suffixes used by the MOVEA constant names, in ROWS order
MOVEA_SUFFIX = ['dn', 'an', 'ai', 'pi', 'pd', 'di', 'ix', 'aw', 'al',
                'pcdi', 'pcix', 'imm']

TABLE_8_2 = """
4,1,0   4,1,0   8,1,1   8,1,1   8,1,1   12,2,1  14,2,1  12,2,1  16,3,1
4,1,0   4,1,0   8,1,1   8,1,1   8,1,1   12,2,1  14,2,1  12,2,1  16,3,1
8,2,0   8,2,0   12,2,1  12,2,1  12,2,1  16,3,1  18,3,1  16,3,1  20,4,1
8,2,0   8,2,0   12,2,1  12,2,1  12,2,1  16,3,1  18,3,1  16,3,1  20,4,1
10,2,0  10,2,0  14,2,1  14,2,1  14,2,1  18,3,1  20,3,1  18,3,1  22,4,1
12,3,0  12,3,0  16,3,1  16,3,1  16,3,1  20,4,1  22,4,1  20,4,1  24,5,1
14,3,0  14,3,0  18,3,1  18,3,1  18,3,1  22,4,1  24,4,1  22,4,1  26,5,1
12,3,0  12,3,0  16,3,1  16,3,1  16,3,1  20,4,1  22,4,1  20,4,1  24,5,1
16,4,0  16,4,0  20,4,1  20,4,1  20,4,1  24,5,1  26,5,1  24,5,1  28,6,1
12,3,0  12,3,0  16,3,1  16,3,1  16,3,1  20,4,1  22,4,1  20,4,1  24,5,1
14,3,0  14,3,0  18,3,1  18,3,1  18,3,1  22,4,1  24,4,1  22,4,1  26,5,1
8,2,0   8,2,0   12,2,1  12,2,1  12,2,1  16,3,1  18,3,1  16,3,1  20,4,1
"""

TABLE_8_3 = """
4,1,0   4,1,0   12,1,2  12,1,2  12,1,2  16,2,2  18,2,2  16,2,2  20,3,2
4,1,0   4,1,0   12,1,2  12,1,2  12,1,2  16,2,2  18,2,2  16,2,2  20,3,2
12,3,0  12,3,0  20,3,2  20,3,2  20,3,2  24,4,2  26,4,2  24,4,2  28,5,2
12,3,0  12,3,0  20,3,2  20,3,2  20,3,2  24,4,2  26,4,2  24,4,2  28,5,2
14,3,0  14,3,0  22,3,2  22,3,2  22,3,2  26,4,2  28,4,2  26,4,2  30,5,2
16,4,0  16,4,0  24,4,2  24,4,2  24,4,2  28,5,2  30,5,2  28,5,2  32,6,2
18,4,0  18,4,0  26,4,2  26,4,2  26,4,2  30,5,2  32,5,2  30,5,2  34,6,2
16,4,0  16,4,0  24,4,2  24,4,2  24,4,2  28,5,2  30,5,2  28,5,2  32,6,2
20,5,0  20,5,0  28,5,2  28,5,2  28,5,2  32,6,2  34,6,2  32,6,2  36,7,2
16,4,0  16,4,0  24,4,2  24,4,2  24,4,2  28,5,2  30,5,2  28,5,2  32,5,2
18,4,0  18,4,0  26,4,2  26,4,2  26,4,2  30,5,2  32,5,2  30,5,2  34,6,2
12,3,0  12,3,0  20,3,2  20,3,2  20,3,2  24,4,2  26,4,2  24,4,2  28,5,2
"""


def grid(text):
    rows = [[tuple(int(v) for v in cell.split(','))
             for cell in line.split()]
            for line in text.strip().split('\n')]
    assert len(rows) == 12 and all(len(r) == 9 for r in rows)
    return rows


def matrix(source, name):
    m = re.search(r'k_timing_%s\[12\]\[8\]\s*=\s*\{(.*?)\n\};' % name, source, re.S)
    if m is None:
        raise SystemExit('FAIL - k_timing_%s not found' % name)
    cells = [tuple(int(v) for v in c)
             for c in re.findall(r'\{\s*(\d+)u,\s*(\d+)u,\s*(\d+)u\s*\}', m.group(1))]
    if len(cells) != 96:
        raise SystemExit('FAIL - k_timing_%s holds %d cells, expected 96'
                         % (name, len(cells)))
    return [cells[i * 8:(i + 1) * 8] for i in range(12)]


def movea(source, size, suffix):
    m = re.search(r'k_timing_movea_%s_%s\s*=\s*\{\s*(\d+)u,\s*(\d+)u,\s*(\d+)u\s*\}'
                  % (size, suffix), source)
    return tuple(int(v) for v in m.groups()) if m else None


def main():
    source = open('src/machine/am_cpu.c').read()
    checked = 0
    problems = []
    for label, printed, stored, size in (
            ('8-2', grid(TABLE_8_2), matrix(source, 'move_bw'), 'w'),
            ('8-3', grid(TABLE_8_3), matrix(source, 'move_l'), 'l')):
        for ri, row in enumerate(printed):
            # the eight MOVE destinations: the printed row minus the An column
            for ci, want in enumerate([row[0]] + row[2:]):
                checked += 1
                got = stored[ri][ci]
                if got != want:
                    problems.append('  Table %s  row %-11s col %-11s  stored=%s  page=%s'
                                    % (label, ROWS[ri],
                                       [d for d in DEST if d != 'An'][ci], got, want))
            # the An column, carried by MOVEA's own standalone constants
            checked += 1
            got = movea(source, size, MOVEA_SUFFIX[ri])
            if got is None:
                problems.append('  Table %s  row %-11s col An  - k_timing_movea_%s_%s '
                                'is missing' % (label, ROWS[ri], size, MOVEA_SUFFIX[ri]))
            elif got != row[1]:
                problems.append('  Table %s  row %-11s col An           stored=%s  page=%s'
                                % (label, ROWS[ri], got, row[1]))

    print('R0391 MOVE matrix page-image check: %d printed cells verified' % checked)
    if problems:
        print('FAIL - %d problem(s):' % len(problems))
        for p in problems:
            print(p)
        return 1
    print('PASS - every cell matches the page images')
    return 0


if __name__ == '__main__':
    sys.exit(main())
