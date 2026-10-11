#!/usr/bin/env bash
# R0542 Gate 0 - the board prototypes of docs/gate0_research.md section 3 (P-WRAP, P-LOCK, P-W9, P-SIZE, P-STACK, P-OFFSETS, P-WFE).
#
# Everything is built in a SCRATCH tree OUTSIDE the repository (argument 1; the Gate 0 session used
# /home/francesco/projects/r0542-g0-scratch, deleted afterwards). Nothing under the repository is edited: the base tree is taken by
# `git archive` and patched in the scratch copy only. Nothing runs on the board; the images are built and READ (nm, objdump, size), never booted.
# The prototype wrapper and worker below are NOT the Gate 3 files: they are the smallest code that lets the linker and the scanner be asked
# the questions of section 3 (what does -flto do to a --wrap, to the lock, and to the worker's reachable set).
#
# Usage:  bash p_proto.sh <scratch-dir> <out-dir>        (out-dir receives the p_*.out files; default: this directory)
# Needs:  aarch64-none-elf-gcc 15.2 on PATH or at the project's default (tools/rpi4-baremetal.toolchain.cmake), cmake, python3, a host gcc.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BASE=341e985e
S="${1:?usage: p_proto.sh <scratch-dir> [out-dir]}"
OUT="${2:-${HERE}}"
export PATH="${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:${PATH}"
case "${S}" in "${REPO}"/*) echo "the scratch tree must be outside the repository"; exit 2;; esac
rm -rf "${S}"; mkdir -p "${S}" "${OUT}"
git -C "${REPO}" archive "${BASE}" -- src include tools third_party | tar -x -C "${S}"
cd "${S}"

# ---- P-OFFSETS: the machine's layout under AM_CORES, by a host compile (as R0541's layout_offsets.sh) -------------------------------
cp "${HERE}/p_offsets.c" off.c
gcc -std=c17 -DAM_CORES=1 -Iinclude off.c -o off.host
./off.host > "${OUT}/p_offsets.out"
PUB=$(awk '/^cores/ {print $4}' "${OUT}/p_offsets.out"); REPL=$(awk '/^denise/ {print $4}' "${OUT}/p_offsets.out"); CORES=$(awk '/^cores/ {print $2}' "${OUT}/p_offsets.out")

# ---- the prototype patch (scratch only) ---------------------------------------------------------------------------------------------------
R=src/hal/rpi4
python3 - "${PUB}" "${REPL}" "${CORES}" <<'EOF'
import sys
pub, repl, cores = sys.argv[1:4]
p='src/hal/rpi4/CMakeLists.txt'; s=open(p).read()
s=s.replace("add_link_options(-O3 -mcpu=cortex-a72 -flto)\n","add_link_options(-O3 -mcpu=cortex-a72 -flto)\nadd_compile_definitions(AM_CORES=1)\nadd_compile_options(-mno-outline-atomics)\nadd_link_options(-mno-outline-atomics)\n",1)
s=s.replace("    ${AMINDS_ROOT}/src/machine/am_bus.c\n","    ${AMINDS_ROOT}/src/machine/am_bus.c\n    ${AMINDS_ROOT}/src/machine/am_cores.c\n    smp_den_worker.S\n    smp_den_worker_main.c\n",1)
s=s.replace("if(AMINDS_SUBSTRATE_PROBE)\n    # R0534 (spec 2.4)","@@NOLTO@@if(AMINDS_SUBSTRATE_PROBE)\n    # R0534 (spec 2.4)",1)
open(p,'w').write(s)
p='src/hal/rpi4/main.c'; s=open(p).read()
s=s.replace("_Static_assert(sizeof(am_machine_t) == 1486032u,","_Static_assert(sizeof(am_machine_t) == 5060736u,",1)   # P-SIZE: the build fails without this
s=s.replace("static am_machine_t g_machine;","am_machine_t g_machine;",1)
open(p,'w').write(s)
p='src/hal/rpi4/smp_entry.S'; s=open(p).read()
s=s.replace("smp_idle:\n#ifdef AMINDS_SMP_BARRIER","smp_idle:\n    cmp     x21, #1\n    b.eq    smp_den_worker\n#ifdef AMINDS_SMP_BARRIER",1)
open(p,'w').write(s)
p='src/hal/rpi4/smp_layout.h'; s=open(p).read()
s=s.replace("#define SMP_NSEC            3 ","#define DEN_OFF_PUB %s\n#define DEN_OFF_REPL %s\n#define DEN_OFF_CORES %s\n#define SMP_NSEC            3 " % (pub, repl, cores),1)
open(p,'w').write(s)
EOF
cat > ${R}/smp_den_worker.S <<'EOF'
/* PROTOTYPE (R0542 Gate 0, scratch only): the monitor wait of ADR-0080 D12.1 and one bl. g_machine is addressed by symbol here only to let the
 * linker and the scanner run; the Gate 3 form is a descriptor (docs/gate0_research.md 4.2). */
