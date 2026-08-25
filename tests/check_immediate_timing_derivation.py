#!/usr/bin/env python3
"""R0390 - every Table 8-5 timing constant, re-derived rather than trusted.

Manifest Sec 7.2 (No Magic) and ADR-0014 Decision 4: a constant must trace to a
source cell, and a transcription error should have to be made twice,
identically, in two differently-shaped records to survive.

This is the third record. `src/machine/am_cpu.c` carries 202 constants
for the immediate instructions, transcribed by hand across many
releases. This script reconstructs each of them from the two source
tables encoded below and fails if any disagrees:

    memory forms   = Table 8-5 "op #, M" base  +  Table 8-1 EA(mode, size)
    register forms = Table 8-5 "op #, Dn" / "op #, An", standalone

PROVENANCE OF THE TABLES BELOW, stated because it is the whole basis:

  Table 8-5 was confirmed cell-for-cell, 37 of 37, by two independent
  records - Francesco's transcription from the printed manual
  (2026-08-26) and the PDF's own text layer - after accounting for one
  documented extraction artefact in which the em-dash of the empty
  "op #, An" column corrupted and split the following number's digits.
  That confirmation settled two cells this project had flagged:
  ADDQ.W #imm,An at 4(1/0) and ANDI.L #imm,Dn at 14(3/0), both of
  which are genuine asymmetries in the printed table rather than
  transcription damage - SUBQ.W #imm,An reads 8(1/0) one row down, and
  ADDI/EORI/ORI/SUBI Long all read 16(3/0) where ANDI reads 14.

  Table 8-1 was read from the PDF text layer, where it extracts
  cleanly, and independently corroborated by the reference corpus: the
  eleven CHK no-trap cells equal 10 + EA in every mode (R0388).
"""
import re
import sys

# Table 8-1, Effective Address Calculation Times: (Byte/Word, Long)
EA = {
    'ai':   ((4, 1, 0), (8, 2, 0)),    'pi':   ((4, 1, 0), (8, 2, 0)),
    'pd':   ((6, 1, 0), (10, 2, 0)),   'di':   ((8, 2, 0), (12, 3, 0)),
    'ix':   ((10, 2, 0), (14, 3, 0)),  'aw':   ((8, 2, 0), (12, 3, 0)),
    'al':   ((12, 3, 0), (16, 4, 0)),  'pcdi': ((8, 2, 0), (12, 3, 0)),
    'pcix': ((10, 2, 0), (14, 3, 0)),  'imm':  ((4, 1, 0), (8, 2, 0)),
}

# Table 8-5, "op #, M" column (the "+" base)
BASE_M = {
    ('addi', 'b'): (12, 2, 1), ('addi', 'w'): (12, 2, 1), ('addi', 'l'): (20, 3, 2),
    ('subi', 'b'): (12, 2, 1), ('subi', 'w'): (12, 2, 1), ('subi', 'l'): (20, 3, 2),
    ('andi', 'b'): (12, 2, 1), ('andi', 'w'): (12, 2, 1), ('andi', 'l'): (20, 3, 2),
    ('eori', 'b'): (12, 2, 1), ('eori', 'w'): (12, 2, 1), ('eori', 'l'): (20, 3, 2),
    ('ori',  'b'): (12, 2, 1), ('ori',  'w'): (12, 2, 1), ('ori',  'l'): (20, 3, 2),
    ('cmpi', 'b'): (8, 2, 0),  ('cmpi', 'w'): (8, 2, 0),  ('cmpi', 'l'): (12, 3, 0),
    ('addq', 'b'): (8, 1, 1),  ('addq', 'w'): (8, 1, 1),  ('addq', 'l'): (12, 1, 2),
    ('subq', 'b'): (8, 1, 1),  ('subq', 'w'): (8, 1, 1),  ('subq', 'l'): (12, 1, 2),
}

