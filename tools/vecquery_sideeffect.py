#!/usr/bin/env python3
"""R0371 evidence: does a -(An)/(An)+ side effect survive an Address Error?

Committed so the release's figures can be re-derived by anyone, from a
decoded corpus file, without trusting a number written in a document
(Manifest Sec 4.4, Sec 30.11; Gate 2 finding F-18).

The corpus is SingleStepTests/m68000, generated from MAME's microcoded
68000 core. It is NOT an Authorized Technical Ground Truth source; see
R0367's specification S-6. This script reports what it says, nothing
more.

Usage:
  tools/vecquery_sideeffect.py <decoded.json> <family>

  family: addx-pd | subx-pd | move | cmpm
"""
import json, sys, collections

def areg(st, n):
    """A7 is USP or SSP depending on the S bit of that state's own SR."""
    if n != 7:
        return st['a%d' % n]
    return st['ssp'] if (st['sr'] >> 13) & 1 else st['usp']

def load(path):
    return json.load(open(path))

def opcode_of(case):
    ram = dict((a & 0xFFFFFF, v) for a, v in case['initial']['ram'])
    pc = (case['initial']['pc'] - 4) & 0xFFFFFF     # their m_au is our pc + 4
    hi, lo = ram.get(pc), ram.get((pc + 1) & 0xFFFFFF)
    if hi is None or lo is None:
        return None
    return (hi << 8) | lo

MOVE_SIZE = {1: 1, 3: 2, 2: 4}      # bits 13-12 -> operand size in bytes

GROUP0_FRAME = 14      # seven words, pushed by an Address Error
MODE_NAME = {3: '(An)+', 4: '-(An)'}

def classify(case, reg, size, mode, faulted):
    """Return 'committed' | 'unchanged' | 'a7-ambiguous' | 'other'.

    mode is 3 (postincrement) or 4 (predecrement). For A7 the operand
    size is the stack-aligned amount.

    Two A7 complications, both real and both easy to mistake for a
    disagreement (Gate 2 finding F-8):

      - If the exception switches privilege, A7 names USP before and SSP
        after, and no comparison is meaningful: 'a7-ambiguous'.
      - If A7 is ALSO the operand register and the fault pushes its frame
        on the same stack, the observed delta is the side effect PLUS 14.
        A7 moving by 16 rather than 2 is the side effect committing and
        the frame landing on top of it, not a divergence.
    """
    step = 2 if (reg == 7 and size == 1) else size
    before = areg(case['initial'], reg)
    after = areg(case['final'], reg)
    sup_before = (case['initial']['sr'] >> 13) & 1
    sup_after = (case['final']['sr'] >> 13) & 1
    if reg == 7 and sup_before != sup_after:
        return 'a7-ambiguous'
    expect = (before - step) if mode == 4 else (before + step)
    if after == (expect & 0xFFFFFFFF):
        return 'committed'
    if reg == 7 and faulted and after == ((expect - GROUP0_FRAME) & 0xFFFFFFFF):
        return 'committed'          # committed, then the frame pushed on top
    if after == before:
        return 'unchanged'
    if reg == 7 and faulted and after == ((before - GROUP0_FRAME) & 0xFFFFFFFF):
        return 'unchanged'
    return 'other'

def address_of(case, reg, size, mode):
    step = 2 if (reg == 7 and size == 1) else size
    base = areg(case['initial'], reg)
    return ((base - step) if mode == 4 else base) & 0xFFFFFFFF

def run(path, family):
    cases = load(path)
    tally = collections.Counter()
    frames = 0
    total_faulting = 0
    for cs in cases:
        op = opcode_of(cs)
        if op is None:
            continue

        operands = []      # (register, size, mode, role)
        if family in ('addx-pd', 'subx-pd'):
            top = 0xD000 if family == 'addx-pd' else 0x9000
            if (op & 0xF000) != top or (op & 0x0130) != 0x0100 or not (op & 0x0008):
                continue
            if ((op >> 6) & 3) == 3:
                continue
            size = {0: 1, 1: 2, 2: 4}[(op >> 6) & 3]
            operands = [(op & 7, size, 4, 'source'),
                        ((op >> 9) & 7, size, 4, 'destination')]
        elif family == 'cmpm':
            if (op & 0xF138) != 0xB108:
                continue
            size = {0: 1, 1: 2, 2: 4}[(op >> 6) & 3]
            operands = [(op & 7, size, 3, 'source'),
                        ((op >> 9) & 7, size, 3, 'destination')]
        elif family == 'move':
            # UNAMBIGUOUS CASES ONLY. A MOVE with memory on both sides
            # can fault on either, and attributing the fault to the wrong
            # operand silently invents a counterexample - it did exactly
            # that twice while this evidence was being assembled. So only
            # cases with a SINGLE memory access are counted:
            #   Dn -> -(An)/(An)+     the destination is the only access
            #   -(An)/(An)+ -> Dn     the source is the only access
            if (op >> 12) not in (1, 2, 3):
                continue
            size = MOVE_SIZE[op >> 12]
            smode, sreg = (op >> 3) & 7, op & 7
            dmode, dreg = (op >> 6) & 7, (op >> 9) & 7
            if smode == 0 and dmode in (3, 4):
                operands.append((dreg, size, dmode, 'destination'))
            elif dmode == 0 and smode in (3, 4):
                operands.append((sreg, size, smode, 'source'))
            else:
                continue
        else:
            raise SystemExit('unknown family: %s' % family)

        if not operands:
            continue
        # Only word and long accesses can raise an Address Error.
        if size == 1:
            continue
        addrs = [address_of(cs, r, sz, m) for r, sz, m, _ in operands]
        if not any(a & 1 for a in addrs):
            continue
        total_faulting += 1
        # A7 as an operand register shifts the observed SSP delta by its
        # own side effect, so accept the frame at either offset.
        delta = cs['initial']['ssp'] - cs['final']['ssp']
        if delta == GROUP0_FRAME or any(
                r == 7 and delta == GROUP0_FRAME + (2 if (r == 7 and sz == 1) else sz)
                for r, sz, m, _ in operands):
            frames += 1
        # The FIRST operand whose own address is odd is the one that faults;
        # operands after it never have their address computed at all.
        for i, (r, sz, m, role) in enumerate(operands):
            if addrs[i] & 1:
                tally['%-4s %s size %d  FAULTING %-4s : %s'
                      % (MODE_NAME[m], role[:4], sz, '', classify(cs, r, sz, m, True))] += 1
                break
            tally['%-4s %s size %d  sound-first    : %s'
                  % (MODE_NAME[m], role[:4], sz, classify(cs, r, sz, m, True))] += 1

    print('  file            : %s' % path)
    print('  family          : %s' % family)
    print('  faulting cases  : %d' % total_faulting)
    print('  group-0 frames  : %d  (SSP moved by exactly 14)' % frames)
    for k in sorted(tally):
        print('    %-46s %d' % (k, tally[k]))

if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    run(sys.argv[1], sys.argv[2])
