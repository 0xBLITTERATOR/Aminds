#!/usr/bin/env python3
"""R0532 A2 Gate 3: THE TIER CHECK (r3 section 2.3, R-ROW-ALIGN). Per image, the instructions the SHIPPED memcpy code executes for
the four copies of one line, and the gate on them. Written at Gate 3 from the prototype `analyse.py` (docs/a2_prototypes/).

usage: tier_check.py [--measure] <elf> <tree> [first_period] [periods]
  default   GATE mode (the candidate K): exit 0 only if every check below holds.
  --measure print the same figures and apply NO threshold (the control C, which is unaligned by design, and any image one only wants
            the figures of); the coverage and call-site checks still apply.
Exit codes: 0 pass; 1 a threshold or alignment requirement failed; 3 the call sites are not three (am_denise_replay) and one
(am_bus_deliver_rows) - an inlined or reshaped copy; this check does not count that (r3 2.3 asked for a region count in that case;
no image of the sitting is inline, so it is NOT written: it fails loudly instead, see the Gate 3 notes); 4 a coverage check failed
(a destination byte not written exactly once, or a source byte never read); 5 the interpreter (a64.py) raised: an instruction form it
does not implement (C5: never silent).
Gate requirements (r3 2.3): Denise's three copies' destination AND source are 0 mod 16 in every one of the four ring/buffer parities;
instruction counts at most 600 (colour) / 320 (code) / 320 (spr) for Denise's copies and at most 1,000 for the log's window copy
(measured on the prototype 486 / 258 / 258 and 881; the 8-byte tier is about 1,150 / 590 / 590, the 4-byte tier 1,629 for the log).
Original text of the prototype follows.

(prototype usage: analyse.py <elf> <tree> [first_period] [periods])
  <elf>   the linked aminds_rpi4_boot.elf of an image;  <tree>  the source tree it was built from (for the layout probe).

What it does (all of it reads the image, nothing is assumed about which memcpy clone a call site uses):
  1. objdump -d / nm -S of the ELF with the board's toolchain;
  2. the layout (offsetof/sizeof) from the host compiler against <tree>/include (aarch64 host, same AAPCS64 layout), and the
     real addresses of g_machine / g_pres_log from nm;
  3. the call sites: the `bl` targets inside am_denise_replay* (three, in source order: colour 1824 B, code 912 B, spr 912 B) and
     inside am_bus_deliver_rows* (one: the window, `periods` * 2 B). A call site that is not exactly that - a different count,
     or no `bl` to a memcpy symbol (an inlined copy) - is reported and the script EXITS 3: the tier check this is the prototype of
     must fail loudly, never count something else;
  4. each target (memcpy.isra.0, or a memcpy.constprop.N.isra.0 clone whose size argument LTO fixed) is executed by a64.py on
     the real (dest, src[, n]) for all four (ring slot, buffer) parities; the destination bytes must be written exactly once and the
     source bytes read (a clone fixed on the wrong size fails this coverage check, loudly); an instruction form a64.py does not
     implement raises (C5).
Prints the per-copy counts and the mean per line (the four parities)."""
import sys, os, re, subprocess, itertools, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import a64

TC = os.environ.get('RPI4_TOOLCHAIN_BIN', '/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin')
args = [a for a in sys.argv[1:] if a != '--measure']
MEASURE = '--measure' in sys.argv[1:]
elf, tree = args[0], args[1]
first = int(args[2]) if len(args) > 2 else 258
pers = int(args[3]) if len(args) > 3 else 640

def sh(cmd):
    return subprocess.check_output(cmd, text=True)

dis_txt = sh([TC + '/aarch64-none-elf-objdump', '-d', elf])
nm = {}
for l in sh([TC + '/aarch64-none-elf-nm', '-S', elf]).splitlines():
    p = l.split()
    if len(p) == 4:
        nm[p[3]] = int(p[0], 16)
dis = tempfile.NamedTemporaryFile('w', suffix='.dis', delete=False); dis.write(dis_txt); dis.close()

