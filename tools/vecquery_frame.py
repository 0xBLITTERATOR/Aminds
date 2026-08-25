#!/usr/bin/env python3
"""R0378 - the group-0 (Address Error) frame divergence instrument.

Committed for the same reason R0371 committed tools/vecquery_sideeffect.py:
so that no figure in this campaign has to be taken on trust (Manifest
Sec 4.4, Sec 30.11).

The corpus is SingleStepTests/m68000, generated from MAME's microcoded
68000 core. It is NOT an Authorized Technical Ground Truth source; see
R0367's specification S-6. This tool reports what it says and decides
nothing.

Usage:
  tools/vecflat.py decoded.json > cases.flat
  build/am68k_frames < cases.flat > ours.txt
  tools/vecquery_frame.py decoded.json ours.txt [--per-field] [--terse]

`--terse` emits tab-separated counters for aggregation across families;
tools/frame_sweep.sh drives the whole corpus that way.

The group-0 frame, 7 words, as this model pushes it (am_cpu.c,
am_cpu_raise_address_error) and as the MC68000 stacks it:

  +0   special status word   5 defined bits (R/W, I/N, FC2-FC0), 11 undefined
  +2   access address        two words
  +6   instruction register  one word
  +8   status register       one word
  +10  program counter       two words
"""
import json, sys, collections

KIND_CONVENTION = 4          # AM_CPU_TIMING_KIND_CONVENTION

SSW_DEFINED_MASK = 0x001F    # R/W (4), I/N (3), FC2-FC0 (2-0)
SSW_UNDEFINED_MASK = 0xFFE0


def be(bs, off, n):
    v = 0
    for i in range(n):
        v = (v << 8) | bs[off + i]
    return v


def corpus_faulted(case):
    """The corpus reports an address error as an `re` or `we` transaction."""
    for t in case.get('transactions') or []:
        if isinstance(t, list) and t and t[0] in ('re', 'we'):
            return True
    return False


def privilege_switched(case):
    """Did taking the exception change the S bit?

    When it did, **A7 names a different register before and after** - USP
    before, SSP after - so any comparison phrased in terms of A7 is
    meaningless for that case. R0371 learned this the hard way: 26
    apparent counterexamples there were an unaccounted A7 delta.

    This tool therefore compares `cpu.ssp`, the REGISTER, because a
    group-0 frame always pushes on the supervisor stack whatever mode the
    fault happened in. The ambiguity is not avoided silently - it is
    counted and printed, so a reader can see how many cases it covers.
    """
    return ((case['initial']['sr'] >> 13) & 1) != ((case['final']['sr'] >> 13) & 1)


def corpus_frame(case):
    """The fourteen frame bytes from final.ram, or None if not all present.

    An unobservable frame is not a divergent one, so a case whose
    final.ram does not name every one of the fourteen bytes is EXCLUDED
    by construction rather than counted as a disagreement.
    """
    ssp = case['final']['ssp']
    ram = dict((a & 0xFFFFFF, v) for a, v in case['final'].get('ram', []))
    out = []
    for i in range(14):
        b = ram.get((ssp + i) & 0xFFFFFF)
        if b is None:
            return None
        out.append(b)
    return out


