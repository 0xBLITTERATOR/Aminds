#!/usr/bin/env python3
"""R0361 - generator for the MOVE matrix's 280 dispatch rows and the 218
public opcode constants they need that did not already exist.

Run ONCE; its output is committed as ordinary source (ADR-0017 Decision 6,
condition U10 - "generated ONCE by a script committed under tools/, and the
generated file is committed as ordinary source. No build-time generation
step is introduced; ADR-0001's build model is untouched"). Nothing in the
build invokes this file.

    python3 tools/gen_move_rows.py --section constants   # for am_cpu.h
    python3 tools/gen_move_rows.py --section rows        # for am_cpu.c
    python3 tools/gen_move_rows.py --section check       # self-verification

WHAT IT EMITS, and why exactly 280.

    3 sizes x 12 sources x 8 destinations = 288, less the 8 illegal
    byte-size An-source cells = 280 (ADR-0017 Context).

MOVE has EIGHT destinations, not nine. The ninth column of Tables 8-2/8-3
is An - that is MOVEA, a different mnemonic with different flag semantics
(ADR-0017 Context, "MOVE has 8 destinations, not 9"). This generator
therefore refuses to emit any row whose destination mode is 001, and
asserts that refusal below: a generator written from the erroneous
factorisation would emit 24 rows carrying MOVEA's own encodings, which in
a first-match-wins table are either dead or shadow MOVEA entirely.

ENCODING (M68000 Programmer's Reference Manual; specs/effective_address_
layer.md Sec 2). The two operands' fields are in OPPOSITE order:

     15 14 | 13 12 | 11 10 9 |  8 7 6  | 5 4 3 | 2 1 0
       0 0 |  size | dst REG | dst MODE| src MODE| src REG

MASK derivation, from the tightest-wildcard rule every MOVE constant in
am_cpu.h already follows: bits 15-12 (the 00 prefix and the size field),
the destination mode (bits 8-6) and the source mode (bits 5-3) are always
FIXED by a row, so the base mask is

    0xF000 | 0x01C0 | 0x0038 = 0xF1F8

and a register field becomes fixed too whenever its mode is 111, because
mode 7 uses the register field as a sub-mode selector:

    source mode 111      -> mask |= 0x0007  ->  0xF1FF
    destination mode 111 -> mask |= 0x0E00  ->  0xFFF8   (both: 0xFFFF)

MATCH is the encoding itself with every wildcard field zero.

The script verifies its own derivation against whatever MOVE matrix
constants am_cpu.h already holds: it parses the header, requires at least
the 62 that R0008-R0360 wrote by hand (retained, never retired - ADR-0017
Decision 5 / U6), and requires EVERY one of them to agree with the
derivation above. A single disagreement is a real finding and aborts the
run. When it was first run, at Gate 3 of R0361, the header held exactly
those 62 and the run reported "62 names, 124 constants, 0 mismatches,
218 cells needing a new constant". Re-run against the committed source it
reports 280 names and 0 new constants needed - which is the statement that
the committed output is complete.
"""

import argparse
import os
import re
import sys

# The canonical EA index IS the 68000's own mode/register encoding order,
# which is also the row order of Tables 8-2/8-3 (ADR-0017 Decision 7, which
# retires H-EA2). Index -> (suffix, mode, reg).
SOURCES = [
    ("DN",   0, 0),
    ("AN",   1, 0),
    ("AI",   2, 0),
    ("PI",   3, 0),
    ("PD",   4, 0),
    ("DI",   5, 0),
    ("IX",   6, 0),
    ("AW",   7, 0),
    ("AL",   7, 1),
    ("PCDI", 7, 2),
    ("PCIX", 7, 3),
    ("IMM",  7, 4),
]

# The eight MOVE destinations: the nine columns of Tables 8-2/8-3 less the
# An column, which is MOVEA's.
DESTINATIONS = [
    ("DN", 0, 0),
    ("AI", 2, 0),
    ("PI", 3, 0),
    ("PD", 4, 0),
    ("DI", 5, 0),
    ("IX", 6, 0),
    ("AW", 7, 0),
    ("AL", 7, 1),
]

# Size field: 01 = byte, 11 = word, 10 = long (PRM; NOT the numeric order).
SIZES = [("B", 1), ("W", 3), ("L", 2)]

HEADER = os.path.join("include", "aminds", "am_cpu.h")