#include "smp_layout.h"
    .section ".text.smp_den", "ax"
    .balign 4
    .global smp_den_worker
smp_den_worker:
    adrp    x19, g_machine
    add     x19, x19, :lo12:g_machine
    movz    x0, #(DEN_OFF_PUB & 0xFFFF)
    movk    x0, #(DEN_OFF_PUB >> 16), lsl #16
    add     x27, x19, x0                      /* x27 = &pub (callee-saved across the bl) */
    movz    x0, #(DEN_OFF_REPL & 0xFFFF)
    movk    x0, #(DEN_OFF_REPL >> 16), lsl #16
    add     x28, x19, x0                      /* x28 = &replayed_serial */
dw_loop:
    ldar    x2, [x28]
    ldaxr   x1, [x27]
    cmp     x1, x2
    b.hi    dw_run
    wfe
    b       dw_loop
dw_run:
    movz    x1, #(DEN_OFF_CORES & 0xFFFF)
    movk    x1, #(DEN_OFF_CORES >> 16), lsl #16
    add     x0, x19, x1
    bl      smp_den_worker_main
    b       dw_loop
EOF
cat > ${R}/smp_den_worker_main.c <<'EOF'
/* PROTOTYPE (scratch): the neutral wrapper unit (W4: stdint, stddef, machine headers). */
#include <stdint.h>
#include <stddef.h>
#include "aminds/am_cores.h"
void smp_den_worker_main(am_cores_t *c)
{
    (void)am_cores_worker_run(c);
}
EOF
cat > ${R}/smp_den_wrap_proto.c <<'EOF'
/* PROTOTYPE (scratch): a --wrap of am_denise_replay, the instrument images' per-replay bracket (K: the PMU pair; forced-wait: the delay). */
#include <stdint.h>
#include "aminds/am_denise.h"
volatile uint64_t g_proto_cnt;
am_status_t __real_am_denise_replay(am_denise_t *den, const am_den_record_t *rec);
am_status_t __wrap_am_denise_replay(am_denise_t *den, const am_den_record_t *rec)
{
    g_proto_cnt++;
    return __real_am_denise_replay(den, rec);
}
EOF

mk() {   # mk <build-dir> <nolto: 0|1> <wrap: 0|1>
    local d="$1" nolto="$2" wrap="$3"
    rm -rf "${S}/src.$d"; cp -r "${S}/src" "${S}/src.$d"
    python3 - "${S}/src.$d/hal/rpi4/CMakeLists.txt" "${nolto}" "${wrap}" <<'EOF'
import sys
p, nolto, wrap = sys.argv[1:4]
s = open(p).read()
rep = ""
if nolto == "1":
    rep = "set_source_files_properties(${AMINDS_ROOT}/src/machine/am_cores.c smp_den_worker_main.c PROPERTIES COMPILE_OPTIONS \"-fno-lto\")\n"
s = s.replace("@@NOLTO@@", rep)
if wrap == "1":
    s = s.replace("    smp_den_worker_main.c\n", "    smp_den_worker_main.c\n    smp_den_wrap_proto.c\n", 1)
    s = s.replace("add_link_options(-mno-outline-atomics)\n", "add_link_options(-mno-outline-atomics)\nadd_link_options(-Wl,--wrap=am_denise_replay)\n", 1)
open(p, "w").write(s)
EOF
    cmake -B "${S}/$d" -S "${S}/src.$d/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${S}/tools/rpi4-baremetal.toolchain.cmake" -DCMAKE_BUILD_TYPE= > "${S}/$d.cfg.log" 2>&1
    cmake --build "${S}/$d" -j4 > "${S}/$d.build.log" 2>&1 || { echo "build $d failed"; tail -20 "${S}/$d.build.log"; exit 1; }
}
# the base (no cores), for the size comparison
git -C "${REPO}" archive "${BASE}" -- src include tools third_party | tar -x -C "${S}" --one-top-level=base
cmake -B "${S}/b-base" -S "${S}/base/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${S}/base/tools/rpi4-baremetal.toolchain.cmake" -DCMAKE_BUILD_TYPE= > "${S}/b-base.cfg.log" 2>&1
cmake --build "${S}/b-base" -j4 > "${S}/b-base.build.log" 2>&1
mk b-lto 0 0        # the cores image, LTO as shipped
mk b-wrap 0 1       # --wrap under -flto
mk b-nolto 1 1      # am_cores.c and the wrapper compiled -fno-lto, --wrap

ND=aarch64-none-elf-nm; OD=aarch64-none-elf-objdump; SZ=aarch64-none-elf-size
for b in b-lto b-wrap b-nolto; do ${OD} -d ${S}/${b}/aminds_rpi4_boot.elf > ${S}/${b}.dis; done
${OD} -d ${S}/b-base/aminds_rpi4_boot.elf > ${S}/b-base.dis

