#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
#
# check_cores_options.sh - R0542 (ADR-0081 D6.1-D6.4, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
# specs/denise_core1_board.md 4.1): THE CORES OPTIONS AT CONFIGURE. Each of the thirteen refusals is configured in a scratch directory
# outside every work tree (the ROM placement rule allows it; the Kickstart ROM is read in place by CMake, never copied) and must stop with
# its message; the accepted combinations of the part-A matrix (C, H, W) and the default must configure, with the banner tokens and the
# definitions each image needs. A refusal that another, earlier refusal shadows for the same combination is configured anyway and the
# message that does fire is required (the combination is refused either way); the test says which.
#   (1) CORES without AMINDS_SMP            (2) with AMINDS_SMP_BARRIER        (3) with AMINDS_SMP_FAULT_TEST
#   (4) with AMINDS_SUBSTRATE_PROBE - shadowed: R0535's "AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON" fires first (CORES needs SMP)
#   (5) with AMINDS_ENGINE_PROFILE (no ROM: with the ROM R0449's own refusal of the profile fires first)
#   (6) CORES_K without CORES               (7) CORES_K without the ROM        (8) CORES without the ROM
#   (9) CORES_K with AMINDS_BOARD_HASH      (10) FORCE_WAIT without CORES / without the hash / with CORES_K (each reachable form)
#   (11) AMINDS_SMP with AMINDS_BOARD_HASH without CORES (the lift's one site; its text says what to type, R0542 included)
#   (12) CORES with AMINDS_LAYOUT other than default                           (13) CORES with AMINDS_VSYNC_ALIGN=ON
#   accepted: the default plain image; C; H; W; and (R0542 Part B, which removed Part A's placeholder refusal of K) K, with
#   AM_CORES_SWITCH. Each cores image compiles exactly its one wrapper unit: the neutral one in C and H, the forced-wait one in W, the K
#   one in K.
#   [R0542 A1 (ADR-0081 Amendment A1 D18.2, D21.2, D21.4 (v), RATIFIED by Francesco 2026-10-12, "R0542 A1: A1-Q1 sì a tutti i gruppi;
#   A1-Q2 a; A1-Q4 a."): W's compile definitions carry AM_DEN_DEPTH=32u (one value, on the C compiles of the image's one target) and its
#   banner ` cores-depth=32`; the default, C, H and K carry neither. No option and no refusal is added: the thirteen stand.]
#   [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D8.2 and SPEC 2.3, 12.3: a row per refusal (14)-(20) of the flip-core options (each with rc 1 and its message, or the earlier refusal of the same
#   combination, said in the label), Gate 3 part A's placeholder refusal of AMINDS_FLIP_CUT, and the two accepted flip-core recipes - M (the
#   Kickstart cores image with AMINDS_FLIP_CORE: AM_CORES and AM_CORES_FLIP, the banner's flip-core=on) and the calibration image (AM_CORES_FLIP
#   and AM_CORES_FLIP_CAL, no AM_CORES: not a cores image, so the cores-image branch below now keys on AM_CORES=1 rather than on any definition).
#   The thirteen and the matrix above are unchanged.]
#   [Amended by R0546 Gate 5, the freeze (ADR-0084 D8.5, D16.2, D16.3; sitting (b2) read row 10, PASS, 2026-10-31): AMINDS_FLIP_CORE now defaults to ON
#   for the shipped configuration (the ROM, the cores on, nothing else) and AMINDS_FLIP_CUT with it. By D16.3's rule ("a recipe that means image C types
#   -DAMINDS_FLIP_CORE=OFF") the C row types it; the M row types -DAMINDS_FLIP_CUT=OFF (the measurement recipe, as build_flip_images.sh types it); the
#   (17) row types -DAMINDS_FLIP_CORE=OFF (with the ROM the core is now ON); one accepted row is added, the default Kickstart image (the ROM alone),
#   which is now the flip image with the cut (F's definitions and tokens). Every refusal's message and every other row is unchanged.]
#   [AMENDED BY NAME at R0577's Gate 3, 2026-12-01 (ADR-0090 Amendment A6.1, ADR-0091 Amendment A2, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; spec usb_default_switch.md
#   section 7 item 15, C-1): the four USB options default ON for the shipped configuration and the drives are no longer denied by the host, so the F row and the default Kickstart image's row now
#   carry AM_CORES_USB, AM_CORES_USB_KBD, AM_CORES_USB_PAD, AM_CORES_USB_PTR and the banner tokens usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on (the pair); their rows expect them. The M
#   row (-DAMINDS_FLIP_CUT=OFF) is UNCHANGED: AMINDS_FLIP_CUT is the predicate S's eighteenth term, so M computes no USB (C-2). Every other row is unchanged.]
# Needs cmake and the Arm toolchain's file; exit 0 iff every case holds. Usage: bash check_cores_options.sh
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
TC="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCB}:${PATH}"
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0542_opts.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
case "${X}" in "${ROOT}"/*) echo "[FAIL] the scratch directory must be outside the work tree"; exit 2;; esac
R="-DAMINDS_KICKSTART_ROM=ON"
FAIL=0; N=0
cfg() {   # cfg <args...> -> sets OUT (whitespace-collapsed output) and RC
    rm -rf "${X}/b"
    cmake -B "${X}/b" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${TC}" -DAMINDS_IMAGE_NAME=r0542-opts "$@" > "${X}/out" 2>&1
    RC=$?
    OUT=$(tr -s ' \n\t' '   ' < "${X}/out")
}
refused() {   # refused <label> <text> <args...>
    local lab="$1" txt="$2"; shift 2
    N=$((N + 1)); cfg "$@"
    if [ "${RC}" -ne 0 ] && printf '%s' "${OUT}" | grep -qF -- "${txt}"; then echo "  [PASS] ${lab}: refused - \"${txt}\""
    else echo "  [FAIL] ${lab}: rc ${RC}, message \"${txt}\" $(printf '%s' "${OUT}" | grep -qF -- "${txt}" && echo present || echo absent)"; FAIL=1; fi
}
accepted() {   # accepted <label> <banner tokens to find in the cache's image config> <definitions> -- <args...>
    local lab="$1" toks="$2" defs="$3"; shift 4
    N=$((N + 1)); cfg "$@"
    local cfgl defl ok=1 t
    cfgl=$(printf '%s' "${OUT}" | grep -o 'R0460 image name: [^]]*\]' | head -1)
    defl=$(grep -h -o 'AM_CORES[A-Z_]*=1' "${X}/b/CMakeFiles/aminds_rpi4_boot.dir/flags.make" 2>/dev/null | sort -u | tr '\n' ' ')
    [ "${RC}" -eq 0 ] || ok=0
    for t in ${toks}; do case "${t}" in -*) printf '%s' "${cfgl}" | grep -q -- " ${t#-}" && ok=0;; *) printf '%s' "${cfgl}" | grep -q -- " ${t}" || ok=0;; esac; done
    [ "${defl}" = "${defs}" ] || ok=0
    # R0542 A1: the working depth - W alone, 32u, on the C compiles (the image's units are one target's: flags.make's C_DEFINES)
    local ddl wantd=""
    ddl=$(grep -h -o 'AM_DEN_DEPTH=[0-9A-Za-z]*' "${X}/b/CMakeFiles/aminds_rpi4_boot.dir/flags.make" 2>/dev/null | sort -u | tr '\n' ' ')
    case "${defs}" in *AM_CORES_FORCE_WAIT*) wantd="AM_DEN_DEPTH=32u ";; esac
    [ "${ddl}" = "${wantd}" ] || ok=0
    if [ -n "${wantd}" ]; then grep -q '^C_DEFINES = .*-DAM_DEN_DEPTH=32u' "${X}/b/CMakeFiles/aminds_rpi4_boot.dir/flags.make" || ok=0; fi
    local fm="${X}/b/CMakeFiles/aminds_rpi4_boot.dir/flags.make" lk="${X}/b/CMakeFiles/aminds_rpi4_boot.dir/link.txt" at=""
    case "${defs}" in *"AM_CORES=1 "*) iscores=1;; *) iscores=0;; esac   # [R0546: a cores image is one that defines AM_CORES; the calibration image defines only AM_CORES_FLIP*]
    if [ "${iscores}" -eq 1 ]; then   # a cores image: -mno-outline-atomics on every compile and on the link line, am_cores.c -fno-lto (D3.2, D6.1)
        grep -q -- '-mno-outline-atomics' "${fm}" && grep -q -- '-mno-outline-atomics' "${lk}" || ok=0
        grep -qE -- '-fno-lto -MD -MT [^ ]*src/machine/am_cores\.c\.obj' "${X}/b/CMakeFiles/aminds_rpi4_boot.dir/build.make" || ok=0
        at="; -mno-outline-atomics on the compiles and the link, am_cores.c -fno-lto"
        # R0542 Part B: exactly one wrapper unit, the kind's
        local want_w="smp_den_worker_main.c" bm="${X}/b/CMakeFiles/aminds_rpi4_boot.dir/build.make" nw
        case "${defs}" in *AM_CORES_FORCE_WAIT*) want_w="smp_den_worker_main_fw.c";; *AM_CORES_SWITCH*) want_w="smp_den_worker_main_k.c";; esac
        nw=$(grep -oE 'smp_den_worker_main(_fw|_k)?\.c\.obj:' "${bm}" | sort -u | tr '\n' ' ')
        [ "${nw}" = "${want_w}.obj: " ] || ok=0
        at="${at}; the one wrapper ${want_w}"
    else
        # [R0546: flags.make's '# Custom flags' comment lines carry a unit's own options (the calibration image's flip unit); the image-wide flags are the
        #  non-comment lines, and the link line]
        { grep -v '^#' "${fm}"; cat "${lk}"; } | grep -q -- '-mno-outline-atomics' && ok=0
    fi
    # [R0546 (ADR-0084 D1.2; SPEC 2.2): a flip-core image compiles the worker's three units, its C unit -fno-lto (and, in the calibration image,
    #  which is not a cores image, -mno-outline-atomics on that unit); an image without AM_CORES_FLIP compiles none of them]
    local bm2="${X}/b/CMakeFiles/aminds_rpi4_boot.dir/build.make" nf
    nf=$(grep -oE 'smp_flip_(worker\.S|ctx\.c|worker_main\.c)\.obj:' "${bm2}" | LC_ALL=C sort -u | tr '\n' ' ')
    case "${defs}" in
        *AM_CORES_FLIP=1*)
            [ "${nf}" = "smp_flip_ctx.c.obj: smp_flip_worker.S.obj: smp_flip_worker_main.c.obj: " ] || ok=0
            case "${defs}" in
                *AM_CORES_FLIP_CAL=1*) grep -qE -- '-fno-lto -mno-outline-atomics -MD -MT [^ ]*smp_flip_worker_main\.c\.obj' "${bm2}" || ok=0;;
                *) grep -qE -- '-fno-lto -MD -MT [^ ]*smp_flip_worker_main\.c\.obj' "${bm2}" || ok=0;;
            esac
            at="${at}; the flip worker's three units, smp_flip_worker_main.c -fno-lto";;
        *) [ -z "${nf}" ] || ok=0;;
    esac
    if [ "${ok}" -eq 1 ]; then echo "  [PASS] ${lab}: configures; banner [${cfgl#R0460 image name: r0542-opts }; definitions: ${defl:-none}${ddl:+${ddl}}${at}"
    else echo "  [FAIL] ${lab}: rc ${RC}; banner '${cfgl}'; definitions '${defl}${ddl}' (want '${defs}${wantd}', tokens ${toks})"; FAIL=1; fi
}
echo "=== R0542 check_cores_options.sh: the cores options, the thirteen refusals and the matrix C, H, W, K (ADR-0081 D6) ==="
refused "(1) CORES without AMINDS_SMP" "R0542: AMINDS_SMP_CORES=ON needs AMINDS_SMP=ON" -DAMINDS_SMP=OFF -DAMINDS_SMP_CORES=ON "${R}"
refused "(2) CORES with AMINDS_SMP_BARRIER" "R0542: AMINDS_SMP_CORES=ON with AMINDS_SMP_BARRIER=ON is refused" -DAMINDS_SMP_CORES=ON -DAMINDS_SMP_BARRIER=ON "${R}"
refused "(3) CORES with AMINDS_SMP_FAULT_TEST" "R0542: AMINDS_SMP_CORES=ON with AMINDS_SMP_FAULT_TEST=ON is refused" -DAMINDS_SMP_CORES=ON -DAMINDS_SMP_FAULT_TEST=ON "${R}"
refused "(4) CORES with AMINDS_SUBSTRATE_PROBE (shadowed by R0535's refusal, which fires first)" "R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused" -DAMINDS_SMP_CORES=ON -DAMINDS_SUBSTRATE_PROBE=ON
refused "(5) CORES with AMINDS_ENGINE_PROFILE" "R0542: AMINDS_SMP_CORES=ON with AMINDS_ENGINE_PROFILE=ON is refused" -DAMINDS_SMP_CORES=ON -DAMINDS_ENGINE_PROFILE=ON
refused "(6) CORES_K without CORES" "R0542: AMINDS_CORES_K=ON needs AMINDS_SMP_CORES=ON" -DAMINDS_CORES_K=ON "${R}"
refused "(7) CORES_K without the ROM" "R0542: AMINDS_CORES_K=ON needs AMINDS_KICKSTART_ROM" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
refused "(8) CORES without the ROM" "R0542: AMINDS_SMP_CORES=ON needs AMINDS_KICKSTART_ROM" -DAMINDS_SMP_CORES=ON
refused "(9) CORES_K with AMINDS_BOARD_HASH" "R0542: AMINDS_CORES_K=ON with AMINDS_BOARD_HASH=ON is refused" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_BOARD_HASH=ON "${R}"
refused "(10) FORCE_WAIT without CORES" "R0542: AMINDS_CORES_FORCE_WAIT=ON needs AMINDS_SMP_CORES=ON and AMINDS_BOARD_HASH=ON" -DAMINDS_CORES_FORCE_WAIT=ON "${R}"
refused "(10) FORCE_WAIT without the hash" "R0542: AMINDS_CORES_FORCE_WAIT=ON needs AMINDS_SMP_CORES=ON and AMINDS_BOARD_HASH=ON" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_FORCE_WAIT=ON "${R}"
refused "(10) FORCE_WAIT with CORES_K (no hash: (9) does not apply)" "R0542: AMINDS_CORES_FORCE_WAIT=ON needs AMINDS_SMP_CORES=ON and AMINDS_BOARD_HASH=ON" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_CORES_FORCE_WAIT=ON "${R}"
refused "(11) AMINDS_SMP with AMINDS_BOARD_HASH without CORES (the lift's site)" "R0542: or give -DAMINDS_SMP_CORES=ON" -DAMINDS_BOARD_HASH=ON "${R}"
refused "(12) CORES with AMINDS_LAYOUT=pin" "R0542: AMINDS_SMP_CORES=ON with AMINDS_LAYOUT=pin is refused" -DAMINDS_SMP_CORES=ON -DAMINDS_LAYOUT=pin "${R}"
refused "(12) CORES with AMINDS_LAYOUT=align64" "R0542: AMINDS_SMP_CORES=ON with AMINDS_LAYOUT=align64 is refused" -DAMINDS_SMP_CORES=ON -DAMINDS_LAYOUT=align64 "${R}"
refused "(13) CORES with AMINDS_VSYNC_ALIGN=ON" "R0542: AMINDS_SMP_CORES=ON with AMINDS_VSYNC_ALIGN=ON is refused" -DAMINDS_SMP_CORES=ON -DAMINDS_VSYNC_ALIGN=ON "${R}"
accepted "the default plain image" "smp=on -smp-cores=on -cores-fw=on -cores-k=on -cores-depth=32" "" --
accepted "C (cores-plain; R0546 Gate 5: typed -DAMINDS_FLIP_CORE=OFF, D16.3)" "smp=on smp-cores=on -cores-fw=on -cores-k=on -cores-depth=32 -flip-core=on -flip-cut=on" "AM_CORES=1 " -- -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=OFF "${R}"
accepted "H (hash-cores)" "smp=on smp-cores=on -cores-fw=on -cores-k=on -cores-depth=32" "AM_CORES=1 AM_CORES_FRAME_HASH=1 " -- -DAMINDS_SMP_CORES=ON -DAMINDS_BOARD_HASH=ON "${R}"
accepted "W (forced-wait; R0542 A1: depth 32)" "smp=on smp-cores=on cores-fw=on cores-depth=32 -cores-k=on" "AM_CORES=1 AM_CORES_FORCE_WAIT=1 AM_CORES_FRAME_HASH=1 " -- -DAMINDS_SMP_CORES=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_CORES_FORCE_WAIT=ON "${R}"
accepted "K (tripwire; R0542 Part B)" "smp=on smp-cores=on -cores-fw=on cores-k=on -board-hash=on -cores-depth=32" "AM_CORES=1 AM_CORES_SWITCH=1 " -- -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON "${R}"
# [Amended by ADR-0085 A3 (R0558), RATIFIED by Francesco 2026-11-14 ("R0558: L1 c0, L2 5, A3 a"): the S1 option - its refusal and its accepted recipe]
refused "(R0558) CORES_K_PROBE without CORES_K_ALLP" "R0558: AMINDS_CORES_K_PROBE=ON needs AMINDS_CORES_K_ALLP=ON" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_CORES_K_PROBE=ON "${R}"
accepted "S1 (K all-P with the pace-wait; R0558 ADR-0085 A3)" "smp=on smp-cores=on -cores-fw=on cores-k=on cores-k-allp=on cores-k-probe=on -board-hash=on -cores-depth=32" "AM_CORES=1 AM_CORES_K_ALLP=1 AM_CORES_K_PROBE=1 AM_CORES_SWITCH=1 " -- -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON -DAMINDS_CORES_K_ALLP=ON -DAMINDS_CORES_K_PROBE=ON "${R}"
# [R0546 (ADR-0084 D8.2; SPEC 2.3): the flip-core refusals (14)-(20), part A's placeholder, and the two accepted recipes] [Gate 3 part B (B2): the
#  placeholder row is replaced by a third accepted recipe, F (the cut on)]
F="-DAMINDS_FLIP_CORE=ON"
refused "(14) FLIP_CORE without AMINDS_SMP" "R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP=ON" -DAMINDS_SMP=OFF ${F} -DAMINDS_FLIP_CAL=ON
refused "(15) FLIP_CORE without CORES or CAL" "R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP_CORES=ON or AMINDS_FLIP_CAL=ON" ${F} -DAMINDS_SMP_CORES=OFF "${R}"
refused "(16) FLIP_CORE with AMINDS_BOARD_HASH" "R0546: AMINDS_FLIP_CORE=ON with AMINDS_BOARD_HASH=ON is refused" ${F} -DAMINDS_SMP_CORES=ON -DAMINDS_BOARD_HASH=ON "${R}"
refused "(16) FLIP_CORE with AMINDS_CORES_K" "R0546: AMINDS_FLIP_CORE=ON with AMINDS_CORES_K=ON is refused" ${F} -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON "${R}"
refused "(16) FLIP_CORE with AMINDS_CORES_FORCE_WAIT (shadowed by (16) BOARD_HASH: W needs the hash)" "R0546: AMINDS_FLIP_CORE=ON with AMINDS_BOARD_HASH=ON is refused" ${F} -DAMINDS_SMP_CORES=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_CORES_FORCE_WAIT=ON "${R}"
refused "(16) FLIP_CORE with AMINDS_SMP_BARRIER (shadowed by (2), which fires first)" "R0542: AMINDS_SMP_CORES=ON with AMINDS_SMP_BARRIER=ON is refused" ${F} -DAMINDS_SMP_CORES=ON -DAMINDS_SMP_BARRIER=ON "${R}"
refused "(16) FLIP_CORE with AMINDS_SMP_BARRIER in the calibration image" "R0546: AMINDS_FLIP_CORE=ON with AMINDS_SMP_BARRIER=ON is refused" ${F} -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP_BARRIER=ON "${R}"
refused "(16) FLIP_CORE with AMINDS_SMP_FAULT_TEST in the calibration image" "R0546: AMINDS_FLIP_CORE=ON with AMINDS_SMP_FAULT_TEST=ON is refused" ${F} -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP_FAULT_TEST=ON
refused "(16) FLIP_CORE with AMINDS_SUBSTRATE_PROBE (shadowed by R0535's refusal, which fires first)" "R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused" ${F} -DAMINDS_FLIP_CAL=ON -DAMINDS_SUBSTRATE_PROBE=ON
refused "(16) FLIP_CORE with AMINDS_ENGINE_PROFILE" "R0546: AMINDS_FLIP_CORE=ON with AMINDS_ENGINE_PROFILE=ON is refused" ${F} -DAMINDS_FLIP_CAL=ON -DAMINDS_ENGINE_PROFILE=ON
refused "(16) FLIP_CORE with AMINDS_BRINGUP_STAGES" "R0546: AMINDS_FLIP_CORE=ON with AMINDS_BRINGUP_STAGES=ON is refused" ${F} -DAMINDS_SMP_CORES=ON -DAMINDS_BRINGUP_STAGES=ON "${R}"
refused "(16) FLIP_CORE with AMINDS_NO_MUSIC" "R0546: AMINDS_FLIP_CORE=ON with AMINDS_NO_MUSIC=ON is refused" ${F} -DAMINDS_SMP_CORES=ON -DAMINDS_NO_MUSIC=ON "${R}"
refused "(16) FLIP_CORE with AMINDS_VSYNC_ALIGN (calibration image; with CORES (13) fires first)" "R0546: AMINDS_FLIP_CORE=ON with AMINDS_VSYNC_ALIGN=ON is refused" ${F} -DAMINDS_FLIP_CAL=ON -DAMINDS_VSYNC_ALIGN=ON
refused "(17) FLIP_CUT without FLIP_CORE (R0546 Gate 5: the core typed off)" "R0546: AMINDS_FLIP_CUT=ON needs AMINDS_FLIP_CORE=ON" -DAMINDS_FLIP_CORE=OFF -DAMINDS_FLIP_CUT=ON "${R}"
refused "(18) FLIP_CUT without the ROM" "R0546: AMINDS_FLIP_CUT=ON needs AMINDS_KICKSTART_ROM" ${F} -DAMINDS_FLIP_CAL=ON -DAMINDS_FLIP_CUT=ON
refused "(19) FLIP_CUT with FLIP_CAL (with the ROM: (18) does not apply, (20)'s ROM refusal comes after)" "R0546: AMINDS_FLIP_CUT=ON with AMINDS_FLIP_CAL=ON is refused" ${F} -DAMINDS_SMP_CORES=OFF -DAMINDS_FLIP_CAL=ON -DAMINDS_FLIP_CUT=ON "${R}"
refused "(20) FLIP_CAL without FLIP_CORE" "R0546: AMINDS_FLIP_CAL=ON needs AMINDS_FLIP_CORE=ON" -DAMINDS_FLIP_CAL=ON
refused "(20) FLIP_CAL with the ROM" "R0546: AMINDS_FLIP_CAL=ON with AMINDS_KICKSTART_ROM is refused" ${F} -DAMINDS_SMP_CORES=OFF -DAMINDS_FLIP_CAL=ON "${R}"
refused "(20) FLIP_CAL with CORES (shadowed: without the ROM (8) fires first, with it (20)'s ROM refusal - this message is defence in depth)" "R0542: AMINDS_SMP_CORES=ON needs AMINDS_KICKSTART_ROM" ${F} -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CAL=ON
refused "(20) FLIP_CAL with CORES and the ROM (shadowed by (20)'s ROM refusal, which comes first)" "R0546: AMINDS_FLIP_CAL=ON with AMINDS_KICKSTART_ROM is refused" ${F} -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CAL=ON "${R}"
refused "(20) FLIP_CAL with AMINDS_BOARD_HASH (shadowed: R0522's 'needs the ROM' fires first; with the ROM, (16) - defence in depth)" "R0522: AMINDS_BOARD_HASH=ON needs AMINDS_KICKSTART_ROM" ${F} -DAMINDS_FLIP_CAL=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP=OFF
# [R0546 Gate 3 part B (B2): part A's placeholder refusal of AMINDS_FLIP_CUT is gone; its row becomes the accepted F recipe below]
accepted "M (the flip core in the cores Kickstart image, the measurement image's recipe; R0577: unchanged, no USB - S's term AMINDS_FLIP_CUT)" "smp=on smp-cores=on flip-core=on -flip-cut=on -flip-cal=on -cores-fw=on -cores-k=on -cores-depth=32 -usb-host=on" "AM_CORES=1 AM_CORES_FLIP=1 " -- ${F} -DAMINDS_FLIP_CUT=OFF "${R}"
accepted "F (the product image's recipe: the flip core with the cut at the marker; Gate 3 part B; R0577: the pair, ADR-0090 A6.1)" "smp=on smp-cores=on flip-core=on flip-cut=on -flip-cal=on -cores-fw=on -cores-k=on -cores-depth=32 usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on" "AM_CORES=1 AM_CORES_FLIP=1 AM_CORES_FLIP_CUT=1 AM_CORES_USB=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PAD=1 AM_CORES_USB_PTR=1 " -- ${F} -DAMINDS_FLIP_CUT=ON "${R}"
accepted "the default Kickstart image (R0546 Gate 5: the ROM alone computes the flip core and the cut ON, D8.5; R0577: and the four USB options and the drives, the pair, ADR-0090 A6.1)" "smp=on smp-cores=on flip-core=on flip-cut=on -flip-cal=on -cores-fw=on -cores-k=on -cores-depth=32 usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on" "AM_CORES=1 AM_CORES_FLIP=1 AM_CORES_FLIP_CUT=1 AM_CORES_USB=1 AM_CORES_USB_KBD=1 AM_CORES_USB_PAD=1 AM_CORES_USB_PTR=1 " -- "${R}"
accepted "cal (the calibration image's recipe)" "smp=on flip-core=on flip-cal=on -smp-cores=on -flip-cut=on" "AM_CORES_FLIP=1 AM_CORES_FLIP_CAL=1 " -- ${F} -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON
echo "check_cores_options: ${N} configurations, $([ "${FAIL}" -eq 0 ] && echo 'every one as declared' || echo 'FAILURES above')"
exit "${FAIL}"
