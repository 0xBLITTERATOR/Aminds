#!/usr/bin/env bash
#
# check_cck_structure.sh - R0563 Gate 3 on ADR-0023 Amendment A3, the board investigation's option D (docs/gate3_a3/board_investigation.md,
# section 7 D): THE PER-COLOUR-CLOCK FUNCTION OF A BOARD IMAGE MUST HAVE THE SHIPPED IMAGE'S STRUCTURE.
#
# Why this exists. The sitting of 2026-11-21 (docs/gate3_a3/sitting_notes.md) read rule L failing on Spooky Town at t = 10 and t = 120 on A3's
# F image, with the emulated workload unchanged (the investigation, section 3) and core 0 about 1.5 % slower per field across the title
# (section 4). What differs in the board image is the shape of the chipset tick, enter_one_cck.part.0: the same instruction COUNT as the
# shipped image's (Gate 3's C-6 compared counts and passed) but a different layout, caused by A2's split of derive_ipl into ipl_level_of plus
# a wrapper, which the tick inlines (section 6; the scratch variants V2a and V0r show it in both directions). Like R0559's
# check_audio_loop_split.sh, this guards a COMPILER's behaviour that nothing behavioural can see.
#
# What it compares: the two ELFs' disassemblies (aarch64-none-elf-objdump -d), function by function, with every immediate and memory offset
# masked (`#...`) and every symbolic address masked (`<sym+off>`), so that what remains is the instruction sequence with its registers and
# its control flow. A function has THE SAME STRUCTURE iff (a) the masked sequences are equal and (b) every branch whose target lies inside the
# function itself goes to the same offset in both (the control-flow graph is the same). Targets in other symbols (calls, adrp pages of data)
# may move: that is placement, not structure.
#   SC0 (only with --img) the candidate image IS the candidate ELF: objcopy -O binary of the ELF equals the delivered kernel8 bytes, so the
#       verdict is about the bytes the board boots.
#   SC1 THE GUARD: enter_one_cck.part.0 has the same structure in both.
#   SC2 the hot functions A3 does not change have the same structure in both: the tick's other clones, the per-step bus calls, the per-line
#       hand-overs and the cores' spin (the list below). A function missing from either ELF FAILS (the compiler renamed or merged it: the
#       list is to be reclassified, never silently skipped).
#   SC3 (information, not a criterion) the functions A3 changes by design: the step loop (guest_run_kickstart.constprop.0: D-A3.4's poll
#       and A2's step-end stamps), am_bus_cpu_cycle (the request stamp), ks_field; the size of their changed regions is printed. Whether
#       their cost matters on the board is what the research boot of V2a asked (docs/gate3_a3/run_sheet_v2a.md), not this check.
#
# --selftest: the comparator on synthetic listings: equal but for immediates, offsets and external targets -> SAME; one instruction inserted
# -> DIFFERS; one register changed -> DIFFERS; an internal branch retargeted -> DIFFERS; a function absent -> FAIL.
#
# NOT WIRED into verify (2026-11-21): it is to be wired with ADR-0023 A3's addendum D-A3.8 (docs/gate3_a3/adr0023_a3_addendum_d_a3_8.md,
# item 4), if he ratifies it. Run by hand: on A3 as sat it FAILS at SC1; on the research variant V2a it PASSES (docs/gate3_a3/evidence/
# v2a_research_host_and_image.txt, section 4).
# [2026-11-21, after the blind Gate 2 review of D-A3.8 (C-7): these lines cited run_sheet_v2a.txt and adr0023_a3_addendum_d_a3_8.txt,
#  renamed .md, and evidence/cck_structure_check.txt, which never existed. Fixed, not worked around.]
# Usage: bash check_cck_structure.sh [--img <candidate kernel8.img>] <shipped-base.elf> <candidate.elf>
#        bash check_cck_structure.sh --selftest
# Environment: RPI4_TOOLCHAIN_BIN (default the project's aarch64-none-elf toolchain).
set -u
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
OBJDUMP="${TCB}/aarch64-none-elf-objdump"; OBJCOPY="${TCB}/aarch64-none-elf-objcopy"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0563_cck.XXXXXX")"; trap 'rm -rf "${X}"' EXIT