# ---- P-SIZE ---------------------------------------------------------------------------------------------------------------------------------
{
  echo "# P-SIZE: the default image (cores OFF) against the prototype cores image (AM_CORES, -mno-outline-atomics, the worker); size = text data bss dec hex"
  for b in b-base b-lto b-nolto; do echo "== ${b}"; ${SZ} ${S}/${b}/aminds_rpi4_boot.elf | tail -1; echo -n "kernel8.img bytes: "; stat -c %s ${S}/${b}/kernel8.img; done
  echo "== layout of the cores image (nm)"; ${ND} -n ${S}/b-nolto/aminds_rpi4_boot.elf | grep -E " (g_machine|__bss_start|__bss_end|_stack_top|g_smp_stack)$"
  echo "== __aarch64_* symbols in each image (the outline-atomics helpers)"
  for b in b-base b-lto b-wrap b-nolto; do echo -n "${b}: "; ${ND} ${S}/${b}/aminds_rpi4_boot.elf | grep -c "__aarch64_" || true; done
} > "${OUT}/p_size.out"

# ---- P-W9, P-WRAP ---------------------------------------------------------------------------------------------------------------------------
{
  echo "# P-W9 (LTO, as the shipped image is built): the instruction scan from smp_den_worker_main over the code reachable by direct branches"
  python3 -I "${HERE}/p_w9scan.py" ${S}/b-lto.dis smp_den_worker_main
} > "${OUT}/p_w9_lto.out"
{
  echo "# P-W9 (am_cores.c and the wrapper compiled -fno-lto, --wrap of am_denise_replay)"
  python3 -I "${HERE}/p_w9scan.py" ${S}/b-nolto.dis smp_den_worker_main
} > "${OUT}/p_w9_nolto.out"
{
  echo "# P-WRAP: who calls am_denise_replay, under -flto with --wrap=am_denise_replay (b-wrap) and with am_cores.c compiled -fno-lto (b-nolto)"
  for b in b-wrap b-nolto; do
    echo "== ${b}: symbols"; ${ND} -n ${S}/${b}/aminds_rpi4_boot.elf | grep -E "(__wrap_am_denise_replay| am_denise_replay| am_cores_worker_run| smp_den_worker_main)" || true
    echo "== ${b}: the worker's reachable set calls"
    python3 -I "${HERE}/p_w9scan.py" ${S}/${b}.dis smp_den_worker_main | sed -n '/bl targets summary/,$p'
    echo "== ${b}: every bl to the wrapped symbol, with its caller (addr2line -f)"
    awk '/^[0-9a-f]+ <.*>:$/ {f=$2} /\tbl\t[0-9a-f]+ <(__wrap_am_denise_replay|am_denise_replay)(\.[a-z0-9_.]*)?>/ {print "  " f " calls " $NF}' ${S}/${b}.dis
  done
} > "${OUT}/p_wrap.out"
{
  echo "# P-WFE: every wfe/wfi/sev in the prototype cores image, by function (core 0's park, halt and fatal routines; core 1's idle and worker)"
  awk '/^[0-9a-f]+ <.*>:$/ {f=$2} /\twfe|\twfi|\tsev/ {print f, $3}' ${S}/b-nolto.dis | sort | uniq -c
  echo "# the exclusive pair and the acquire/release loads and stores outside the lock functions (b-nolto)"
  awk '/^[0-9a-f]+ <.*>:$/ {f=$2} /ldaxr|ldxr|stxr|stlxr/ {print f, $3}' ${S}/b-nolto.dis | sort | uniq -c
} > "${OUT}/p_wfe.out"

# ---- P-STACK: the worker's static chain under AM_CORES, per unit (-fstack-usage) ----------------------------------------------------------
mkdir -p su && cd su
for f in am_denise am_cores; do
  aarch64-none-elf-gcc -std=gnu17 -ffreestanding -fno-builtin -mgeneral-regs-only -O3 -mcpu=cortex-a72 -mno-outline-atomics -DAM_CORES=1 -I../include -fstack-usage -c ../src/machine/$f.c -o $f.o
done
{
  echo "# P-STACK: -fstack-usage of am_denise.c and am_cores.c under AM_CORES, the board's flags (non-LTO, per unit); the chain am_cores_worker_run -> am_denise_replay -> den_replay_range -> den_apply_entry -> am_denise_reset"
  cat am_denise.su am_cores.su | awk -F'\t' '$1 ~ /(am_cores_worker_run|am_denise_replay|den_replay_range|den_apply_entry|am_denise_reset|am_denise_process_reset_only|am_lock_take|am_lock_drop)$/ {print $1, $2, $3}'
} > "${OUT}/p_stack.out"
echo "prototype outputs in ${OUT}"
