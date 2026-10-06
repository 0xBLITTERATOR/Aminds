# R0527 - common helpers of the four differentials (t_open_eq.sh, t_idle.sh, t_blind.sh, t_tail.sh). Sourced, not run.
#
# The differentials build SCRATCH TREES (copies of src/, include/, tools/ of the repository, never the repository) with
# releases/R0526_Denise_Record/tests/host/build_tree.sh (the project's flags: -O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror), apply this
# release's patch scripts (tests/host/patches/, every anchor matched exactly once or the patch dies), and run each title with the command
# line of R0517's `run_one cand` (releases/R0517_Line_Loop/tests/host/acceptance.sh): --rom, --adf, --fields 12,800 / 12,000 / 6,000,
# --stages golden/<t>/stages.txt. The ROM and the diskettes are read in place, never printed or copied.
#
# R0527_WORK (optional): a work directory shared by the four scripts, so a variant built or a run made by one is reused by the next
# (a built variant is reused when its refexport exists; a run when its .done marker exists). Without it each script uses a fresh one.
# Logs: logs/r0527_<script>.log, by the caller's redirection (Francesco's standing instruction: every log in logs/).
set -u
R27_HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
R27_REPO="${R0527_REPO:-$(cd "${R27_HERE}/../../../.." && pwd)}"
R27_WORK="${R0527_WORK:-$(mktemp -d "${TMPDIR:-/tmp}/r0527_diff.XXXXXX")}"
mkdir -p "${R27_WORK}/runs"
R27_PATCHES="${R27_HERE}/patches"
R27_BUILD_TREE="${R27_REPO}/releases/R0526_Denise_Record/tests/host/build_tree.sh"
R27_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
R27_FLOPPY=/home/francesco/Amiga_Floppy
R27_TITLES="state_of_the_art capricorn_one workbench_13"
R27_FAIL=0
r27_pass() { echo "  [PASS] $*"; }
r27_fail() { echo "  [FAIL] $*"; R27_FAIL=1; }
r27_adf() { case "$1" in state_of_the_art) echo "${R27_FLOPPY}/State of the Art (Spaceballs).adf";; capricorn_one) echo "${R27_FLOPPY}/Capricorn One (Cydonia).adf";; workbench_13) echo "${R27_FLOPPY}/Wb13_1.adf";; esac; }
r27_fields() { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; esac; }
r27_die() { echo "ERROR (test, not a pass): $*"; exit 2; }

# r27_variant <name> <step>... : a scratch tree copied from the repository, each <step> (a shell snippet using $T, the tree) applied in
# order, then built with the exporter: ${R27_WORK}/out_<name>/refexport. Steps are the patch scripts, e.g. 'perl ${R27_PATCHES}/patch_x1_instrument.pl $T/src/machine/am_bus.c'.
r27_variant() {
    local name="$1"; shift
    local T="${R27_WORK}/tree_${name}" O="${R27_WORK}/out_${name}" step
    if [ -x "${O}/refexport" ]; then return 0; fi
    rm -rf "${T}" "${O}"; mkdir -p "${T}"
    cp -r "${R27_REPO}/src" "${R27_REPO}/include" "${R27_REPO}/tools" "${T}/"
    for step in "$@"; do
        (cd "${T}" && eval "${step}") || r27_die "variant ${name}: a patch step failed: ${step}"
    done
    bash "${R27_BUILD_TREE}" "${T}" "${O}" exporter > "${R27_WORK}/build_${name}.log" 2>&1 || { cat "${R27_WORK}/build_${name}.log" | tail -20; r27_die "variant ${name}: the build failed"; }
    echo "  built variant ${name}"
}
# the patch steps, as snippets (T is the tree of the variant being built)
S_X1='perl ${R27_PATCHES}/patch_x1_instrument.pl $T/src/machine/am_bus.c'
S_X2='perl ${R27_PATCHES}/patch_x2_stamped_stream.pl $T'
S_X2X='bash ${R27_PATCHES}/patch_x2_exact_total.sh $T'
S_X3='perl ${R27_PATCHES}/patch_x3_never_idle.pl $T/src/machine/am_machine.c'
S_X4A='perl ${R27_PATCHES}/patch_x4_barrier_chain_and_blind.pl $T 0'
S_X4B='perl ${R27_PATCHES}/patch_x4_barrier_chain_and_blind.pl $T 1'
S_X6T='perl ${R27_PATCHES}/patch_x6_poison_tail.pl $T/src/machine/am_bus.c'
S_X6H='perl ${R27_PATCHES}/patch_x6_poison_head.pl $T/src/machine/am_bus.c'