cat > "${X}/cmp.py" <<'PY'
import sys, re, difflib
SC1 = ['enter_one_cck.part.0']
SC2 = ['enter_one_cck.lto_priv.0', 'enter_one_cck.constprop.0', 'am_bus_present', 'am_bus_settle.constprop.0',
       'am_bus_instruction_boundary.constprop.0', 'am_bus_deliver_rows', 'cores_spin.lto_priv.0', 'bus_den_hand_over.lto_priv.0',
       'am_memory_read16', 'am_memory_write16']
SC3 = ['guest_run_kickstart.constprop.0', 'am_bus_cpu_cycle', 'ks_field.lto_priv.0']
def load(path):
    F = {}; cur = None
    for l in open(path, errors='replace'):
        m = re.match(r'^([0-9a-f]+) <(.+)>:$', l)
        if m: cur = m.group(2); base = int(m.group(1), 16); F[cur] = []; continue
        m = re.match(r'^\s*([0-9a-f]+):\t([0-9a-f]{8})\s+(.*)$', l)
        if not (m and cur): continue
        ins = re.sub(r'\t// .*$', '', m.group(3)).strip()
        tgt = None
        mm = re.search(r'([0-9a-f]+) <([^>+]+)(\+0x([0-9a-f]+))?>', ins)
        if mm:
            tgt = (mm.group(2), int(mm.group(4), 16) if mm.group(4) else 0)
            ins = ins[:mm.start()] + 'T'
        F[cur].append((re.sub(r'#-?(0x)?[0-9a-f]+', '#', ins), tgt))
    return F
def compare(a, b, f):
    if f not in a or f not in b:
        return None, 'ABSENT from the %s ELF' % ('base' if f not in a else 'candidate')
    x = [i[0] for i in a[f]]; y = [i[0] for i in b[f]]
    if x != y:
        sm = difflib.SequenceMatcher(None, x, y, autojunk=False)
        ch = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != 'equal')
        return False, '%d -> %d instructions, %d in changed regions' % (len(x), len(y), ch)
    internal = sum(1 for i, j in zip(a[f], b[f]) if (i[1] and i[1][0] == f) or (j[1] and j[1][0] == f))
    moved = sum(1 for i, j in zip(a[f], b[f]) if ((i[1] and i[1][0] == f) or (j[1] and j[1][0] == f)) and i[1] != j[1])
    if moved:
        return False, '%d instructions, the same masked sequence but %d of %d internal branches go elsewhere' % (len(x), moved, internal)
    return True, '%d instructions, the same masked sequence, all %d internal branch targets equal' % (len(x), internal)
def main(da, db):
    a = load(da); b = load(db); rc = 0
    for crit, fns in (('SC1', SC1), ('SC2', SC2)):
        for f in fns:
            ok, why = compare(a, b, f)
            print('  [%s] %s %s: %s' % ('PASS' if ok else 'FAIL', crit, f, ('SAME STRUCTURE; ' if ok else 'STRUCTURE DIFFERS; ' if ok is False else '') + why))
            if not ok: rc = 1
    for f in SC3:
        ok, why = compare(a, b, f)
        print('  [info] SC3 %s: %s%s' % (f, 'same structure; ' if ok else '', why))
    return rc
