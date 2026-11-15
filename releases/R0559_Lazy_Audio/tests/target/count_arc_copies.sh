#!/usr/bin/env bash
#
# count_arc_copies.sh - R0559's rework F1 (2026-11-15): the one-time CONFIRMATION, on the board image itself, that the audio arc path has a
# single copy. It is evidence, not a gate (the gate is check_audio_loop_split.sh, which reads the compiler's own record and needs no
# threshold). Adapted from research-t10b's tools/research/t10b/{build_g.sh,linemap.py,attrib.py} (d610df52), whose table this extends:
# aud_arc in enter_one_cck.part.0 was 145 instructions on R0557, 288 on R0559, 285 on P1, 150 on F1 over the stack, 146 with
# -fno-split-loops.
# Method: the F image of <commit> (build_r0559_images.sh's F options) is built again from a git archive with -g added to compile and link;
# -g adds DWARF only, and the script FAILS unless that build's kernel8.img is byte-identical to <plain-kernel8.img> (the image being judged).
# Each instruction of the ELF is attributed to the innermost (inlined) source line of DWARF's decoded line table; the lines are mapped to the
# function of src/machine/am_chipset.c that contains them; the count is printed per containing symbol and audio function.
# Usage: bash count_arc_copies.sh <commit> <plain-kernel8.img> <out-dir>
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage}"; IMG="${2:?usage}"; mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCB}:${PATH}"
S="${OUT}/src"; B="${OUT}/build-g"
rm -rf "${S}" "${B}"; mkdir -p "${S}"
git -C "${REPO}" archive "${C}" | tar -x -C "${S}" || { echo "[FAIL] cannot archive ${C}"; exit 2; }
cmake -B "${B}" -S "${S}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${S}/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_IMAGE_NAME=r0559-bench-f \
    "-DAMINDS_KICKSTART_ROM=${ROM}" -DAMINDS_DISK_IMAGE=spooky_town_fixed.adf -DCMAKE_C_FLAGS=-g -DCMAKE_EXE_LINKER_FLAGS=-g > "${B}.cfg.log" 2>&1 \
    && cmake --build "${B}" -j"${R0559_J:-3}" > "${B}.build.log" 2>&1 || { echo "[FAIL] the -g build failed"; exit 2; }
if cmp -s "${B}/kernel8.img" "${IMG}"; then echo "[PASS] the -g build's kernel8.img is byte-identical to ${IMG} ($(sha256sum "${IMG}" | cut -c1-16)...)"
else echo "[FAIL] the -g build's kernel8.img ($(sha256sum "${B}/kernel8.img" | cut -c1-16)) differs from ${IMG} ($(sha256sum "${IMG}" | cut -c1-16)): nothing below would describe it"; exit 1; fi
ELF="${B}/aminds_rpi4_boot.elf"
aarch64-none-elf-objdump -d "${ELF}" > "${OUT}/elf.dis"
aarch64-none-elf-objdump --dwarf=decodedline "${ELF}" > "${OUT}/elf.lines"
python3 -I -B - "${OUT}/elf.dis" "${OUT}/elf.lines" "${S}/src/machine/am_chipset.c" <<'PY'
import sys, re, bisect, collections, os
dis, lines, src = sys.argv[1:4]
rows = []; cur = None
for l in open(lines, errors='replace'):
    m = re.match(r'^(\S+\.[ch]):?\s*$', l) or re.match(r'^CU: (\S+):$', l) or re.match(r'^(\S+):\s*\[\+\+\]$', l)
    if m: cur = os.path.basename(m.group(1)); continue
    m = re.match(r'^(\S+)\s+(\d+)\s+(0x[0-9a-f]+)', l)
    if m: rows.append((int(m.group(3), 16), os.path.basename(m.group(1)), int(m.group(2))))
rows.sort(); addrs = [r[0] for r in rows]
L = open(src, encoding='utf-8').read().split('\n'); spans = []; i = 0
d = re.compile(r'^(?:static\s+)?(?:inline\s+)?(?:const\s+)?(?:struct\s+|unsigned\s+|enum\s+)?[A-Za-z_]\w*[\s\*]+\**([A-Za-z_]\w*)\s*\(')
while i < len(L):
    m = d.match(L[i])
    if not m: i += 1; continue
    j = i
    while j < len(L) and not (L[j].rstrip().endswith(';') or L[j].rstrip().endswith('{') or L[j].strip() == '{'): j += 1
    if j >= len(L) or L[j].rstrip().endswith(';'): i = j + 1; continue
    k = j + 1
    while k < len(L) and not re.match(r'^}\s*$', L[k]): k += 1
    spans.append((i + 1, k + 1, m.group(1))); i = k + 1
starts = [a for a, _, _ in spans]
def fn_of(n):
    k = bisect.bisect_right(starts, n) - 1
    return spans[k][2] if k >= 0 and spans[k][0] <= n <= spans[k][1] else None
cnt = collections.Counter(); sym = None; size = {}
for l in open(dis):
    m = re.match(r'^([0-9a-f]+) <(.+)>:$', l)
    if m: sym = m.group(2); size.setdefault(sym, [int(m.group(1), 16), int(m.group(1), 16)]); continue
    m = re.match(r'^\s*([0-9a-f]+):\s', l)
    if not m or sym is None: continue
    a = int(m.group(1), 16); size[sym][1] = a + 4
    k = bisect.bisect_right(addrs, a) - 1
    if k < 0: continue
    _, f, n = rows[k]
    if f == 'am_chipset.c':
        fn = fn_of(n)
        if fn and (fn.startswith('aud_') or fn == 'am_chipset_aud_percnt'): cnt[(sym, fn)] += 1
for s in sorted({s for s, _ in cnt}):
    print('  %s (%d bytes): %s' % (s, size[s][1] - size[s][0], ' '.join('%s=%d' % (fn, c) for (ss, fn), c in sorted(cnt.items()) if ss == s)))
arc = {s: c for (s, fn), c in cnt.items() if fn == 'aud_arc'}
print('  aud_arc by containing symbol: %s' % ', '.join('%s %d' % kv for kv in sorted(arc.items())))
PY
