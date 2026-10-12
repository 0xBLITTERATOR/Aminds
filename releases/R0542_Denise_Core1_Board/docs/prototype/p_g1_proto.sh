#!/usr/bin/env bash
# R0542 Gate 1 PROTOTYPE (non-normative; the Gate 3 files are not these). Confirms, in a SCRATCH tree OUTSIDE the repository, three claims of
# ADR-0081 / specs/denise_core1_board.md:
#   P1  am_cores_worker_step with am_cores_worker_run as its loop passes R0541's cores host tests          (mode: host)
#   P2  am_cores.c compiled WITHOUT LTO links in a cores board image with -mno-outline-atomics            (mode: board)
#   P3  the W9 scan (p_g1_w9scan.py) over that image: neutral wrapper, step-loop wrapper                  (mode: board)
# Usage:  bash p_g1_proto.sh host  <scratch> [out-dir]   (needs cmake and a host gcc; ~10 minutes)
#         bash p_g1_proto.sh board <scratch> [out-dir]   (needs aarch64-none-elf-gcc 15.2)
# Nothing under the repository is written but this script's own outputs. Nothing is booted. Files next to this script:
# am_cores_step.patch, smp_den_ctx.[ch], smp_den_worker.S, p_wrapper_neutral.c, p_wrapper_step.c, p_g1_w9scan.py.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
MODE="${1:?host|board}"; S="${2:?scratch dir}"; OUT="${3:-${HERE}}"
case "${S}" in "${REPO}"/*) echo "the scratch tree must be outside the repository"; exit 2;; esac
export PATH="${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin:${PATH}"
BASE=$(git -C "${REPO}" rev-parse --short=8 HEAD)
mkdir -p "${S}" "${OUT}"
addhdr() { python3 - "$1" <<'PYEOF'
import sys
p=sys.argv[1]; s=open(p).read()
s=s.replace("unsigned am_cores_worker_run(am_cores_t *c);","unsigned am_cores_worker_run(am_cores_t *c);\nunsigned am_cores_worker_step(am_cores_t *c);   /* R0542 prototype: one record, 1 or 0 */",1); open(p,'w').write(s)
PYEOF
}

if [ "${MODE}" = host ]; then
  rm -rf "${S}/repo" "${S}/bh"; mkdir -p "${S}/repo"; git -C "${REPO}" archive HEAD | tar -x -C "${S}/repo"
  patch "${S}/repo/src/machine/am_cores.c" < "${HERE}/am_cores_step.patch" >/dev/null
  addhdr "${S}/repo/include/aminds/am_cores.h"
  cmake -B "${S}/bh" -S "${S}/repo" -DCMAKE_BUILD_TYPE=Release > "${S}/bh.cfg.log" 2>&1
  cmake --build "${S}/bh" -j4 --target test_cores_fa test_cores_layout test_cores_queue test_cores_queue_check test_cores_merge test_cores_reset test_cores_stall test_cores_teardown test_cores_mark test_cores_sinks test_cores_switch test_cores_live test_cores_live_outline test_cores_live_plain test_cores_live_tsan test_cores_wake_lat refexport_cores > "${S}/bh.build.log" 2>&1
  (cd "${S}/bh" && ctest -R '^cores_' -j2 --timeout 900 > "${OUT}/p_g1_host_ctest.out" 2>&1 || true)
  exit 0
fi