# Table 8-5, "op #, Dn" and "op #, An" columns (standalone, no "+")
REG = {
    ('addi', 'b', 'dn'): (8, 2, 0),  ('addi', 'w', 'dn'): (8, 2, 0),
    ('addi', 'l', 'dn'): (16, 3, 0),
    ('subi', 'b', 'dn'): (8, 2, 0),  ('subi', 'w', 'dn'): (8, 2, 0),
    ('subi', 'l', 'dn'): (16, 3, 0),
    ('andi', 'b', 'dn'): (8, 2, 0),  ('andi', 'w', 'dn'): (8, 2, 0),
    ('andi', 'l', 'dn'): (14, 3, 0),   # 14, NOT its four siblings' 16 - confirmed twice
    ('eori', 'b', 'dn'): (8, 2, 0),  ('eori', 'w', 'dn'): (8, 2, 0),
    ('eori', 'l', 'dn'): (16, 3, 0),
    ('ori',  'b', 'dn'): (8, 2, 0),  ('ori',  'w', 'dn'): (8, 2, 0),
    ('ori',  'l', 'dn'): (16, 3, 0),
    ('cmpi', 'b', 'dn'): (8, 2, 0),  ('cmpi', 'w', 'dn'): (8, 2, 0),
    ('cmpi', 'l', 'dn'): (14, 3, 0),
    ('addq', 'b', 'dn'): (4, 1, 0),  ('addq', 'w', 'dn'): (4, 1, 0),
    ('addq', 'l', 'dn'): (8, 1, 0),
    ('addq', 'w', 'an'): (4, 1, 0),    # 4, NOT SUBQ's 8 - confirmed twice
    ('addq', 'l', 'an'): (8, 1, 0),
    ('subq', 'b', 'dn'): (4, 1, 0),  ('subq', 'w', 'dn'): (4, 1, 0),
    ('subq', 'l', 'dn'): (8, 1, 0),
    ('subq', 'w', 'an'): (8, 1, 0),
    ('subq', 'l', 'an'): (8, 1, 0),
}

# Table 8-12, Miscellaneous Instruction Execution Times - the six
# immediate-to-status forms, which share a mnemonic with Table 8-5's
# rows but are a DIFFERENT instruction with its own row and are
# therefore listed separately rather than folded in. Extracted cleanly
# from the PDF text layer:
#   "ANDI to CCR Byte 20 (3/0)   ANDI to SR Word 20 (3/0)
#    EORI to CCR Byte 20 (3/0)   EORI to SR Word 20 (3/0)
#    ORI to CCR Byte 20 (3/0)    ORI to SR Word 20 (3/0)"
STATUS = {
    ('andi', 'b', 'ccr'): (20, 3, 0), ('andi', 'w', 'sr'): (20, 3, 0),
    ('eori', 'b', 'ccr'): (20, 3, 0), ('eori', 'w', 'sr'): (20, 3, 0),
    ('ori',  'b', 'ccr'): (20, 3, 0), ('ori',  'w', 'sr'): (20, 3, 0),
}

MNEMONICS = 'addi|subi|andi|eori|ori|cmpi|addq|subq'
CONST = re.compile(
    r'k_timing_(' + MNEMONICS + r')_([bwl])_([a-z0-9]+)\s*=\s*'
    r'\{\s*(\d+)u,\s*(\d+)u,\s*(\d+)u\s*\}')


def main():
    source = open('src/machine/am_cpu.c').read()
    checked = 0
    problems = []
    for mn, size, mode, n, r, w in CONST.findall(source):
        got = (int(n), int(r), int(w))
        if mode in EA:
            base = BASE_M[(mn, size)]
            ea = EA[mode][1 if size == 'l' else 0]
            want = (base[0] + ea[0], base[1] + ea[1], base[2] + ea[2])
            why = 'Table 8-5 %s + Table 8-1 EA(%s)' % (str(base), mode)
        elif (mn, size, mode) in REG:
            want = REG[(mn, size, mode)]
            why = 'Table 8-5 register column, standalone'
        elif (mn, size, mode) in STATUS:
            want = STATUS[(mn, size, mode)]
            why = 'Table 8-12 Miscellaneous, a different instruction'
        else:
            problems.append('  k_timing_%s_%s_%s - no source cell claims this form; '
                            'either the table above is incomplete or the constant '
                            'should not exist' % (mn, size, mode))
            continue
        checked += 1
        if got != want:
            problems.append('  k_timing_%s_%s_%s = %s   expected %s   (%s)'
                            % (mn, size, mode, got, want, why))

    print('R0390 Table 8-5 derivation check: %d constants re-derived' % checked)
    if problems:
        print('FAIL - %d problem(s):' % len(problems))
        for p in problems:
            print(p)
        return 1
    print('PASS - every one matches the source tables')
    return 0


if __name__ == '__main__':
    sys.exit(main())