def cells():
    """The 280 legal cells, in size x source x destination order."""
    out = []
    for size_suffix, size_field in SIZES:
        for src_suffix, src_mode, src_reg in SOURCES:
            if size_suffix == "B" and src_mode == 1:
                # An is illegal as a source at byte size: address registers
                # cannot hold byte quantities. These are the 8 cells that
                # make 288 into 280.
                continue
            for dst_suffix, dst_mode, dst_reg in DESTINATIONS:
                assert dst_mode != 1, "destination mode 001 is MOVEA, never MOVE"
                mask = 0xF1F8
                if src_mode == 7:
                    mask |= 0x0007
                if dst_mode == 7:
                    mask |= 0x0E00
                match = ((size_field << 12) | (dst_reg << 9) | (dst_mode << 6)
                         | (src_mode << 3) | src_reg)
                out.append({
                    "name": "AM_CPU_OPCODE_MOVE_%s_%s_%s" % (
                        size_suffix, src_suffix, dst_suffix),
                    "mask": mask,
                    "match": match,
                })
    return out


def existing_constants(root):
    """The MOVE matrix constants already in am_cpu.h, by name."""
    path = os.path.join(root, HEADER)
    text = open(path, "r").read()
    found = {}
    pattern = re.compile(
        r"^#define\s+(AM_CPU_OPCODE_MOVE_[BWL]_[A-Z]+_[A-Z]+_(MASK|MATCH))\s+"
        r"\(\(uint16_t\)0x([0-9A-Fa-f]{4})u\)\s*$", re.M)
    for m in pattern.finditer(text):
        found[m.group(1)] = int(m.group(3), 16)
    return found


def check(root, stream=sys.stdout):
    rows = cells()
    assert len(rows) == 280, "expected 280 legal cells, derived %d" % len(rows)
    seen = set()
    for row in rows:
        assert row["name"] not in seen, "duplicate cell name %s" % row["name"]
        seen.add(row["name"])
        assert (row["match"] & row["mask"]) == row["match"], row["name"]

    found = existing_constants(root)
    names = set(n.rsplit("_", 1)[0] for n in found)
    log = lambda text: print(text, file=stream)
    log("existing MOVE matrix constants in %s: %d (%d names)"
        % (HEADER, len(found), len(names)))
    if len(names) < 62:
        log("FAIL: expected at least the 62 retained constants, found %d"
            % len(names))
        return 1

    mismatches = []
    for row in rows:
        for suffix, key in (("MASK", "mask"), ("MATCH", "match")):
            full = row["name"] + "_" + suffix
            if full in found and found[full] != row[key]:
                mismatches.append((full, found[full], row[key]))
    log("derivation vs. the retained constants: %d checked, %d mismatches"
        % (len(names) * 2, len(mismatches)))
    for full, was, now in mismatches:
        log("  MISMATCH %s: header 0x%04X, derived 0x%04X" % (full, was, now))

    missing = [r for r in rows if (r["name"] + "_MASK") not in found]
    log("cells needing a new constant: %d" % len(missing))
    return 1 if mismatches else 0


def emit_constants(root):
    rows = cells()
    found = existing_constants(root)
    new = [r for r in rows if (r["name"] + "_MASK") not in found]
    if not new:
        return  # the committed source already holds all 280 - see the docstring
    width = max(len(r["name"]) for r in new) + len("_MATCH")
    for r in new:
        print("#define %-*s ((uint16_t)0x%04Xu)"
              % (width, r["name"] + "_MASK", r["mask"]))
        print("#define %-*s ((uint16_t)0x%04Xu)"
              % (width, r["name"] + "_MATCH", r["match"]))


def emit_rows(root):
    rows = cells()
    width = max(len(r["name"]) for r in rows) + len("_MATCH,")
    for r in rows:
        # The one QUARANTINED cell (ADR-0017 Decision 9, ADR-0014 Decision 5,
        # research finding F-10): MOVE.L (d16,PC),(xxx).L is printed 32(5/2),
        # the table's own structure requires 32(6/2), and no page image has
        # settled it. The row publishes nothing, so the dispatcher writes
        # UNAVAILABLE - the disclosed-absence mechanism, not a guess.
        quarantined = r["name"] == "AM_CPU_OPCODE_MOVE_L_PCDI_AL"
        publishes = "0u" if quarantined else "1u"
        line = ("    { %-*s %-*s handle_move_generic, %s },"
                % (width, r["name"] + "_MASK,", width, r["name"] + "_MATCH,",
                   publishes))
        if quarantined:
            line += " /* QUARANTINED: F-10, ADR-0014 D5 */"
        print(line)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--section", required=True,
                        choices=("constants", "rows", "check"))
    parser.add_argument("--root", default=os.path.join(
        os.path.dirname(os.path.abspath(__file__)), ".."))
    args = parser.parse_args()

    status = check(args.root,
                   sys.stdout if args.section == "check" else sys.stderr)
    if status != 0:
        return status
    if args.section == "constants":
        emit_constants(args.root)
    elif args.section == "rows":
        emit_rows(args.root)
    return 0


if __name__ == "__main__":
    sys.exit(main())