# --- the layout
probe = r'''#include <stdio.h>
#include <stddef.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
int main(void){
 printf("den_off=%zu\nden_line=%zu\nden_code=%zu\nden_spr=%zu\nring=%zu\nring_stride=%zu\nrow_colour=%zu\nrow_code=%zu\nrow_spr=%zu\npres_stride=%zu\npres_colour=%zu\n",
  offsetof(am_machine_t,denise),offsetof(am_denise_t,den_line),offsetof(am_denise_t,den_code),offsetof(am_denise_t,den_spr),offsetof(am_denise_t,ring),sizeof(am_den_row_t),
  offsetof(am_den_row_t,colour),offsetof(am_den_row_t,code),offsetof(am_den_row_t,spr),sizeof(am_pres_row_t),offsetof(am_pres_row_t,colour));
 return 0;}
'''
with tempfile.TemporaryDirectory() as td:
    open(td + '/lay.c', 'w').write(probe)
    subprocess.check_call(['gcc', '-std=gnu11', '-I' + tree + '/include', td + '/lay.c', '-o', td + '/lay'])
    lay = {k: int(v) for k, v in (l.split('=') for l in sh([td + '/lay']).split())}

gm = nm['g_machine.lto_priv.0'] if 'g_machine.lto_priv.0' in nm else nm['g_machine']
gl = nm['g_pres_log']

# --- the call sites
funcs = {}
cur = None
for ln in dis_txt.splitlines():
    m = re.match(r'^[0-9a-f]+ <(.+)>:$', ln)
    if m:
        cur = m.group(1); funcs[cur] = []
    elif cur:
        funcs[cur].append(ln)
def calls(prefix):
    out = []
    for f, lines in funcs.items():
        if f == prefix or f.startswith(prefix + '.'):
            for ln in lines:
                m = re.search(r'\bbl\s+[0-9a-f]+ <(memcpy[^>]*)>', ln)
                if m:
                    out.append((f, m.group(1)))
    return out
den_calls = calls('am_denise_replay')
log_calls = calls('am_bus_deliver_rows')
if len(den_calls) != 3 or len(log_calls) != 1:
    print('CALL SITES NOT AS EXPECTED: am_denise_replay %s, am_bus_deliver_rows %s (inlined, or reshaped): the tier check cannot count this image' % (den_calls, log_calls))
    sys.exit(3)

def cov(c, d, s, n):
    w = {}; r = {}; mis = 0
    for kind, a, sz in c.mem:
        if kind.startswith('str') or kind == 'stp':
            for b in range(a, a + sz): w[b] = w.get(b, 0) + 1
        else:
            for b in range(a, a + sz): r[b] = r.get(b, 0) + 1
        nat = sz if kind not in ('ldp', 'stp') else sz // 2
        if a % nat: mis += 1
    ok = all(w.get(b, 0) == 1 for b in range(d, d + n)) and len(w) == n and all(r.get(b, 0) >= 1 for b in range(s, s + n)) and len(r) == n
    return ok, mis

cache = {}
def one(sym, d, s, n):
    if sym not in cache:
        ins = a64.load(dis.name, sym)
        if not ins: raise SystemExit('symbol %s not found' % sym)
        cache[sym] = (ins, min(ins))
    ins, start = cache[sym]
    args = [d, s] if 'constprop' in sym else [d, s, n]   # a constprop clone has had its size argument fixed by LTO; coverage proves which n
    try:
        c = a64.run(ins, start, args)
    except (ValueError, KeyError, RuntimeError, IndexError, AssertionError) as e:
        print('INTERPRETER REFUSED (an instruction form a64.py does not implement, or a malformed run): %s: %s' % (sym, e))
        sys.exit(5)
    ok, mis = cov(c, d, s, n)
    return c.count, ok, mis