rm -rf "${S}/board"; mkdir -p "${S}/board"; git -C "${REPO}" archive HEAD -- src include tools third_party | tar -x -C "${S}/board"
cd "${S}/board"
patch src/machine/am_cores.c < "${HERE}/am_cores_step.patch" >/dev/null
addhdr include/aminds/am_cores.h
python3 - <<'PYEOF'
p='src/hal/rpi4/CMakeLists.txt'; s=open(p).read()
s=s.replace("add_link_options(-O3 -mcpu=cortex-a72 -flto)\n","add_link_options(-O3 -mcpu=cortex-a72 -flto)\nadd_compile_definitions(AM_CORES=1)\nadd_compile_options(-mno-outline-atomics)\nadd_link_options(-mno-outline-atomics)\n",1)
s=s.replace("    ${AMINDS_ROOT}/src/machine/am_bus.c\n","    ${AMINDS_ROOT}/src/machine/am_bus.c\n    ${AMINDS_ROOT}/src/machine/am_cores.c\n    smp_den_worker.S\n    smp_den_ctx.c\n    smp_den_worker_main.c\n",1)
s=s.replace("if(AMINDS_SUBSTRATE_PROBE)\n    # R0534 (spec 2.4)","set_source_files_properties(${AMINDS_ROOT}/src/machine/am_cores.c PROPERTIES COMPILE_OPTIONS \"-fno-lto\")\nif(AMINDS_SUBSTRATE_PROBE)\n    # R0534 (spec 2.4)",1)
open(p,'w').write(s)
p='src/hal/rpi4/main.c'; s=open(p).read()
s=s.replace("_Static_assert(sizeof(am_machine_t) == 1486032u,","_Static_assert(sizeof(am_machine_t) == 5060736u,",1)
s=s.replace("#ifdef AMINDS_SMP\n    smp_rpi4_release_all();","#ifdef AMINDS_SMP\n    g_den_ctx.pub = (uint64_t)(uintptr_t)&g_machine.cores.P.pub; g_den_ctx.repl = (uint64_t)(uintptr_t)&g_machine.denise.replayed_serial; g_den_ctx.cores = (uint64_t)(uintptr_t)&g_machine.cores;   /* address-of only */\n    smp_rpi4_release_all();",1)
s=s.replace('#include "uart0.h"','#include "uart0.h"\n#include "smp_den_ctx.h"',1)
open(p,'w').write(s)
p='src/hal/rpi4/smp_entry.S'; s=open(p).read()
s=s.replace("smp_idle:\n#ifdef AMINDS_SMP_BARRIER","smp_idle:\n    cmp     x21, #1\n    b.eq    smp_den_worker\n#ifdef AMINDS_SMP_BARRIER",1); open(p,'w').write(s)
p='src/hal/rpi4/smp_layout.h'; s=open(p).read()
s=s.replace("#define SMP_NSEC            3 ","#define CTX_PUB 0\n#define CTX_REPL 8\n#define CTX_CORES 16\n#define SMP_NSEC            3 ",1); open(p,'w').write(s)
PYEOF
R=src/hal/rpi4
cp "${HERE}/smp_den_ctx.h" "${HERE}/smp_den_ctx.c" "${HERE}/smp_den_worker.S" ${R}/
mkimg() {   # mkimg <name> <wrapper-source>
  local d="$1"; cp "${HERE}/$2" ${R}/smp_den_worker_main.c
  cmake -B "${S}/$d" -S "${S}/board/${R}" -DCMAKE_TOOLCHAIN_FILE="${S}/board/tools/rpi4-baremetal.toolchain.cmake" -DCMAKE_BUILD_TYPE= > "${S}/$d.cfg.log" 2>&1
  cmake --build "${S}/$d" -j4 > "${S}/$d.build.log" 2>&1 || { echo "build $d failed"; tail -20 "${S}/$d.build.log"; exit 1; }
  aarch64-none-elf-objdump -d "${S}/$d/aminds_rpi4_boot.elf" > "${S}/$d.dis"; aarch64-none-elf-nm "${S}/$d/aminds_rpi4_boot.elf" > "${S}/$d.nm"
}
mkimg b-neutral p_wrapper_neutral.c
mkimg b-step p_wrapper_step.c
{
  echo "# P2: cores board images, am_cores.c compiled -fno-lto (the rest -flto), -mno-outline-atomics image-wide, descriptor-addressed worker (HEAD ${BASE})"
  for b in b-neutral b-step; do
    echo "== ${b}"; aarch64-none-elf-size "${S}/${b}/aminds_rpi4_boot.elf" | tail -1
    echo -n "__aarch64_* symbols: "; grep -c "__aarch64_" "${S}/${b}.nm" || true
    echo -n "am_cores.c symbols present: "; grep -E " (am_cores_worker_step|am_cores_worker_run|am_lock_take)$" "${S}/${b}.nm" | awk '{printf "%s ", $3}'; echo
    echo "g_machine / g_den_ctx:"; grep -E " (g_machine|g_den_ctx)$" "${S}/${b}.nm"
  done
} > "${OUT}/p_g1_link.out"
{
  for b in b-neutral b-step; do python3 -I "${HERE}/p_g1_w9scan.py" "${S}/${b}.dis" "${S}/${b}.nm" smp_den_worker_main; echo; done
  echo "# self-test: text mutants of the step image's listing"
  python3 -I "${HERE}/p_g1_w9scan.py" "${S}/b-step.dis" "${S}/b-step.nm" smp_den_worker_main --selftest | grep '^mutant'
  echo; echo "# the worker assembly as linked (b.hi form, one bl)"; awk '/<smp_den_worker>:/,/<smp_idle>|<smp_park>/' "${S}/b-step.dis" | head -30
  echo; echo "# exclusive-pair instructions by function in the whole b-step image"; awk '/^[0-9a-f]+ <.*>:$/ {f=$2} /\tldaxr|\tldxr|\tstxr|\tstlxr/ {print f, $3}' "${S}/b-step.dis" | sort | uniq -c
} > "${OUT}/p_g1_w9.out"
echo "outputs in ${OUT}"
