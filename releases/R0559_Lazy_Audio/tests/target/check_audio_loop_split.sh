#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
#
# check_audio_loop_split.sh - R0559's rework F1 (2026-11-15; ADR-0041 Amendment A1, RATIFIED 2026-11-15, "R0559 A1: ratifico; ordine audio;
# Q1 a; Q2 a; Oracolo no; Q3 b"; the fix inside R0559 by his "Q1 a"): THE BOARD COMPILER MUST NOT SPLIT THE AUDIO ENGINE'S LOOPS.
#
# Why this exists. The board visits of 2026-11-15 read Spooky Town's t = 10 window late on every R0559 image (-28 to -37 ms) and on time on
# R0557's (-1.35 ms). The research on branch research-t10b (d610df52, docs/research/t10_spooky_b/findings.md, codegen.txt) found that GCC's
# loop splitting (-fsplit-loops, on at -O3) split aud_tick's channel loop at `channel == 3`, the split point being aud_attach's guard
# `if (channel >= 3u)` inlined through aud_arc -> aud_pbufld1/2: two copies of the arc path (aud_arc 145 -> 288 instructions in
# enter_one_cck.part.0), both run every colour clock at period 1. F1 re-spells the guard as `if (((0x7u >> channel) & 1u) == 0u)`, the same
# truth value, and the split is gone; a research boot of F1 read t = 10 at -1,810 us with rule L holding over 75 windows. F1 therefore rests
# on a COMPILER HEURISTIC, and nothing behavioural can see it (the guest, the Oracle, the per-line hash and the bus trace are identical with
# and without the split). This check is the one instrument that can.
#
# What it reads: GCC's OWN DECISION RECORD (-fdump-tree-lsplit-details), from the LTO link that produces the image - not from a proxy compile.
# With -flto the loop passes run at link time, in the ltrans units; adding -fdump-tree-lsplit-details to the link writes each unit's record
# (<elf>.ltransN.ltrans.*.lsplit) and changes no code: LS1 proves that on every run by building the same configuration again without the flag
# and comparing kernel8.img byte for byte. Every performed split is a line "<file>:<line>:<col>: optimized: loop split...", located at the
# SPLIT POINT's source line (for an inlined condition, the inlined function's line).
#
#   LS0 the guard's domain (F1's equivalence, structurally): aud_attach is called exactly twice, from aud_pbufld1 and aud_pbufld2, each passing
#       its own `channel`; aud_pbufld1 is called twice from aud_arc and once from aud_dat_write_event (the three sites of
#       its comment), aud_pbufld2 once from aud_arc,
#       each with `channel`; aud_arc is called once, from aud_tick, inside `for (channel = 0u; channel < 4u; channel++)`, and aud_tick assigns
#       `channel` nowhere else; aud_dat_write_event is called once, from am_chipset_custom_write's AUDx case, whose `channel` is
#       `index / 6u` with `index = reg - AM_CHIPSET_CUSTOM_AUD0LCH` under exactly the 24 labels AUD0LCH..AUD3DAT (88..111 in am_chipset.h), so
#       0..3. And the two predicates agree on every channel 0..31 (the shift's defined domain), not only 0..3.
#   LS1 for each configuration (F: the shipped configuration on Spooky Town, as build_r0559_images.sh builds it; S1: R0558's K all-P + probe),
#       the image built with the dump flag on the link is byte-identical to the image built without it (the record is the shipped compile's).
#   LS2 the record was read: at least one ltrans lsplit file, and the witness split - blt_line_pixel's loop, present on the unchanged machine
#       too (codegen.txt: base :7084, the stack :7282) - is found and located inside blt_line_pixel (a check that could not see a split would
#       pass vacuously; the witness makes that a failure).
#   LS3 THE GUARD: no performed split in src/machine/am_chipset.c is located inside an audio function (aud_*, am_chipset_aud_percnt): that
#       covers aud_tick's channel loop and its horizon pass, and every function inlined into them, aud_attach first.
#   LS4 the closed world: every performed split in src/machine/am_chipset.c is inside a function of the allowed list below, each with its
#       reason; a new split anywhere in the chipset fails here until it is classified.
#
# --selftest: (1) the reader on synthetic records (a split at aud_attach's guard, inside aud_tick and inside aud_lazy_pay: LS3; inside another
# chipset function: LS4; inside blt_line_pixel and in another file: allowed); (2) the mutant M-F1, the old guard back
# (`if (channel >= 3u) {`) in a scratch copy of the tree, configuration F only: the check must FAIL at LS3 naming aud_attach. The pattern
# must occur exactly once (exit 3 otherwise: a vacuous mutant).
#
# Environment: LS_ROOT (the tree to check; default this repository), LS_CONFIGS ("F S1", default both), LS_TMP (scratch parent; default
# TMPDIR), LS_J (build jobs, default 3), AMINDS_KICKSTART_ROM (read in place), RPI4_TOOLCHAIN_BIN. Without the ROM or the board compiler
# the check FAILS (exit 2), as check_cores_default.sh does: it is never skipped silently.
# Usage: bash check_audio_loop_split.sh [--selftest]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${LS_ROOT:-${HERE}/../../../..}" && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCB}:${PATH}"
CONFIGS="${LS_CONFIGS:-F S1}"
SRC="${ROOT}/src/machine/am_chipset.c"
X="$(mktemp -d "${LS_TMP:-${TMPDIR:-/tmp}}/r0559_lsplit.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
case "${X}" in "${ROOT}"/*) echo "[FAIL] the scratch directory must be outside the tree"; exit 2;; esac

# The reader: python, shared by the check and the selftest. reader.py <am_chipset.c> <record-file>... prints one line per performed split
# located in am_chipset.c, classified, and the rule lines; exit 0 iff LS2's witness, LS3 and LS4 hold.
cat > "${X}/reader.py" <<'PY'
import sys, re
src, files = sys.argv[1], sys.argv[2:]
AUDIO = lambda f: f.startswith('aud_') or f == 'am_chipset_aud_percnt'
ALLOWED = {
    # name: reason
    'blt_line_pixel': 'the blitter line mode\'s two-step loop `for (i = 0; i < 2; i++)` split at `i == 0`; present on the unchanged '
                      'machine (R0557: am_chipset.c:7084) and on every R0559 image (:7282), research-t10b codegen.txt; not per colour clock',
}
WITNESS = 'blt_line_pixel'
def functions(path):
    L = open(path, encoding='utf-8').read().split('\n'); out = []; i = 0
    d = re.compile(r'^(?:static\s+)?(?:inline\s+)?(?:const\s+)?(?:struct\s+|unsigned\s+|enum\s+)?[A-Za-z_]\w*[\s\*]+\**([A-Za-z_]\w*)\s*\(')
    while i < len(L):
        m = d.match(L[i])
        if not m: i += 1; continue
        j = i
        while j < len(L) and not (L[j].rstrip().endswith(';') or L[j].rstrip().endswith('{') or L[j].strip() == '{'):
            j += 1
        if j >= len(L) or L[j].rstrip().endswith(';'): i = j + 1; continue
        k = j + 1
        while k < len(L) and not re.match(r'^}\s*$', L[k]): k += 1
        out.append((m.group(1), i + 1, k + 1)); i = k + 1
    return out
F = functions(src)
names = [n for n, _, _ in F]
for need in ('aud_attach', 'aud_tick', 'aud_arc', 'aud_lazy_pay', 'blt_line_pixel'):
    if names.count(need) != 1:
        print('  [FAIL] LS-parse: function %s found %d times in %s (the reader cannot place lines)' % (need, names.count(need), src)); sys.exit(1)
def fn_of(n):
    for name, a, b in F:
        if a <= n <= b: return name
    return None
rec = re.compile(r'^(\S+?):(\d+):(\d+): optimized: (loop split.*)$')
rows = []
for p in files:
    for line in open(p, encoding='utf-8', errors='replace'):
        m = rec.match(line.rstrip('\n'))
        if m and (m.group(1) == 'src/machine/am_chipset.c' or m.group(1).endswith('/src/machine/am_chipset.c')):
            rows.append((int(m.group(2)), int(m.group(3)), m.group(4), p.rsplit('/', 1)[-1]))
seen = set(); bad3 = []; bad4 = []; wit = 0
for ln, col, msg, p in sorted(set(rows)):
    f = fn_of(ln)
    if AUDIO(f or ''): cls = 'AUDIO - forbidden (LS3)'; bad3.append((ln, f))
    elif f in ALLOWED: cls = 'allowed: ' + ALLOWED[f]
    else: cls = 'UNCLASSIFIED (LS4)'; bad4.append((ln, f))
    if f == WITNESS: wit += 1
    print('    split am_chipset.c:%d:%d in %s [%s] (%s): %s' % (ln, col, f, msg, p, cls))
ok = True
if wit == 0: print('  [FAIL] LS2: the witness split (%s) is not in the record: the record may not have been read' % WITNESS); ok = False
else: print('  [PASS] LS2: the record was read (%d am_chipset.c split record(s); the witness %s present)' % (len(set(rows)), WITNESS))
if bad3: print('  [FAIL] LS3: a performed loop split inside an audio function: %s' % ', '.join('%s (line %d)' % (f, l) for l, f in bad3)); ok = False
else: print('  [PASS] LS3: no performed loop split inside an audio function (aud_*, am_chipset_aud_percnt)')
if bad4: print('  [FAIL] LS4: a performed loop split in an unclassified chipset function: %s' % ', '.join('%s (line %d)' % (f, l) for l, f in bad4)); ok = False
else: print('  [PASS] LS4: every performed loop split in am_chipset.c is in an allowed function (%s)' % ', '.join(sorted(ALLOWED)))
sys.exit(0 if ok else 1)
PY

# LS0, the guard's domain. ls0.py <am_chipset.c> <am_chipset.h>
cat > "${X}/ls0.py" <<'PY'
import sys, re
src, hdr = sys.argv[1], sys.argv[2]
T = open(src, encoding='utf-8').read(); L = T.split('\n')
H = open(hdr, encoding='utf-8').read()
bad = []
def strip(s):   # comments and strings out, newlines kept
    s = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), s, flags=re.S)
    s = re.sub(r'//[^\n]*', '', s)
    return re.sub(r'"(?:\\.|[^"\\])*"', '""', s)
S = strip(T).split('\n')
fdef = re.compile(r'^(?:static\s+)?(?:inline\s+)?(?:const\s+)?(?:struct\s+|unsigned\s+|enum\s+)?[A-Za-z_]\w*[\s\*]+\**([A-Za-z_]\w*)\s*\(')
spans = []; i = 0
while i < len(S):
    m = fdef.match(S[i])
    if not m: i += 1; continue
    j = i
    while j < len(S) and not (S[j].rstrip().endswith(';') or S[j].rstrip().endswith('{') or S[j].strip() == '{'): j += 1
    if j >= len(S) or S[j].rstrip().endswith(';'): i = j + 1; continue
    k = j + 1
    while k < len(S) and not re.match(r'^}\s*$', S[k]): k += 1
    spans.append((m.group(1), i, k)); i = k + 1
def owner(n):
    for name, a, b in spans:
        if a <= n <= b: return name
    return None
def calls(fn):
    out = []
    for n, s in enumerate(S):
        for m in re.finditer(r'\b%s\s*\(([^;]*)\)\s*;' % fn, s):
            if fdef.match(s): continue
            out.append((n + 1, owner(n), m.group(1).replace(' ', '')))
    return out
EXP = {
    'aud_attach':          [('aud_pbufld1', 'chipset,channel,0'), ('aud_pbufld2', 'chipset,channel,1')],
    'aud_pbufld1':         [('aud_dat_write_event', 'chipset,channel'), ('aud_arc', 'chipset,channel'), ('aud_arc', 'chipset,channel')],
    'aud_pbufld2':         [('aud_arc', 'chipset,channel')],
    'aud_arc':             [('aud_tick', 'chipset,channel,changed')],
    'aud_dat_write_event': [('am_chipset_custom_write', 'chipset,channel')],
}
for fn, exp in EXP.items():
    got = calls(fn)
    print('    callers of %s: %s' % (fn, '; '.join('line %d in %s (%s)' % c for c in got)))
    if sorted((o, a) for _, o, a in got) != sorted(exp):
        bad.append('%s: callers %s, expected %s' % (fn, [(o, a) for _, o, a in got], exp))
    for _, o, _a in got:   # every caller receives `channel` as its own parameter (no arithmetic on the way)
        sig = next((S[a] for name, a, b in spans if name == o), '')
        if o in ('aud_pbufld1', 'aud_pbufld2', 'aud_arc', 'aud_dat_write_event') and 'unsigned channel' not in sig:
            bad.append('%s: its caller %s does not take `unsigned channel` as a parameter' % (fn, o))
# aud_tick: channel assigned only by the two loop headers, each bounded by < 4u; the call to aud_arc inside the first
a, b = next((x, y) for name, x, y in spans if name == 'aud_tick')
body = S[a:b + 1]
heads = [s for s in body if re.search(r'\bfor\s*\(\s*channel\s*=', s)]
assigns = [s for s in body if re.search(r'\bchannel\s*(=[^=]|\+\+|--|\+=|-=)', s) or re.search(r'(\+\+|--)\s*channel\b', s)]
if len(heads) != 2 or any('for (channel = 0u; channel < 4u; channel++)' not in h for h in heads) or len(assigns) != len(heads):
    bad.append('aud_tick: channel must be assigned only by two loop headers `for (channel = 0u; channel < 4u; channel++)` (heads %d, assignments %d)' % (len(heads), len(assigns)))
for name in ('aud_pbufld1', 'aud_pbufld2', 'aud_arc', 'aud_dat_write_event', 'aud_attach'):
    x, y = next((p, q) for nm, p, q in spans if nm == name)
    sig_end = x
    while '{' not in S[sig_end]: sig_end += 1
    for s in S[sig_end + 1:y + 1]:
        if re.search(r'\bchannel\s*(=[^=]|\+\+|--|\+=|-=)', s) or re.search(r'(\+\+|--)\s*channel\b', s):
            bad.append('%s assigns its parameter channel: %s' % (name, s.strip()))
# the AUDx case: 24 labels, index = reg - AUD0LCH, channel = index / 6u
m = re.search(r'((?:\s*case AM_CHIPSET_CUSTOM_AUD\w+:)+)\s*\{\s*unsigned index = \(unsigned\)reg - \(unsigned\)AM_CHIPSET_CUSTOM_AUD0LCH;\s*unsigned channel = index / 6u;', '\n'.join(S))
labels = re.findall(r'AM_CHIPSET_CUSTOM_(AUD[0-3](?:LCH|LCL|LEN|PER|VOL|DAT))', m.group(1)) if m else []
vals = {}
for nm in labels:
    mm = re.search(r'\bAM_CHIPSET_CUSTOM_%s\s*=\s*(\d+)' % nm, H)
    vals[nm] = int(mm.group(1)) if mm else None
base = vals.get('AUD0LCH')
if not m or len(set(labels)) != 24 or len(labels) != 24 or base is None or sorted(v - base for v in vals.values() if v is not None) != list(range(24)):
    bad.append('the AUDx case: expected the 24 labels AUD0LCH..AUD3DAT with contiguous values, index = reg - AUD0LCH, channel = index / 6u (labels %d)' % len(labels))
else:
    print('    the AUDx case: 24 labels, values %d..%d, channel = (reg - %d) / 6u in 0..%d' % (base, base + 23, base, 23 // 6))
# the truth tables agree on the shift's whole defined domain
diff = [c for c in range(32) if (c >= 3) != (((0x7 >> c) & 1) == 0)]
print('    the predicates `channel >= 3u` and `((0x7u >> channel) & 1u) == 0u` on channel 0..31: %s' % ('equal on all 32' if not diff else 'differ at %s' % diff))
if diff: bad.append('the predicates differ at %s' % diff)
for x in bad: print('  [FAIL] LS0: ' + x)
if not bad: print('  [PASS] LS0: aud_attach\'s channel is 0..3 at every call (callers shown above), and the two predicates agree on 0..31')
sys.exit(1 if bad else 0)
PY

if [ "${1:-}" = --selftest ]; then
    echo "=== R0559 check_audio_loop_split.sh --selftest: the reader on synthetic records, then the mutant M-F1 (the old guard back) ==="
    SF=0
    GUARD="$(awk '/^static void aud_attach\(/{f=1} f && /if \(/{print NR; exit}' "${SRC}")"
    TICK="$(awk '/^static void aud_tick\(/{f=1} f && /for \(channel = 0u; channel < 4u; channel\+\+\)/{print NR; exit}' "${SRC}")"
    PAY="$(awk '/^static void aud_lazy_pay\(.*\)$/{print NR + 3; exit}' "${SRC}")"   # the definition, not the prototype (a ';' ends that)
    BLT="$(awk '/^static void blt_line_pixel\(/{f=1} f && /for \(i = 0; i < 2; i\+\+\)/{print NR; exit}' "${SRC}")"
    OTHER="$(awk '/^am_status_t am_chipset_reset\(/{print NR + 2; exit}' "${SRC}")"
    for v in GUARD TICK PAY BLT OTHER; do [ -n "${!v}" ] || { echo "  [FAIL] selftest: cannot locate ${v} in ${SRC}"; exit 1; }; done
    case_() {   # case_ <name> <expect 0|1> <expect-rule-or-empty> <record lines...>
        local nm="$1" ex="$2" rl="$3" rc; shift 3
        printf '%s\n' "$@" > "${X}/syn.lsplit"
        python3 -I -B "${X}/reader.py" "${SRC}" "${X}/syn.lsplit" > "${X}/syn.out" 2>&1; rc=$?
        if [ "${rc}" -eq "${ex}" ] && { [ -z "${rl}" ] || grep -q "\[FAIL\] ${rl}" "${X}/syn.out"; }; then echo "  [PASS] selftest ${nm}: exit ${rc}${rl:+, ${rl} fails}"
        else echo "  [FAIL] selftest ${nm}: exit ${rc}, expected ${ex}${rl:+ with ${rl}}"; sed 's/^/      /' "${X}/syn.out"; SF=1; fi
    }
    W="/x/src/machine/am_chipset.c:${BLT}:12: optimized: loop split"
    case_ "S0 witness alone"              0 ""    "${W}"
    case_ "S1 no record at all"           1 LS2   "nothing here"
    case_ "S2 split at aud_attach's guard" 1 LS3  "${W}" "/x/src/machine/am_chipset.c:${GUARD}:8: optimized: loop split"
    case_ "S3 split inside aud_tick"      1 LS3   "${W}" "/x/src/machine/am_chipset.c:${TICK}:5: optimized: loop split on semi-invariant condition at false branch"
    case_ "S4 split inside aud_lazy_pay"  1 LS3   "${W}" "/x/src/machine/am_chipset.c:${PAY}:5: optimized: loop split"
    case_ "S5 split in another chipset function" 1 LS4 "${W}" "/x/src/machine/am_chipset.c:${OTHER}:5: optimized: loop split"
    case_ "S6 split in another file"      0 ""    "${W}" "/x/src/machine/am_denise.c:${GUARD}:8: optimized: loop split"
    case_ "S7 found but not performed"    0 ""    "${W}" "Found potential split point: if (channel_371 == 3)"
    # LS0's mutants: a caller that changes the channel on the way, and aud_tick's loop bound widened (ls0.py alone, on edited copies)
    ls0m() {   # ls0m <name> <python-literal old> <python-literal new>
        local nm="$1" rc
        cp "${SRC}" "${X}/ls0m.c"
        python3 -I -B - "${X}/ls0m.c" "$2" "$3" <<'PY' || { echo "  [FAIL] selftest ${nm}: MUTANT PATTERN ABSENT or not unique: a vacuous mutant"; exit 3; }
import sys
p, a, b = sys.argv[1:4]; t = open(p, encoding='utf-8').read()
if t.count(a) != 1: sys.exit(1)
open(p, 'w', encoding='utf-8').write(t.replace(a, b))
PY
        python3 -I -B "${X}/ls0.py" "${X}/ls0m.c" "${ROOT}/include/aminds/am_chipset.h" > "${X}/ls0m.out" 2>&1; rc=$?
        if [ "${rc}" -eq 1 ] && grep -q '\[FAIL\] LS0' "${X}/ls0m.out"; then echo "  [PASS] selftest ${nm}: KILLED ($(grep -m1 '\[FAIL\] LS0' "${X}/ls0m.out" | sed 's/^ *//' | cut -c1-140))"
        else echo "  [FAIL] selftest ${nm}: not killed (exit ${rc})"; sed 's/^/      /' "${X}/ls0m.out"; SF=1; fi
    }
    ls0m "L0a a caller passes channel + 1u" '    aud_attach(chipset, channel, 1);' '    aud_attach(chipset, channel + 1u, 1);'
    ls0m "L0b aud_tick's first loop to < 5u" '    aud_lazy_pay(chipset);          /* O1: the debt, now (A1 D4) */
    for (channel = 0u; channel < 4u; channel++) {' '    aud_lazy_pay(chipset);          /* O1: the debt, now (A1 D4) */
    for (channel = 0u; channel < 5u; channel++) {'
    ls0m "L0c a second aud_attach caller" '    aud_attach(chipset, channel, 1);' '    aud_attach(chipset, channel, 1);
    aud_attach(chipset, channel, 0);'
    # M-F1: the old guard back, in a scratch copy of the tree
    M="${X}/mut"; mkdir -p "${M}"
    ( cd "${ROOT}" && tar -c src include tools third_party ) | tar -x -C "${M}"
    n="$(grep -c '^    if (((0x7u >> channel) & 1u) == 0u) {$' "${M}/src/machine/am_chipset.c")"
    [ "${n}" = 1 ] || { echo "  [FAIL] selftest M-F1: MUTANT PATTERN ABSENT or not unique (${n} occurrences of F1's guard): a vacuous mutant"; exit 3; }
    python3 -I -B - "${M}/src/machine/am_chipset.c" <<'PY' || { echo "  [FAIL] selftest M-F1: the edit was not made"; exit 3; }
import sys
p = sys.argv[1]; t = open(p, encoding='utf-8').read()
a = '    if (((0x7u >> channel) & 1u) == 0u) {\n'
if t.count(a) == 1: t = t.replace(a, '    if (channel >= 3u) {\n'); open(p, 'w', encoding='utf-8').write(t)
sys.exit(0 if t.count('    if (channel >= 3u) {\n') == 1 and a not in t else 1)
PY
    LS_ROOT="${M}" LS_CONFIGS=F LS_TMP="${X}" bash "${HERE}/check_audio_loop_split.sh" > "${X}/mf1.out" 2>&1; rc=$?
    if [ "${rc}" -eq 1 ] && grep -q '\[FAIL\] LS3 F: .*aud_attach' "${X}/mf1.out" && grep -q '\[PASS\] LS1 F:' "${X}/mf1.out"; then
        echo "  [PASS] selftest M-F1 (the old guard back) KILLED: $(grep '\[FAIL\] LS3' "${X}/mf1.out" | sed 's/^ *//')"
    else echo "  [FAIL] selftest M-F1 (the old guard back) not killed (exit ${rc})"; sed 's/^/      /' "${X}/mf1.out"; SF=1; fi
    [ "${SF}" -eq 0 ] && echo "R0559 LOOP-SPLIT SELFTEST: PASS" || echo "R0559 LOOP-SPLIT SELFTEST: FAIL"
    exit "${SF}"
fi

echo "=== R0559 check_audio_loop_split.sh: the board compiler's loop-split record for the audio engine (rework F1), tree ${ROOT} ==="
command -v aarch64-none-elf-gcc >/dev/null || { echo "  [FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCB})"; exit 2; }
echo "    compiler: $(aarch64-none-elf-gcc --version | head -1)"
FAIL=0
python3 -I -B "${X}/ls0.py" "${SRC}" "${ROOT}/include/aminds/am_chipset.h" || FAIL=1
opts() {   # the configuration's options, exactly as build_r0559_images.sh types them
    case "$1" in
        F)  echo "-DAMINDS_IMAGE_NAME=r0559-bench-f -DAMINDS_KICKSTART_ROM=ON -DAMINDS_DISK_IMAGE=spooky_town_fixed.adf";;
        S1) echo "-DAMINDS_IMAGE_NAME=r0559-bench-s1 -DAMINDS_KICKSTART_ROM=ON -DAMINDS_DISK_IMAGE=spooky_town_fixed.adf -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_CORES_K_ALLP=ON -DAMINDS_CORES_K_PROBE=ON";;
        *)  return 1;;
    esac
}
build() {   # build <dir> <config> [extra cmake args]
    local d="$1" c="$2"; shift 2
    # shellcheck disable=SC2046
    cmake -B "${d}" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${ROOT}/tools/rpi4-baremetal.toolchain.cmake" $(opts "${c}") "$@" > "${d}.cfg.log" 2>&1 \
        && cmake --build "${d}" -j"${LS_J:-3}" > "${d}.build.log" 2>&1
}
for c in ${CONFIGS}; do
    opts "${c}" >/dev/null || { echo "  [FAIL] unknown configuration ${c}"; FAIL=1; continue; }
    D="${X}/d-${c}"; P="${X}/p-${c}"
    if ! build "${D}" "${c}" -DCMAKE_EXE_LINKER_FLAGS=-fdump-tree-lsplit-details; then echo "  [FAIL] ${c}: the build with the dump flag failed: $(grep -m1 -E 'error|Error' "${D}.build.log" "${D}.cfg.log")"; FAIL=1; continue; fi
    if ! build "${P}" "${c}"; then echo "  [FAIL] ${c}: the plain build failed: $(grep -m1 -E 'error|Error' "${P}.build.log" "${P}.cfg.log")"; FAIL=1; continue; fi
    if cmp -s "${D}/kernel8.img" "${P}/kernel8.img"; then echo "  [PASS] LS1 ${c}: the image with the dump flag is byte-identical to the plain image (kernel8.img $(sha256sum "${P}/kernel8.img" | cut -c1-16)...)"
    else echo "  [FAIL] LS1 ${c}: the dump flag changed the image ($(sha256sum "${D}/kernel8.img" | cut -c1-16) vs $(sha256sum "${P}/kernel8.img" | cut -c1-16)): the record is not the shipped compile's"; FAIL=1; fi
    mapfile -t R < <(find "${D}" -maxdepth 1 -name '*.ltrans*.lsplit' | sort)
    if [ "${#R[@]}" -eq 0 ]; then echo "  [FAIL] LS2 ${c}: no ltrans lsplit record in ${D}"; FAIL=1; continue; fi
    echo "    ${c}: ${#R[@]} ltrans record files"
    python3 -I -B "${X}/reader.py" "${SRC}" "${R[@]}" | sed "s/\] LS\([234]\):/] LS\1 ${c}:/" ; [ "${PIPESTATUS[0]}" -eq 0 ] || FAIL=1
done
[ "${FAIL}" -eq 0 ] && echo "R0559 LOOP-SPLIT CHECK: PASS (${CONFIGS})" || echo "R0559 LOOP-SPLIT CHECK: FAIL"
exit "${FAIL}"