# r27_run <variant> <title> [fields] [VAR=value ...] : the run's --out text in runs/<variant>.<title>.out, its stderr in .err; .done holds the rc.
r27_run() {
    local v="$1" t="$2" n="${3:-$(r27_fields "$2")}"; shift 3 2>/dev/null || shift $#
    local tag="${R27_WORK}/runs/${v}.${t}.${n}"
    if [ -f "${tag}.done" ]; then return 0; fi
    ( cd "${R27_REPO}" && env "$@" "${R27_WORK}/out_${v}/refexport" --rom "${R27_ROM}" --adf "$(r27_adf "$t")" --fields "${n}" --stages "golden/${t}/stages.txt" --title "${t}" --out "${tag}.out" > "${tag}.stdout" 2> "${tag}.err"; echo $? > "${tag}.done" )
}
r27_rc() { cat "${R27_WORK}/runs/$1.$2.${3:-$(r27_fields "$2")}.done" 2>/dev/null || echo missing; }
r27_out() { echo "${R27_WORK}/runs/$1.$2.${3:-$(r27_fields "$2")}.out"; }
r27_err() { echo "${R27_WORK}/runs/$1.$2.${3:-$(r27_fields "$2")}.err"; }
# r27_x2 <variant> <title> : "samples hash" from the R0527-X2 line of the run's stderr (the last one)
r27_x2() { grep -h '^R0527-X2 ' "$(r27_err "$1" "$2" "${3:-}")" | tail -1 | sed -E 's/.*samples=([0-9]+) stamped_stream_hash=([0-9a-f]+).*/\1 \2/'; }
r27_x1() { grep -h '^R0527-X1 ' "$(r27_err "$1" "$2" "${3:-}")" | tail -1; }
r27_kv() { echo "$1" | grep -oE "(^| )$2=[0-9]+" | head -1 | cut -d= -f2; }   # key=value of an X1 line
# the golden F lines against a run's F lines, field by field except the named 1-based columns (0 = none)
r27_f_equal() {   # variant title [skipcol...]
    local v="$1" t="$2"; shift 2
    local skip="${*:-0}"
    python3 - "${R27_REPO}/golden/${t}/manifest.txt" "$(r27_out "$v" "$t")" ${skip} <<'PY'
import sys
g=[l.split() for l in open(sys.argv[1]) if l.startswith('F ')]
r=[l.split() for l in open(sys.argv[2]) if l.startswith('F ')]
skip={int(x) for x in sys.argv[3:]}
if len(g)!=len(r): print("F lines: %d golden, %d run" % (len(g),len(r))); sys.exit(1)
bad=0
for a,b in zip(g,r):
    if len(a)!=len(b): bad+=1; continue
    for i,(x,y) in enumerate(zip(a,b),1):
        if i in skip: continue
        if x!=y: bad+=1; break
print("F lines: %d, differing: %d" % (len(g),bad)); sys.exit(0 if bad==0 else 1)
PY
}
# r27_wait_batch: run the commands given on stdin lines (each a shell command) at most 4 at a time
r27_parallel() { local n=0 c; while IFS= read -r c; do eval "${c}" & n=$((n+1)); if [ "${n}" -ge 4 ]; then wait -n; n=$((n-1)); fi; done; wait; }