def selftest():
    def lst(fn, rows):
        return '\n%016x <%s>:\n' % (0x1000, fn) + ''.join('    %x:\t%08x \t%s\n' % (0x1000 + 4 * k, 0, r) for k, r in enumerate(rows))
    import tempfile, os
    base = ['ldr\tw0, [x1, #16]', 'add\tw0, w0, #0x1', 'cbz\tw0, 1010 <enter_one_cck.part.0+0x10>', 'bl\t2000 <aud_x>', 'ret']
    cases = [
        ('equal but immediates, offsets and external targets', ['ldr\tw0, [x1, #24]', 'add\tw0, w0, #0x2', 'cbz\tw0, 1010 <enter_one_cck.part.0+0x10>', 'bl\t3000 <aud_y>', 'ret'], True),
        ('one instruction inserted', base[:2] + ['nop'] + base[2:], False),
        ('one register changed', ['ldr\tw2, [x1, #16]'] + base[1:], False),
        ('an internal branch retargeted', base[:2] + ['cbz\tw0, 100c <enter_one_cck.part.0+0xc>'] + base[3:], False),
        ('the function absent', None, None),
    ]
    rc = 0
    d = tempfile.mkdtemp(dir=os.environ.get('SELFDIR'))
    for name, rows, want in cases:
        pa = os.path.join(d, 'a'); pb = os.path.join(d, 'b')
        open(pa, 'w').write(lst('enter_one_cck.part.0', base))
        open(pb, 'w').write(lst('enter_one_cck.part.0', rows) if rows is not None else lst('other', base))
        got, why = compare(load(pa), load(pb), 'enter_one_cck.part.0')
        good = (got is want) if want is not None else (got is None)
        print('  [%s] selftest: %s -> %s (%s)' % ('PASS' if good else 'FAIL', name, {True: 'SAME', False: 'DIFFERS', None: 'ABSENT'}[got], why))
        if not good: rc = 1
    return rc
if sys.argv[1] == '--selftest': sys.exit(selftest())
sys.exit(main(sys.argv[1], sys.argv[2]))
PY

if [ "${1:-}" = "--selftest" ]; then
    SELFDIR="${X}" python3 -I "${X}/cmp.py" --selftest; rc=$?
    [ "${rc}" = 0 ] && echo "check_cck_structure selftest: PASS" || echo "check_cck_structure selftest: FAIL"; exit "${rc}"
fi
IMG=""
if [ "${1:-}" = "--img" ]; then IMG="${2:?--img needs a path}"; shift 2; fi
BASE="${1:?usage: check_cck_structure.sh [--img <candidate.img>] <shipped-base.elf> <candidate.elf>}"; CAND="${2:?usage}"
[ -x "${OBJDUMP}" ] || { echo "[FAIL] the board objdump is required: ${OBJDUMP}"; exit 2; }
for e in "${BASE}" "${CAND}"; do [ -f "${e}" ] || { echo "[FAIL] no such ELF: ${e}"; exit 2; }; done
echo "=== R0563 check_cck_structure: base $(sha256sum "${BASE}" | cut -c1-16)... ${BASE}"
echo "                                candidate $(sha256sum "${CAND}" | cut -c1-16)... ${CAND}"
fail=0
if [ -n "${IMG}" ]; then
    "${OBJCOPY}" -O binary "${CAND}" "${X}/cand.bin" || { echo "  [FAIL] SC0 objcopy failed"; exit 2; }
    if cmp -s "${X}/cand.bin" "${IMG}"; then echo "  [PASS] SC0 the candidate image ($(sha256sum "${IMG}" | cut -c1-16)...) is the candidate ELF's objcopy -O binary, byte for byte"
    else echo "  [FAIL] SC0 the candidate image is not the candidate ELF's bytes: the verdict below would not be about the delivered image"; fail=1; fi
fi
"${OBJDUMP}" -d "${BASE}" > "${X}/base.dis" && "${OBJDUMP}" -d "${CAND}" > "${X}/cand.dis" || { echo "  [FAIL] objdump failed"; exit 2; }
python3 -I "${X}/cmp.py" "${X}/base.dis" "${X}/cand.dis" || fail=1
[ "${fail}" = 0 ] && echo "check_cck_structure: PASS" || echo "check_cck_structure: FAIL"
exit "${fail}"