def main(json_path, ours_path, per_field=False, terse=False):
    cases = json.load(open(json_path))
    ours = [l.strip() for l in open(ours_path) if l.strip()]

    if len(ours) != len(cases):
        print("  !! %d corpus cases but %d output lines - the streams are not "
              "aligned; regenerate both from the same file" % (len(cases), len(ours)))
        return 1

    tally = collections.Counter()
    field = collections.Counter()
    ssw_examples = []

    for case, line in zip(cases, ours):
        tally['cases'] += 1
        if line.startswith('REFUSED'):
            tally['refused (NOT_IMPLEMENTED)'] += 1
            continue
        if line == 'UNPARSED':
            # The runner could not parse the case. Counted and named, never
            # silently dropped: a shortened stream misaligns every case
            # after it, which is how MOVEM.l lost 5 cases before R0378's
            # own Gate 4 caught it by counting.
            tally['unparsed by the runner'] += 1
            continue

        parts = line.split()
        kind = int(parts[0])
        ssp_before = int(parts[1])
        ssp_after = int(parts[2])
        our_bytes = [int(x) for x in parts[5:19]]

        theirs = corpus_faulted(case)
        # We faulted when we published the CONVENTION cell AND the stack
        # actually moved by a frame. Publishing CONVENTION alone is not
        # taking an exception - STOP and MOVEM publish it too.
        we = (kind == KIND_CONVENTION) and ((ssp_before - ssp_after) & 0xFFFFFFFF) == 14

        if kind == KIND_CONVENTION and not we:
            tally['CONVENTION published WITHOUT a frame (STOP/MOVEM/RTR class)'] += 1

        if (theirs or we) and privilege_switched(case):
            tally['(of the faulting cases, A7 changed meaning: user -> supervisor)'] += 1

        if theirs and we:
            tally['both raise an address error'] += 1
        elif theirs and not we:
            tally['only the CORPUS raises one'] += 1
            continue
        elif we and not theirs:
            tally['only THIS MODEL raises one'] += 1
            continue
        else:
            continue

        their_bytes = corpus_frame(case)
        if their_bytes is None:
            tally['both fault, frame not fully observable (excluded)'] += 1
            continue

        if ssp_after != case['final']['ssp']:
            tally['both fault, but the frame lands at a DIFFERENT SSP'] += 1
            continue

        tally['both fault, same SSP - frame comparable'] += 1

        ours_ssw = be(our_bytes, 0, 2)
        their_ssw = be(their_bytes, 0, 2)
        pairs = [
            ('SSW defined bits (R/W, I/N, FC)',
             ours_ssw & SSW_DEFINED_MASK, their_ssw & SSW_DEFINED_MASK),
            ('SSW undefined bits (11)',
             ours_ssw & SSW_UNDEFINED_MASK, their_ssw & SSW_UNDEFINED_MASK),
            ('access address', be(our_bytes, 2, 4), be(their_bytes, 2, 4)),
            ('instruction register', be(our_bytes, 6, 2), be(their_bytes, 6, 2)),
            ('status register', be(our_bytes, 8, 2), be(their_bytes, 8, 2)),
            ('program counter', be(our_bytes, 10, 4), be(their_bytes, 10, 4)),
        ]
        for name, a, b in pairs:
            if a == b:
                field[name + ' AGREE'] += 1
            else:
                field[name + ' DIFFER'] += 1
                if per_field and name == 'access address':
                    field['ADDRDELTA %+d' % (b - a)] += 1
                if per_field and name == 'status register':
                    ram0 = dict((x & 0xFFFFFF, v) for x, v in case['initial'].get('ram', []))
                    ipc = (case['initial']['pc'] - 4) & 0xFFFFFF
                    hi, lo = ram0.get(ipc), ram0.get((ipc + 1) & 0xFFFFFF)
                    op = ((hi << 8) | lo) if (hi is not None and lo is not None) else 0
                    field['SRDIFF op=%04X initial=%04X ours=%04X theirs=%04X'
                          % (op, case['initial']['sr'], a, b)] += 1
                if per_field and name.startswith('SSW defined'):
                    field['SSWDIFF ours=%02X theirs=%02X' % (a, b)] += 1
                    ram0 = dict((x & 0xFFFFFF, v) for x, v in case['initial'].get('ram', []))
                    ipc = (case['initial']['pc'] - 4) & 0xFFFFFF
                    hi, lo = ram0.get(ipc), ram0.get((ipc + 1) & 0xFFFFFF)
                    if hi is not None and lo is not None:
                        field['SSWOPCODE %04X' % ((hi << 8) | lo)] += 1
                    if len(ssw_examples) < 6:
                        ssw_examples.append((case['name'], a, b))

    if terse:
        for k, v in sorted(tally.items()):
            print("T\t%s\t%d" % (k, v))
        for k, v in sorted(field.items()):
            print("F\t%s\t%d" % (k, v))
        return 0

    print("  file: %s" % json_path)
    for k in ('cases', 'refused (NOT_IMPLEMENTED)',
              'CONVENTION published WITHOUT a frame (STOP/MOVEM/RTR class)',
              'both raise an address error',
              'only the CORPUS raises one', 'only THIS MODEL raises one',
              'both fault, frame not fully observable (excluded)',
              'both fault, but the frame lands at a DIFFERENT SSP',
              'both fault, same SSP - frame comparable',
              'unparsed by the runner',
              '(of the faulting cases, A7 changed meaning: user -> supervisor)'):
        if tally[k]:
            print("    %-58s %7d" % (k, tally[k]))

    comparable = tally['both fault, same SSP - frame comparable']
    if comparable:
        print("    ---- word by word, over %d comparable frames ----" % comparable)
        for name in ('SSW defined bits (R/W, I/N, FC)', 'access address',
                     'status register', 'instruction register',
                     'program counter', 'SSW undefined bits (11)'):
            ok = field[name + ' AGREE']
            bad = field[name + ' DIFFER']
            print("      %-34s agree %7d (%5.1f%%)   differ %7d"
                  % (name, ok, 100.0 * ok / comparable if comparable else 0.0, bad))
    for n, a, b in ssw_examples:
        print("      e.g. %-34s ours %02X  corpus %02X" % (n[:34], a, b))
    return 0


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    if len(args) != 2:
        raise SystemExit(__doc__)
    sys.exit(main(args[0], args[1], '--per-field' in sys.argv,
                  '--terse' in sys.argv))