dl = gm + lay['den_off']
print('image %s: g_machine=%#x (mod16 %d) g_pres_log=%#x (mod16 %d); log copy periods [%d,%d) = %d bytes' % (os.path.basename(os.path.dirname(elf)), gm, gm % 16, gl, gl % 16, first, first + pers, pers * 2))
print('  sizes: am_den_row_t %d  am_pres_row_t %d  den_line@%d den_code@%d den_spr@%d ring@%d' % (lay['ring_stride'], lay['pres_stride'], lay['den_line'], lay['den_code'], lay['den_spr'], lay['ring']))
ok_all = True
tot = {}
maxc = {}          # name -> worst instruction count over the four parities
align_bad = []     # Denise copies whose destination or source is not 0 mod 16
CAP = {'den_line->colour': 600, 'den_code->code': 320, 'den_spr->spr': 320, 'log': 1000}
specs = (('den_line->colour', 'den_line', 'row_colour', 1824, den_calls[0][1]), ('den_code->code', 'den_code', 'row_code', 912, den_calls[1][1]), ('den_spr->spr', 'den_spr', 'row_spr', 912, den_calls[2][1]))
for name, srcoff, rowoff, n, sym in specs:
    cnts = []
    for k, cu in itertools.product((0, 1), (0, 1)):
        d = dl + lay['ring'] + k * lay['ring_stride'] + lay[rowoff]
        s = dl + lay[srcoff] + cu * n
        cnt, ok, mis = one(sym, d, s, n)
        ok_all &= ok
        cnts.append(cnt)
        if d % 16 or s % 16:
            align_bad.append('%s ring%d buf%d dest%%16=%d src%%16=%d' % (name, k, cu, d % 16, s % 16))
        print('  %-17s via %-26s ring%d buf%d dest%%16=%2d src%%16=%2d n=%4d instr=%6d (%.3f/B) coverage %s misaligned-natural=%d' % (name, sym, k, cu, d % 16, s % 16, n, cnt, cnt / n, 'ok' if ok else 'FAIL', mis))
    tot[name] = sum(cnts) / len(cnts)
    maxc[name] = max(cnts)
cnts = []
for k, j in itertools.product((0, 1), (0, 1)):
    d = gl + k * lay['pres_stride'] + lay['pres_colour'] + 2 * first
    s = dl + lay['ring'] + j * lay['ring_stride'] + lay['row_colour'] + 2 * first
    n = pers * 2
    cnt, ok, mis = one(log_calls[0][1], d, s, n)
    ok_all &= ok
    cnts.append(cnt)
    print('  %-17s via %-26s slot%d ring%d dest%%16=%2d src%%16=%2d n=%4d instr=%6d (%.3f/B) coverage %s misaligned-natural=%d' % ('log window', log_calls[0][1], k, j, d % 16, s % 16, n, cnt, cnt / n, 'ok' if ok else 'FAIL', mis))
tot['log'] = sum(cnts) / len(cnts)
maxc['log'] = max(cnts)
den = tot['den_line->colour'] + tot['den_code->code'] + tot['den_spr->spr']
print('  MEAN per line (4 parity combos each): Denise 3 copies %.0f + log %.0f = %.0f instructions (memcpy bodies; call, argument set-up and ret not included: ~+10 per call)' % (den, tot['log'], den + tot['log']))
print('  COVERAGE %s' % ('ok on every run' if ok_all else 'FAILED'))
print('  WORST CASE over the four parities: ' + ', '.join('%s %d' % (k, v) for k, v in maxc.items()))
if not ok_all:
    print('TIER CHECK FAIL (coverage): a destination byte was not written exactly once, or a source byte was not read')
    sys.exit(4)
if MEASURE:
    print('TIER CHECK --measure: figures only, no threshold applied (alignment misses: %d)' % len(align_bad))
    sys.exit(0)
bad = []
for a in align_bad:
    bad.append('not 16-byte aligned: ' + a)
for k, cap in CAP.items():
    if maxc[k] > cap:
        bad.append('%s executes %d instructions, more than the cap %d' % (k, maxc[k], cap))
if bad:
    for b in bad:
        print('TIER CHECK FAIL: ' + b)
    sys.exit(1)
print('TIER CHECK PASS: Denise destinations and sources 0 mod 16 in all 12 runs; worst case %s within the caps %s' % (maxc, CAP))
sys.exit(0)
