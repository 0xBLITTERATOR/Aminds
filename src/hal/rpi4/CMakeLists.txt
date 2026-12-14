# src/hal/rpi4/CMakeLists.txt
#
# Independent bare-metal build for the Raspberry Pi 4 (BCM2711) HAL
# bootstrap - R0123. Deliberately NOT part of the root CMakeLists.txt:
# it targets a freestanding AArch64 environment (no libc, no host OS)
# and needs its own cross-compilation toolchain file, configured as a
# completely separate CMake build directory from the host-side native
# build - see docs/adr/0008-bare-metal-bootstrap-hal-boundary.md. This
# keeps the existing host-side verify pipeline (every prior Release,
# R0001-R0122) at zero diff.
#
# Configure and build from the repository root:
#
#   cmake -B build-rpi4 -S src/hal/rpi4 \
#         -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake"
#
# (CMAKE_TOOLCHAIN_FILE must be an absolute path - CMake does not
# reliably resolve a relative one against the repository root here.)
#   cmake --build build-rpi4 --target verify
#
# Produces build-rpi4/kernel8.img - copy it, together with this
# directory's own config.txt, onto the target SD card's boot partition.

cmake_minimum_required(VERSION 3.20)
project(aminds_rpi4_bootstrap LANGUAGES C ASM)

if(NOT CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR
        "src/hal/rpi4 must be configured with "
        "-DCMAKE_TOOLCHAIN_FILE=tools/rpi4-baremetal.toolchain.cmake - "
        "it targets a freestanding AArch64 environment, not the host "
        "this cmake invocation is running on.")
endif()

# R0374: the C standard, pinned to match the host build.
#
# This is not tidiness. The root CMakeLists.txt sets CMAKE_C_STANDARD 17;
# this build set none, and GCC 15 defaults to C23. src/machine's 55,096
# lines were validated across 373 Releases as C17, and C23 is not a
# superset in practice - bool/true/false become keywords, an empty
# parameter list means (void), K&R declarations are gone. Compiling the
# model as a different language than the one every prior Release
# validated would have produced errors whose obvious "fix" was to edit
# src/machine, violating this campaign's zero-diff requirement for a
# reason that is not in the code at all.
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_compile_options(
    -Wall -Wextra -Werror
    -ffreestanding
    -fno-builtin
    -mgeneral-regs-only
)

# R0374: optimisation. This build had NO -O flag at all and does not
# default CMAKE_BUILD_TYPE, so it was -O0 - irrelevant for R0123's UART
# echo loop, decisive for a 55,096-line interpreter. R0363 measured -O0
# running the model 5.3x slower than -O3.
#
# R0435 (RTF-2): the R0374 §8 build reserve, SPENT. The Real-Time
# Fidelity Research measured the busy machine below real time at -O2
# (0.81×, session 4) and at 1.30× with -O3 -mcpu=cortex-a72 -flto
# (session 5), above the 1.25× criterion, golden byte-identical.
# Francesco authorised spending the one-shot reserve 2026-09-05
# (research/RealTime_Fidelity_Recovery/attribution.md §12). These flags
# are a §30.11 reproducibility property, and -mcpu binds the image to
# the Cortex-A72: a Pi 5 (Cortex-A76) image needs its own -mcpu
# (Roadmap §12's platform boundary in the build). -flto inlines the
# per-colour-clock path across translation units, which is where an
# instruction-bound loop (session 3: IPC 2.16, misses ~0) pays; it
# preserves tests/check_bus_discipline.sh's per-translation-unit sweep
# (the TUs still exist; only the link sees them together) and it makes
# three of check_rpi4_boot_image.sh's symbol checks vacuous by
# inlining, which that script now handles (R0435 D3).
add_compile_options(-O3 -mcpu=cortex-a72 -flto)
add_link_options(-O3 -mcpu=cortex-a72 -flto)

# Research instrument (Roadmap §6): the per-engine PMU cycle profile of
# am_chipset_tick - the datum E1's evaluation requires (E1 was opened on
# 2026-09-06 by RTF-3's pre-declared re-measure rule; research/
# Platform_Output_Cost/pmu_profile.md). OFF by default, and with it OFF the
# shipped kernel8.img is BYTE-IDENTICAL: the aminds/am_engine_profile.h
# macros in am_chipset.c expand to nothing and neither source below is
# linked. Build it in its OWN directory so build-rpi4 stays the shipped
# image:
#   cmake -B build-rpi4-pmu -S src/hal/rpi4 -DAMINDS_ENGINE_PROFILE=ON \
#         -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake"
#   cmake --build build-rpi4-pmu
option(AMINDS_ENGINE_PROFILE
       "Per-engine PMU cycle profile research build (not the shipped image)"
       OFF)
if(AMINDS_ENGINE_PROFILE)
    add_compile_definitions(AM_ENGINE_PROFILE)
endif()

# ------------------------------------------------------------------
# R0460 (ADR-0057, RATIFIED 2026-09-12) - the layout candidates.
#
# These options exist to BUILD THE SITTING'S MATRIX. None of them is a
# shipped configuration until the sitting's pre-declared rule chooses one
# (specs/image_layout_policy.md §4), and the release document records
# which was chosen and at what measured cost.
#
#   AMINDS_LAYOUT=default   C0: the toolchain's own 16/8/4, unchosen and
#                               today's build
#   AMINDS_LAYOUT=align64   C2: -falign-functions=64, the KNOWN-BAD
#                               calibration (-6.90 % measured 2026-09-12)
#   AMINDS_LAYOUT=pin       C4: -ffunction-sections plus link.ld's pinned
#                               hot path, asserted by
#                               tools/check_layout_pin.sh
#   AMINDS_NO_MUSIC=ON      C5: C4's tree with R0459's music stage removed
#                               - a PERTURBATION PROBE, never a shipped
#                               configuration: it is how the sitting asks
#                               whether the pin survives unrelated code
#                               landing among the non-pinned text, which is
#                               the event that cost 6 % when the stage was
#                               added.
# ------------------------------------------------------------------
set(AMINDS_LAYOUT "default" CACHE STRING
    "R0460 layout candidate: default (C0), align64 (C2) or pin (C4)")
set_property(CACHE AMINDS_LAYOUT PROPERTY STRINGS default align64 pin)
option(AMINDS_NO_MUSIC
       "R0460 candidate C5: build without R0459's music stage (a perturbation probe, not a shipped configuration)"
       OFF)

if(AMINDS_LAYOUT STREQUAL "align64")
    add_compile_options(-falign-functions=64)
elseif(AMINDS_LAYOUT STREQUAL "pin")
    # -ffunction-sections must reach the LINK step as well: with -flto the
    # code is generated there, so a compile-only flag produces no
    # per-function sections at all and the link script's patterns match
    # nothing. The build-time assertion caught exactly that on the first
    # attempt (2026-09-12) - which is the whole reason it exists.
    add_compile_options(-ffunction-sections)
    add_link_options(-ffunction-sections)
    add_compile_definitions(AMINDS_LAYOUT_PIN)
elseif(NOT AMINDS_LAYOUT STREQUAL "default")
    message(FATAL_ERROR
        "AMINDS_LAYOUT=${AMINDS_LAYOUT} is not a candidate: use default, align64 or pin")
endif()
if(AMINDS_NO_MUSIC)
    add_compile_definitions(AMINDS_NO_MUSIC)
endif()
message(STATUS "R0460 layout candidate: ${AMINDS_LAYOUT}, music stage: ${AMINDS_NO_MUSIC}")

# ------------------------------------------------------------------
# R0497, by Francesco's instruction (2026-09-24): "dal prossimo test
# riduci al minimo le evidenze di boot ... per contenere i tempi dei test
# su RPi4". The bring-up stages (R0375's timed guest, R0436's bands,
# R0438's tone, R0447's scale, R0459's music) and R0374's full register
# tables are BUILT OUT unless asked for: a bench image prints its banner,
# the [BOOT] markers, R0374's one verdict line and the DMA-mask line, then
# runs its stage. OFF is the default for every image; ON restores the
# 2026-09-23 boot exactly (the stage is a build, never a runtime switch,
# so the image's banner says which it is).
# ------------------------------------------------------------------
option(AMINDS_VSYNC_PROBE
    "R0510-B Gate 0: time ten 'set vsync' firmware calls at boot and print them (one UART line; nothing acts on it)" OFF)
if(AMINDS_VSYNC_PROBE)
    add_compile_definitions(AMINDS_VSYNC_PROBE=1)
endif()

# ------------------------------------------------------------------
# R0534 (SMP Substrate; specs/substrate_probe.md 2.4) - THE SUBSTRATE PROBE: a
# read-only look at the firmware's state on core 0, at EL2, before boot.S
# writes anything (Francesco's answers, 2026-10-08: Q2 yes, no new ADR; the
# one-paragraph note goes to ADR-0008 at the freeze). OFF by default, and with
# it OFF the shipped images are BYTE-IDENTICAL: no definition, no source, no
# banner text (tests/check_substrate_probe.sh R6, R7 and
# releases/R0534_Substrate_Probe/tests/host/offbuild_identity.sh).
#
# AMINDS_SUBSTRATE_PROBE_SKIP names, joined by `;`, the reads the image leaves
# out (cpuectlr;cpuactlr;l2ctlr;cbar;gicd;gicc;cptr;cpacr): the rebuild after a
# sitting that hung at a marker (spec 4). The probe image is the plain image
# built with the option ON, e.g.
#   cmake -B build-r0534-probe-rpi4 -S src/hal/rpi4 -DAMINDS_SUBSTRATE_PROBE=ON \
#         -DAMINDS_IMAGE_NAME=r0534-probe \
#         -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake"
# ------------------------------------------------------------------
option(AMINDS_SUBSTRATE_PROBE
    "R0534: print the firmware's state on core 0 at EL2 before the boot proper (read-only; OFF = byte-identical)" OFF)
set(AMINDS_SUBSTRATE_PROBE_SKIP "" CACHE STRING
    "R0534: reads the probe leaves out, joined by ';': cpuectlr;cpuactlr;l2ctlr;cbar;gicd;gicc;cptr;cpacr (only with the probe ON)")
if(AMINDS_SUBSTRATE_PROBE)
    add_compile_definitions(AMINDS_SUBSTRATE_PROBE=1)
    set(_sp_skip_names cpuectlr cpuactlr l2ctlr cbar gicd gicc cptr cpacr)
    set(_sp_skip_joined "")
    foreach(_sp_tok IN LISTS AMINDS_SUBSTRATE_PROBE_SKIP)
        if(NOT _sp_tok IN_LIST _sp_skip_names)
            message(FATAL_ERROR
                "R0534: AMINDS_SUBSTRATE_PROBE_SKIP token '${_sp_tok}' is not one of: ${_sp_skip_names}")
        endif()
        string(TOUPPER "${_sp_tok}" _sp_tok_up)
        add_compile_definitions(AM_SP_SKIP_${_sp_tok_up}=1)
        if(_sp_skip_joined STREQUAL "")
            set(_sp_skip_joined "${_sp_tok}")
        else()
            string(APPEND _sp_skip_joined ",${_sp_tok}")
        endif()
    endforeach()
elseif(AMINDS_SUBSTRATE_PROBE_SKIP)
    # a stale skip list must not silently do nothing
    message(FATAL_ERROR
        "R0534: AMINDS_SUBSTRATE_PROBE_SKIP='${AMINDS_SUBSTRATE_PROBE_SKIP}' is set while AMINDS_SUBSTRATE_PROBE is OFF - "
        "turn the probe ON or clear the skip list (a stale skip must not silently do nothing).")
endif()
message(STATUS "R0534 substrate probe: ${AMINDS_SUBSTRATE_PROBE}")

# ------------------------------------------------------------------
# R0535 (SMP Substrate; ADR-0074, RATIFIED by Francesco 2026-10-09;
# releases/R0535_Secondary_Release/specs/secondary_release.md 2.7) - THE
# SECONDARY RELEASE: core 0 releases cores 1-3 from the firmware's spin table
# into an idle loop with their own EL2 configuration, vectors, stacks and
# FP/SIMD (Francesco's Q1 (A): special kernels only). R0539 (ADR-0078 D1,
# RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo") flipped the
# default to ON: every board image carries the substrate unless it is built with -DAMINDS_SMP=OFF, and with it
# OFF the images are BYTE-IDENTICAL to the pre-flip ones (no definition, no
# source, no banner text, no boot.S hunk: releases/R0539_SMP_Flip/tests/host/
# offbuild_identity.sh; tests/check_smp_release.sh R7, R8, R18).
#
# AMINDS_SMP_FAULT_TEST is the sitting-only image (Q4) in which core 2 makes a
# bad load and core 3 executes hvc. Refused without AMINDS_SMP (a stale option
# must not silently do nothing). AMINDS_SMP is refused with the substrate probe
# (m9: the probe clears .bss again at EL2; a combination nobody sits is not
# offered) and, in the board-hash block below, with AMINDS_BOARD_HASH: the hash
# and probe images are built with an explicit -DAMINDS_SMP=OFF (ADR-0078 D2).
# ------------------------------------------------------------------
option(AMINDS_SMP "R0535 (ADR-0074), default ON since R0539 (ADR-0078 D1): release cores 1-3 into an idle loop with their own stacks, vectors and FP/SIMD, and enable core 0's FP/SIMD (OFF = the pre-R0539 images, byte for byte; the hash and probe images need OFF)" ON)
option(AMINDS_SMP_FAULT_TEST "R0535 (ADR-0074 D8.4): the sitting-only image in which core 2 makes a bad load and core 3 executes hvc (needs AMINDS_SMP)" OFF)
if(AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SMP)
    message(FATAL_ERROR "R0535: AMINDS_SMP_FAULT_TEST=ON needs AMINDS_SMP=ON - the fault test lives in the secondary path (a stale option must not silently do nothing).")
endif()
if(AMINDS_SMP AND AMINDS_SUBSTRATE_PROBE)
    message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused - the probe clears .bss again at EL2 and is not a sitting configuration; the two instruments are not combined (No Magic: a combination nobody sits is not offered). R0539: AMINDS_SMP defaults to ON - build the probe image with -DAMINDS_SMP=OFF")
endif()
if(AMINDS_SMP)
    add_compile_definitions(AMINDS_SMP=1)
    if(AMINDS_SMP_FAULT_TEST)
        add_compile_definitions(AMINDS_SMP_FAULT_TEST=1)
    endif()
endif()
message(STATUS "R0535 secondary release: ${AMINDS_SMP}, fault test: ${AMINDS_SMP_FAULT_TEST}")

# ------------------------------------------------------------------
# R0583 (ADR-0094 D3, RATIFIED by Francesco 2026-12-08, "a: assembly, forma B (Recommended)", "a: ratifico (Recommended)"; specs/neon_paths.md
# revision 4, NP-5.4-NP-5.7) - THE NEON KERNELS IN THE IMAGE. src/machine/am_den_neon.S and am_pa_neon.S (hand-written AArch64, integer
# Advanced SIMD only) are assembled into the image and AM_SIMD_NEON is defined for it, so am_denise.c and am_paula.c call them; every C unit
# keeps -mgeneral-regs-only (his R0533 Q3 unchanged). THE KERNELS FOLLOW AMINDS_SMP (NP-5.6, Gate 2 round 3): an AMINDS_SMP image opens FP/SIMD
# on every core (boot.S, smp_entry.S: FPEN), an AMINDS_SMP=OFF image never configures CPACR_EL1, so there the kernels would trap. The option
# is therefore a cache STRING with three values: AUTO (the default) follows AMINDS_SMP at EVERY configure; ON asks for the kernels and is
# REFUSED without AMINDS_SMP (a stale option must not silently do nothing); OFF builds the scalar text. tests/check_cores_default.sh CD2's
# -DAMINDS_SMP=OFF rows therefore configure unedited (AUTO -> OFF). The image says which it is: the banner token " simd=neon" below and the
# configure line "R0583 simd: ON/OFF"; tools/check_rpi4_boot_image.sh judges it by that token (verify passes the expectation).
set(AMINDS_SIMD_NEON "AUTO" CACHE STRING "R0583 (ADR-0094): the NEON kernels in the image - AUTO (default: follow AMINDS_SMP), ON (refused without AMINDS_SMP), OFF (the scalar text)")
set_property(CACHE AMINDS_SIMD_NEON PROPERTY STRINGS AUTO ON OFF)
if(AMINDS_SIMD_NEON STREQUAL "AUTO")
    if(AMINDS_SMP)
        set(R0583_SIMD_NEON ON)
    else()
        set(R0583_SIMD_NEON OFF)
    endif()
elseif(AMINDS_SIMD_NEON STREQUAL "ON")
    if(NOT AMINDS_SMP)
        message(FATAL_ERROR "R0583: AMINDS_SIMD_NEON=ON needs AMINDS_SMP=ON - an AMINDS_SMP=OFF image never enables FP/SIMD on core 0, so the kernels would trap (a stale option must not silently do nothing). Configure with -DAMINDS_SIMD_NEON=AUTO (the default) or OFF")
    endif()
    set(R0583_SIMD_NEON ON)
elseif(AMINDS_SIMD_NEON STREQUAL "OFF")
    set(R0583_SIMD_NEON OFF)
else()
    message(FATAL_ERROR "R0583: AMINDS_SIMD_NEON must be AUTO, ON or OFF (got '${AMINDS_SIMD_NEON}')")
endif()
message(STATUS "R0583 simd: ${R0583_SIMD_NEON}")

# ------------------------------------------------------------------
# R0536 (SMP Substrate; ADR-0075 D1) - THE BARRIER INSTRUMENT: the cross-core barrier
# primitive and its in-image measurement (a boot micro-benchmark and a shadow barrier
# at every line boundary of the Kickstart stage). OFF by default; with it OFF every
# image is byte-identical to the base, K-SMP and K-SMP-FAULT included. Refused without
# AMINDS_SMP (the workers are R0535's), without the Kickstart stage (the hook is in
# it), with the fault test (a core that faults on purpose is not a barrier worker) and
# - through AMINDS_SMP's own refusal - with the board hash.
# ------------------------------------------------------------------
option(AMINDS_SMP_BARRIER "R0536 (ADR-0075): the cross-core barrier and its in-image instrument (needs AMINDS_SMP and AMINDS_KICKSTART_ROM; OFF = byte-identical images)" OFF)
if(AMINDS_SMP_BARRIER AND NOT AMINDS_SMP)
    message(FATAL_ERROR "R0536: AMINDS_SMP_BARRIER=ON needs AMINDS_SMP=ON - the workers are R0535's (a stale option must not silently do nothing).")
endif()
if(AMINDS_SMP_BARRIER AND AMINDS_SMP_FAULT_TEST)
    message(FATAL_ERROR "R0536: AMINDS_SMP_BARRIER=ON with AMINDS_SMP_FAULT_TEST=ON is refused - cores 2 and 3 fault on purpose there; a combination nobody sits is not offered.")
endif()
if(AMINDS_SMP_BARRIER)
    add_compile_definitions(AMINDS_SMP_BARRIER=1)
endif()
message(STATUS "R0536 barrier instrument: ${AMINDS_SMP_BARRIER}")

# ------------------------------------------------------------------
# R0542 (Components on Cores; ADR-0081 D6, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
# ADR-0080 D2.4 as amended) - DENISE'S REPLAY ON CORE 1, THE BOARD HALF. Three options, all OFF by default; with all three OFF every image is
# BYTE-IDENTICAL to the base (releases/R0541_Denise_Core1/tests/host/offbuild_identity.sh, the eight default images). Their thirteen
# refusals are below the board-hash block, where AMINDS_KICKSTART_ROM and AMINDS_BOARD_HASH are settled; the lift of refusal (11) is in
# that block. The images (ADR-0081 D6.4): C = SMP_CORES + ROM (built and scanned, not sat); H = BOARD_HASH + SMP_CORES (sitting (b) boots
# 1-2); W = H + CORES_FORCE_WAIT (boots 3-4); K = SMP_CORES + CORES_K (sitting (c), R0542 Part B).
# ------------------------------------------------------------------
# R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D8.5 and Amends row 9: the fifteenth term of the condition below, NOT AMINDS_FLIP_CAL - the
# calibration image (no machine, refused with the ROM) is a deny term of this default (rule CD7, ADR-0082 D1.6); with the option OFF, its default,
# the condition computes what it computed before, so every image is what it was.
# R0543 (ADR-0082 D1, D2, RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco.")) - THE DEFAULT IS COMPUTED, ONCE, AT THE OPTION'S FIRST CONFIGURE:
# ON only for the shipped configuration (the Kickstart image with the substrate on and none of the research, instrument or bench options
# below), OFF for every other, so that every image but the shipped one, and every refusal, is what it was. -DAMINDS_SMP_CORES=OFF is the
# pre-flip image, byte for byte. A build directory keeps the value it first computed (CMake caches an option): use a fresh, named directory.
set(_aminds_cores_default OFF)
if(AMINDS_SMP AND AMINDS_KICKSTART_ROM AND AMINDS_LAYOUT STREQUAL "default"
   AND NOT AMINDS_SMP_BARRIER AND NOT AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SUBSTRATE_PROBE AND NOT AMINDS_ENGINE_PROFILE
   AND NOT AMINDS_VSYNC_ALIGN AND NOT AMINDS_BOARD_HASH AND NOT AMINDS_CORES_K AND NOT AMINDS_CORES_FORCE_WAIT
   AND NOT AMINDS_NO_MUSIC AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_FLIP_CAL)
    set(_aminds_cores_default ON)
endif()
option(AMINDS_SMP_CORES "R0542 (ADR-0081 D6), default ON for the shipped configuration since R0543 (ADR-0082 D1): Denise's replay on core 1 - the machine built with AM_CORES, core 1 running the worker (needs AMINDS_SMP and AMINDS_KICKSTART_ROM; -DAMINDS_SMP_CORES=OFF = the pre-R0543 image, byte for byte)" ${_aminds_cores_default})
option(AMINDS_CORES_K "R0542 (ADR-0081 D6, D10): the tripwire image's instrument - the class switch, the PMU pair on core 1, the [CK] lines (needs AMINDS_SMP_CORES and AMINDS_KICKSTART_ROM; refused with AMINDS_BOARD_HASH)" OFF)
option(AMINDS_CORES_K_ALLP "R0555 (ADR-0085 D8.2): the K image with every interval P - no P -> S switch (research and acceptance only: needs AMINDS_CORES_K, so it is refused with the shipped options, which refuse K)" OFF)
option(AMINDS_CORES_K_PROBE "R0558 (ADR-0085 Amendment A3 S1, RATIFIED 2026-11-14): the S1 research image - the all-P K image with the pace-wait counted (pw), the worst interval's field (tmaxf) and the intervals over B (nb), and core 0's counter 1 = L2D_CACHE_REFILL (research only: needs AMINDS_CORES_K_ALLP, so it is refused with the shipped options)" OFF)
option(AMINDS_CORES_FORCE_WAIT "R0542 (ADR-0081 D13): the forced-wait image - a fixed-LFSR delay of lfsr % 4,697 ticks before each step call on core 1, and (R0542 A1, ADR-0081 Amendment A1 D18-D19) the hold before it and a working depth of 32 (needs AMINDS_SMP_CORES and AMINDS_BOARD_HASH; refused with AMINDS_CORES_K)" OFF)

# R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D8.1-D8.4; specs/flip_core.md 2.2) - THE FLIP CORE. Three options, all
# OFF through Gate 3 (D8.4: with all three OFF every image is byte-identical to the base, the shipped Kickstart image included); the macros begin
# AM_CORES (D8.1: tests/r0542_frozen_view.py resolves the AM_CORES* conditionals OFF for the frozen checks). Their refusals, (14)-(20), follow
# R0542's thirteen below; the banner tokens sit after smp-cores=on's place.
# R0546 GATE 5, THE FREEZE (ADR-0084 D8.5, ADR-0082 D3's rule; sitting (b2) of 2026-10-31 read row 10, PASS, with Francesco's statement that
# picture and sound were as usual, releases/R0546_Flip_Core/docs/gate4_sitting_b2.md) - THE FLIP CORE'S DEFAULT, COMPUTED AT THE OPTION'S FIRST CONFIGURE
# (once, as R0543's above): AMINDS_FLIP_CORE defaults to ON iff the cores default above is ON (ADR-0082 D1's predicate) AND the effective AMINDS_SMP_CORES is ON
# AND AMINDS_FLIP_CAL is OFF - the shipped image only; AMINDS_FLIP_CUT defaults to ON iff that default is ON and the core is (so the
# calibration recipe, which has no ROM, and -DAMINDS_FLIP_CORE=OFF alone both leave it OFF). Every other image (H, W, K, the bench variants,
# -DAMINDS_SMP_CORES=ON with -DAMINDS_VSYNC_PROBE=ON, the plain and research images) computes OFF and is what it was. -DAMINDS_FLIP_CORE=OFF is
# the pre-flip shipped image (R0543's image C), byte for byte. A build directory keeps the value it first computed: use a fresh, named directory.
set(_aminds_flip_default OFF)
if(_aminds_cores_default AND AMINDS_SMP_CORES AND NOT AMINDS_FLIP_CAL)
    set(_aminds_flip_default ON)
endif()
option(AMINDS_FLIP_CORE "R0546 (ADR-0084 D1, D3, D4): the flip worker on core 2, the cells, the N buffers and core 0's publication (AM_CORES_FLIP; needs AMINDS_SMP and AMINDS_SMP_CORES or AMINDS_FLIP_CAL; default ON for the shipped configuration since R0546's freeze, D8.5; -DAMINDS_FLIP_CORE=OFF = the pre-R0546 image, byte for byte)" ${_aminds_flip_default})
set(_aminds_flip_cut_default OFF)
if(_aminds_flip_default AND AMINDS_FLIP_CORE)
    set(_aminds_flip_cut_default ON)
endif()
option(AMINDS_FLIP_CUT "R0546 (ADR-0084 D6): the buffer switch at the field marker (AM_CORES_FLIP_CUT; needs AMINDS_FLIP_CORE and AMINDS_KICKSTART_ROM; default ON iff the flip core's computed default is ON and the core is, D8.5)" ${_aminds_flip_cut_default})
# R0562 (Francesco's "R0562: Q1 a; Q2 a; Q3 a", 2026-11-15, Q2 a; releases/R0562_Core0_HAL/specs/core0_probe.md section 2): THE CORE-0 PROBE - PMCCNTR_EL0 brackets around nine pieces of core 0's work, per 5 s window, on the
# flip-core image. OFF by default, NOT a term of the cores default's condition above (the image it measures is the shipped configuration plus the probe) and never set ON by any computed default; with it OFF every
# image is what it was, byte for byte (releases/R0562_Core0_HAL/tests/target/build_r0562_images.sh proves it). Refusals R0562-1..5 are below the flip core's own.
option(AMINDS_CORE0_PROBE "R0562 (his Q2 a): the core-0 probe - PMCCNTR_EL0 brackets around the clean, the draw, Paula's sink, the drain, the present glue and the main loop, printed per 5 s window as [C0P] lines (research only; needs the flip-core image: AMINDS_FLIP_CORE and AMINDS_FLIP_CUT and the ROM; refused with AMINDS_BOARD_HASH and AMINDS_CORES_K; default OFF)" OFF)
# R0589 (ADR-0095 D1, D3, D6, RATIFIED by Francesco 2026-12-14, "a: ratifico (Recommended)"; releases/R0589_Unpaced_Capacity/specs/unpaced_capacity.md revision 2, AU-1): THE UNPACED
# IMAGE - the governor's wait removed and nothing else (main.c gov_field_at, under #ifdef AM_CORES_UNPACED), the instrument of clause K's reading (ADR-0083 D1.8: recorded, no bar).
# ADDED to the shipped configuration, never part of it: OFF by default, NOT a term of any computed default above or below, never set ON; with it OFF every image is what it was,
# byte for byte (releases/R0589_Unpaced_Capacity/tests/host/build_identity_r0589.sh). It is never delivered as shipped (check_not_shipped_r0589.sh, register row R-UNP-DELIVERY).
# Its ONE refusal, closed world (AU-2), is after the board-hash option, where every input is declared.
option(AMINDS_UNPACED "R0589 (ADR-0095): the unpaced image - the governor's wait removed (AM_CORES_UNPACED), the K reading's instrument; only the shipped configuration plus this option (one closed-world refusal) under a name r<NNNN>-u-<title>; never shipped; default OFF" OFF)
# R0564 (ADR-0086 D8.1-D8.4, RATIFIED by Francesco 2026-11-17, Question 10 (a); spec 9): the disk menu. ON by default for every Kickstart-ROM
# image except the calibration image (the hash image carries it, D8.3; the calibration image has none, D8.4). The default is computed at the
# first configure, as R0543's and R0546's are: a build directory keeps the value it first computed, so use a fresh, named directory.
set(_aminds_menu_default OFF)
if(AMINDS_KICKSTART_ROM AND NOT AMINDS_FLIP_CAL)
    set(_aminds_menu_default ON)
endif()
option(AMINDS_DISK_MENU "R0564 (ADR-0086): the F12 disk menu - the menu unit and its calls from kbd_input.c, the font, the panel, the sink switch at the latch (ADR-0086 A1), the driver's request take; ON by default for every Kickstart-ROM image except the calibration image; OFF is NOT byte-identical to the base image (ADR-0086 D8.2)" ${_aminds_menu_default})
# R0567 (ADR-0089 D2, RATIFIED by Francesco 2026-11-23, "a: ratifico (D1 a) (Recommended)"; spec 2): the USB board probe. OFF by default and never set ON
# by any computed default; with it OFF every image is what it was, byte for byte (releases/R0567_USB_Board_Probe/tests/host/build_identity_r0567.sh).
# Refusals R0567-1..5 are below R0564's.
option(AMINDS_USB_PROBE "R0567 (ADR-0089): the USB board probe - on core 0 at initialisation, the BCM2711 PCIe root complex, the VL805 notify, the xHCI registers and one command round trip, every result printed as [USBP] lines; research only (needs AMINDS_FLIP_CORE and AMINDS_KICKSTART_ROM; OFF = byte-identical images)" OFF)
# R0568 (ADR-0090 D2 with Amendment A1, RATIFIED by Francesco 2026-11-23 and 2026-11-24, "a: ratifico (Recommended)"; spec revision 5, 2): the USB host
# on core 3. Refusals R0568-1..6 are below R0567's.
# R0577 (ADR-0090 Amendment A6.1, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; specs/usb_default_switch.md DS-3.1..3.4) - THE SHIPPED IMAGE SWITCHES TO USB: the four USB options take a
# default COMPUTED ONCE, at the option's first configure, as every default above. `_aminds_usb_default` (the predicate S) is ON iff the drives' thirteen terms below hold with AMINDS_FLIP_CORE and
# AMINDS_FLIP_CUT (their effective values) after the layout, and AMINDS_BOARD_HASH, AMINDS_CORE0_PROBE and AMINDS_USB_PROBE are OFF: the shipped configuration only. Every other image (the hash images,
# the probes, K, the pre-flip image C, the M image without the cut, the calibration, bench, research and no-ROM images) computes OFF and is what it was. -DAMINDS_USB_HOST=OFF is the RP2040 image (the
# chain below turns the keyboard, the mouse and the pads OFF with it). A typed OFF of a feature of the shipped configuration (-DAMINDS_DISK_MENU=OFF, -DAMINDS_EXT_DRIVES=OFF) keeps the USB host: its
# UART form adds -DAMINDS_USB_HOST=OFF. A BUILD DIRECTORY CONFIGURED BEFORE P6 keeps AMINDS_USB_HOST=OFF in its cache and keeps building the RP2040 image: use a fresh, named directory.
set(_aminds_usb_default OFF)
if(AMINDS_KICKSTART_ROM AND AMINDS_LAYOUT STREQUAL "default" AND AMINDS_FLIP_CORE AND AMINDS_FLIP_CUT AND NOT AMINDS_FLIP_CAL
   AND NOT AMINDS_SMP_BARRIER AND NOT AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SUBSTRATE_PROBE AND NOT AMINDS_ENGINE_PROFILE
   AND NOT AMINDS_VSYNC_ALIGN AND NOT AMINDS_CORES_K AND NOT AMINDS_CORES_FORCE_WAIT AND NOT AMINDS_NO_MUSIC
   AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_BOARD_HASH AND NOT AMINDS_CORE0_PROBE AND NOT AMINDS_USB_PROBE)
    set(_aminds_usb_default ON)
endif()
option(AMINDS_USB_HOST "R0568 (ADR-0090): the USB host on core 3 - core 0 brings up PCIe and the VL805 at initialisation, core 3 runs the xHCI, the internal hub and enumeration, polled on its own event stream; default ON for the shipped configuration since R0577 (ADR-0090 A6.1); needs AMINDS_FLIP_CORE (or the cores hash image, A6.2) and AMINDS_KICKSTART_ROM; -DAMINDS_USB_HOST=OFF = the RP2040 image" ${_aminds_usb_default})
# R0573 (ADR-0093, RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)"; spec KB-3): the USB keyboard - the virtual keyboard MCU on core 3 (the six portable units) and the virtual wire to core 0's drain,
# in place of the UART path (one input source per image, ADR-0034 A2/A5); needs AMINDS_USB_HOST. [R0577 (ADR-0090 A6.1, DS-3.3): its default is computed, ON iff S and the effective AMINDS_USB_HOST.]
set(_aminds_usb_kbd_default OFF)
if(_aminds_usb_default AND AMINDS_USB_HOST)
    set(_aminds_usb_kbd_default ON)
endif()
option(AMINDS_USB_KBD "R0573 (ADR-0093): the USB keyboard on core 3 and the virtual wire to core 0 (needs AMINDS_USB_HOST; default ON with the host's computed default since R0577, ADR-0090 A6.1)" ${_aminds_usb_kbd_default})
# R0574 (ADR-0090 Amendment A4, ADR-0093 Amendment A1, RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)"; N-3 2026-11-29; spec MJ-3): the USB mouse and joystick - the pointing and switch halves of the virtual
# MCU on core 3 (the converter and the pad decoder) on R0573's virtual wire; needs AMINDS_USB_KBD (and so AMINDS_USB_HOST). [R0577 (ADR-0090 A6.1, DS-3.3): its default is computed, ON iff S and the effective
# AMINDS_USB_KBD.]
set(_aminds_usb_ptr_default OFF)
if(_aminds_usb_default AND AMINDS_USB_KBD)
    set(_aminds_usb_ptr_default ON)
endif()
option(AMINDS_USB_PTR "R0574 (ADR-0090 A4, ADR-0093 A1): the USB mouse and the Competition Pro joystick on core 3 and the virtual wire (needs AMINDS_USB_KBD; default ON with the keyboard's computed default since R0577, ADR-0090 A6.1)" ${_aminds_usb_ptr_default})
# R0576 (ADR-0090 Amendment A5, ADR-0093 Amendment A2, RATIFIED by Francesco 2026-11-30, "a: ratifico (Recommended)"; spec OP-3): every standard USB HID joystick and gamepad - the report descriptor
# selected on core 3 (am_hid_select, Pi-only) and walked by the shared walk into a pad slot, several pads OR-summed onto the one switch word; a SEPARATE option so that R0574's candidate stays
# reproducible byte for byte (OP-3.3); needs AMINDS_USB_PTR. [R0577 (ADR-0090 A6.1, DS-3.3): its default is computed, ON iff S and the effective AMINDS_USB_PTR.]
set(_aminds_usb_pad_default OFF)
if(_aminds_usb_default AND AMINDS_USB_PTR)
    set(_aminds_usb_pad_default ON)
endif()
option(AMINDS_USB_PAD "R0576 (ADR-0090 A5, ADR-0093 A2): every standard USB HID joystick and gamepad on core 3, OR-summed on the second port (needs AMINDS_USB_PTR; default ON with the pointing option's computed default since R0577, ADR-0090 A6.1)" ${_aminds_usb_pad_default})
# R0578 (ADR-0090 Amendment A7, ADR-0093 Amendment A3, ADR-0034 Amendment A3, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"; spec TP-3.1 - TP-3.4): TWO USB JOYSTICKS AS
# TWO PLAYERS - the first device mounted is player 1 on the second port, the second is player 2 on the first port while no mouse is mounted. Its default is computed like R0577's chain: ON iff
# S and the effective AMINDS_USB_PAD (so -DAMINDS_USB_HOST=OFF, the RP2040 image, turns it off through the chain; -DAMINDS_USB_PAD2=OFF gives R0577's shipped image).
set(_aminds_usb_pad2_default OFF)
if(_aminds_usb_default AND AMINDS_USB_PAD)
    set(_aminds_usb_pad2_default ON)
endif()
option(AMINDS_USB_PAD2 "R0578 (ADR-0090 A7, ADR-0093 A3, ADR-0034 A3): two USB joysticks as two players, the second on the first port while no mouse is mounted (needs AMINDS_USB_PAD; default ON with the pad option's computed default)" ${_aminds_usb_pad2_default})
option(AMINDS_FLIP_CAL "R0546 (ADR-0084 D9): the calibration image of sitting (a) - no machine (AM_CORES_FLIP_CAL; needs AMINDS_FLIP_CORE; refused with AMINDS_KICKSTART_ROM, AMINDS_SMP_CORES, AMINDS_BOARD_HASH)" OFF)
# R0572 (ADR-0091 Amendment A1.2, RATIFIED by Francesco 2026-11-25, "a: ratifico (Recommended)"; spec 9.1; his R0570 M1 b and the Roadmap's P3 row "the shipped image
# switched"): THE COMPUTED DEFAULT OF AMINDS_EXT_DRIVES, ON where SMP_CORES's own research and bench deny terms (above) leave it on, and nothing else: the shipped
# image F and the board-hash image H carry the drives; the calibration image and every research or bench image do not. [R0577 (ADR-0091 Amendment A2, RATIFIED by
# Francesco 2026-12-01): the fourteenth term, NOT AMINDS_USB_HOST, is gone with R0572-1 - the shipped image is the pair, the USB host with the drives (A2.1, A2.2).]
# AMINDS_SMP is NOT a term (AM_EXT_DRIVES and AM_CORES are independent,
# ADR-0091 D3.3); AMINDS_BOARD_HASH is NOT a deny term (the acceptance's DF1 row needs H with the drives); AMINDS_CORE0_PROBE and AMINDS_USB_PROBE are not deny terms
# (their images are the shipped configuration plus the probe). Computed ONCE, at the option's first configure: a build directory keeps the value it first computed, so
# every image of the sitting is built in a fresh, named directory. DECLARED ABOVE THE FREEZE OF `_img_cfg` (the add_compile_definitions below), as the comment there
# warns. -DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF is the UART image without the drives (ADR-0091 A2.3).
set(_aminds_xd_default OFF)
if(AMINDS_KICKSTART_ROM AND AMINDS_LAYOUT STREQUAL "default" AND NOT AMINDS_FLIP_CAL
   AND NOT AMINDS_SMP_BARRIER AND NOT AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SUBSTRATE_PROBE AND NOT AMINDS_ENGINE_PROFILE
   AND NOT AMINDS_VSYNC_ALIGN AND NOT AMINDS_CORES_K AND NOT AMINDS_CORES_FORCE_WAIT AND NOT AMINDS_NO_MUSIC
   AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE)
    set(_aminds_xd_default ON)
endif()
option(AMINDS_EXT_DRIVES "R0570 (ADR-0091 D3.4), default computed since R0572 (ADR-0091 A1.2): DF1-DF3 as machine profiles in the machine, the F12 menu's tabs and the drive light (AM_EXT_DRIVES on every unit); ON for the shipped configuration, OFF = the image without the drives (with -DAMINDS_USB_HOST=OFF, the UART one: ADR-0091 A2.3)" ${_aminds_xd_default})

# R0510-B: the vblank-aligned deferred flip. WITHDRAWN AS DEFAULT after the
# 2026-10-02 sitting (release document: every resync waited a whole period,
# flips late by up to a field across long machine steps, ratio 98, audio lead
# -767 ms). OFF = immediate flips (R0510-A behaviour). Kept for a redesign.
option(AMINDS_VSYNC_ALIGN
    "R0510-B: defer each field's flip to the predicted vertical sync (withdrawn default; OFF = immediate flips)"
    OFF)
if(AMINDS_VSYNC_ALIGN)
    add_compile_definitions(AMINDS_VSYNC_ALIGN=1)
endif()

# R0510-B: how early before the predicted vertical sync the deferred flip
# is issued (microseconds). 0 = at the predicted vsync. Only with
# AMINDS_VSYNC_ALIGN=ON.
set(AMINDS_VSYNC_LEAD_US "0" CACHE STRING
    "R0510-B: issue the vblank-aligned flip this many us before the predicted vsync")
add_compile_definitions(AMINDS_VSYNC_LEAD_US=${AMINDS_VSYNC_LEAD_US}u)

option(AMINDS_BRINGUP_STAGES
       "R0497: build the bring-up stages (R0375/R0436/R0438/R0447/R0459) into the image"
       OFF)
if(AMINDS_BRINGUP_STAGES)
    add_compile_definitions(AMINDS_BRINGUP_STAGES)
endif()
message(STATUS "R0497 bring-up stages: ${AMINDS_BRINGUP_STAGES}")

# ------------------------------------------------------------------
# R0460, by Francesco's instruction (2026-09-12): every image announces
# ITS OWN NAME on the UART, first, before anything else.
#
# A target sitting runs several images that differ only in build options
# and whose output is otherwise identical. Attributing a capture by the
# order the boots were done in is exactly how a reading gets pinned to the
# wrong image. AMINDS_IMAGE_NAME is what the operator will call the file;
# the configuration string beside it is derived from the options actually
# in force, so the line remains true even if the file is renamed later.
# ------------------------------------------------------------------
set(AMINDS_IMAGE_NAME "" CACHE STRING
    "The name this image will be known by on the UART (default: derived from the build options)")
set(_img_cfg "layout=${AMINDS_LAYOUT}")
if(AMINDS_KICKSTART_ROM)
    string(APPEND _img_cfg " kickstart=yes")
else()
    string(APPEND _img_cfg " kickstart=no")
endif()
if(AMINDS_NO_MUSIC)
    string(APPEND _img_cfg " music=off")
else()
    string(APPEND _img_cfg " music=on")
endif()
if(AMINDS_BRINGUP_STAGES)
    string(APPEND _img_cfg " stages=on")
else()
    string(APPEND _img_cfg " stages=off")
endif()
if(AMINDS_ENGINE_PROFILE)
    string(APPEND _img_cfg " engine-profile=yes")
endif()
if(AMINDS_SUBSTRATE_PROBE)
    string(APPEND _img_cfg " substrate-probe=on")
    if(NOT _sp_skip_joined STREQUAL "")
        string(APPEND _img_cfg " skip=${_sp_skip_joined}")
    endif()
endif()
if(AMINDS_SMP)
    # R0535: above the freeze below, so the banner says which image it is
    string(APPEND _img_cfg " smp=on")
    if(AMINDS_SMP_FAULT_TEST)
        string(APPEND _img_cfg " smp-fault-test=on")
    endif()
    if(AMINDS_SMP_BARRIER)
        string(APPEND _img_cfg " smp-bar=on")      # R0536: the image says which one it is
    endif()
    if(AMINDS_SMP_CORES)
        string(APPEND _img_cfg " smp-cores=on")    # R0542 (ADR-0081 D6.1): the image says which one it is (R0460's rule)
        if(AMINDS_CORES_K)
            string(APPEND _img_cfg " cores-k=on")
        endif()
        if(AMINDS_CORES_K_ALLP)
            string(APPEND _img_cfg " cores-k-allp=on")   # R0555 (ADR-0085 D8.2): the image says which K it is
        endif()
        if(AMINDS_CORES_K_PROBE)
            string(APPEND _img_cfg " cores-k-probe=on")  # R0558 (ADR-0085 A3 S1): the image says which K it is
        endif()
        if(AMINDS_CORES_FORCE_WAIT)
            string(APPEND _img_cfg " cores-fw=on")
            # R0542 A1 (ADR-0081 Amendment A1 D21.2, RATIFIED by Francesco 2026-10-12): the W image says its working depth; after cores-fw=on,
            # before board-hash=on (board_compare.sh reads the id after "board-hash=on id="); the same condition defines AM_DEN_DEPTH below
            string(APPEND _img_cfg " cores-depth=32")
        endif()
    endif()
    # R0546 (ADR-0084 D8.3; SPEC 2.4): the image says which flip-core image it is, after smp-cores=on's place; absent when off
    if(AMINDS_FLIP_CORE)
        string(APPEND _img_cfg " flip-core=on")
    endif()
    if(AMINDS_FLIP_CUT)
        string(APPEND _img_cfg " flip-cut=on")
    endif()
    if(AMINDS_FLIP_CAL)
        string(APPEND _img_cfg " flip-cal=on")
    endif()
    if(AMINDS_CORE0_PROBE)
        string(APPEND _img_cfg " core0-probe=on")   # R0562: the image says which one it is (R0460's rule); after flip-cut=on, before disk=
    endif()
    if(AMINDS_UNPACED)
        string(APPEND _img_cfg " unpaced=on")       # R0589 (ADR-0095 D6, AU-4): the image says what it is; after core0-probe=on (refused with it), before disk-menu=on
    endif()
    if(AMINDS_DISK_MENU)
        string(APPEND _img_cfg " disk-menu=on")     # R0564 (spec 9, G1-9): after core0-probe=on, before disk=
    endif()
    if(AMINDS_USB_PROBE)
        string(APPEND _img_cfg " usb-probe=on")     # R0567 (ADR-0089 D2.4): after disk-menu=on, before disk=
    endif()
    if(AMINDS_USB_HOST)
        string(APPEND _img_cfg " usb-host=on")      # R0568 (spec 2): at R0567's place, after disk-menu=on, before disk=
    endif()
    if(AMINDS_USB_KBD)
        string(APPEND _img_cfg " usb-kbd=on")       # R0573 (KB-3.7): after usb-host=on, before disk=
    endif()
    if(AMINDS_USB_PTR)
        string(APPEND _img_cfg " usb-ptr=on")       # R0574 (MJ-3.5): after usb-kbd=on, before disk=
    endif()
    if(AMINDS_USB_PAD)
        string(APPEND _img_cfg " usb-pad=on")       # R0576 (OP-3.4): after usb-ptr=on, before disk=
    endif()
    if(AMINDS_USB_PAD2)
        string(APPEND _img_cfg " usb-pad2=on")      # R0578 (TP-3.4): after usb-pad=on, before disk=
    endif()
    if(R0583_SIMD_NEON)
        string(APPEND _img_cfg " simd=neon")        # R0583 (NP-5.7): after usb-pad2=on, before disk=; the boot-image check's witness
    endif()
endif()
if(AMINDS_EXT_DRIVES)
    string(APPEND _img_cfg " ext-drives=on")        # R0572 (ADR-0091 A1.5, R0570's N3-6): the image says it carries the drives; after disk-menu=on and the SMP tokens, before disk=
endif()
if(NOT AMINDS_IMAGE_NAME)
    set(AMINDS_IMAGE_NAME "unnamed-build")
endif()
# R0478 - WHICH DISKETTE THE IMAGE LOADS.
#
# It was a hardcoded "Wb13_1.adf" in main.c, so ANY other diskette had to be
# RENAMED to that on the card - which costs a Workbench image to try a demo,
# and reads as a broken loader rather than a convention. Registered as A2-R3
# when Francesco's first demo hit it.
#
# CONFIGURE-TIME and not a runtime chooser, deliberately and at the smallest
# correct size (§6.5): every bench plan in this repository already has him run
# cmake with -DAMINDS_IMAGE_NAME, so naming the diskette in the same command
# costs him no gesture he is not already making, and it invents no boot-time
# UI, no timeout and no default-selection rule to be surprised by. RUNTIME
# selection and disk CHANGE - which a multi-disk demo needs - are a separate
# release with a design of their own.
#
# The default is exactly today's behaviour, so no existing plan changes.
#
# IT MUST SIT ABOVE THE add_compile_definitions BELOW, and that is not style:
# `_img_cfg` is FROZEN into AMINDS_IMAGE_CONFIG there, so an append after it
# compiles nothing and the banner would silently omit the diskette. Written
# after doing exactly that and catching it.
if(NOT AMINDS_DISK_IMAGE)
    set(AMINDS_DISK_IMAGE "Wb13_1.adf")
endif()
# The diskette goes IN THE BANNER, under Francesco's standing rule that every
# image announces itself so a capture cannot be attributed to the wrong one.
# The diskette is now a build variable exactly as the image name is, so a
# capture that did not name it could be attributed to the wrong DISK - the same
# defect one level down, which this release would otherwise have created.
string(APPEND _img_cfg " disk=${AMINDS_DISK_IMAGE}")
message(STATUS "R0478 diskette: ${AMINDS_DISK_IMAGE}")

add_compile_definitions(
    AMINDS_IMAGE_NAME="${AMINDS_IMAGE_NAME}"
    AMINDS_DISK_IMAGE="${AMINDS_DISK_IMAGE}"
    AMINDS_IMAGE_CONFIG="${_img_cfg}")
message(STATUS "R0460 image name: ${AMINDS_IMAGE_NAME} [${_img_cfg}]")



# R0449 (Historical Boot, release 1) - THE KICKSTART ROM PATH (F-KS5 option
# A; release document scope item 2, findings 3 and 4). Unset - the default -
# and this build is exactly the ordinary image. Set, it names the Kickstart
# 1.3 rev 34.5 System ROM by an ABSOLUTE path OUTSIDE the tree, and
# configure embeds it as a generated header for the Kickstart stage:
#
#   cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
#         -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
#         -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
#
# MILESTONE RULE 1, BUILT RATHER THAN CLAIMED: the ROM's bytes are never
# committed, copied into the tree or pushed. The generated header, the .elf
# and kernel8.img all carry them, so they may exist only in a directory git
# ignores (build-rpi4-kickstart/, named in .gitignore with the header) or
# outside every work tree. The checks run in THIS order, and every refusal
# happens BEFORE the header is written (a stale header from an earlier
# configure of the same directory is removed on refusal):
#   (a) AMINDS_ENGINE_PROFILE=ON is refused (finding 4): the Kickstart stage
#       runs under the paced governor, which the profile image compiles out.
#   (b) FAIL-CLOSED PLACEMENT (C-3, refined by finding 3). `git rev-parse`
#       answers 128 both outside any repository and on errors ("dubious
#       ownership"), so it cannot tell "outside" from "unknown". Instead: look
#       for a .git (a directory, or a worktree's .git file) in the build
#       directory or any parent. None -> outside every work tree -> allowed.
#       One -> `git check-ignore -q "<build dir>/"` (trailing slash) must
#       return 0; anything else - 1 (not ignored), 128 (an error), git not
#       found - is refused.
#   (c) The file: an absolute path to exactly 262,144 bytes whose sha256 is
#       the one below (Kickstart 1.3 rev 34.5; any other file is REFUSED - a
#       different ROM is a different release's decision).
#   (d) The header, by CMake itself: file(READ ... HEX), no new tool and no
#       Python dependency in the cross configure (C-6).
# Disclosed limit: (c) and (d) are two reads of the same file; a file
# replaced between them within one configure run is not caught there. The
# ROM is also a configure dependency below, so a change to it AFTER
# configure re-runs these checks at the next build.
set(AMINDS_KICKSTART_ROM "" CACHE FILEPATH
    "Kickstart 1.3 rev 34.5 ROM, absolute path outside the tree (R0449); empty = the ordinary image")
if(AMINDS_KICKSTART_ROM)
    set(AMINDS_KS_SIZE 262144)
    set(AMINDS_KS_SHA256
        "ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53")
    set(AMINDS_KS_HEADER "${CMAKE_BINARY_DIR}/kickstart_image.h")

    # The reason arrives as several string arguments; ARGV joins them all.
    # (ARGV is a ;-list, so a reason must not contain a semicolon.)
    function(aminds_ks_refuse)
        string(JOIN "" _why ${ARGV})
        file(REMOVE "${AMINDS_KS_HEADER}")
        message(FATAL_ERROR
            "R0449: AMINDS_KICKSTART_ROM=${AMINDS_KICKSTART_ROM} REFUSED - ${_why} "
            "No kickstart_image.h was written.")
    endfunction()

    # (a)
    if(AMINDS_ENGINE_PROFILE)
        aminds_ks_refuse("AMINDS_ENGINE_PROFILE is ON: the Kickstart stage runs "
            "under the paced governor, which the profile image compiles out "
            "(finding 4). Configure the Kickstart image without the profile.")
    endif()

    # (b)
    set(_ks_dir "${CMAKE_BINARY_DIR}")
    set(_ks_worktree "")
    while(TRUE)
        if(EXISTS "${_ks_dir}/.git")
            set(_ks_worktree "${_ks_dir}")
            break()
        endif()
        get_filename_component(_ks_parent "${_ks_dir}" DIRECTORY)
        if(_ks_parent STREQUAL "" OR _ks_parent STREQUAL _ks_dir)
            break()
        endif()
        set(_ks_dir "${_ks_parent}")
    endwhile()
    if(_ks_worktree STREQUAL "")
        message(STATUS "R0449: build directory is outside every git work tree - allowed")
    else()
        find_program(AMINDS_GIT_EXECUTABLE git)
        if(NOT AMINDS_GIT_EXECUTABLE)
            aminds_ks_refuse("the build directory is inside the git work tree "
                "${_ks_worktree} and git was not found, so its ignore status "
                "cannot be established (fail-closed, C-3).")
        endif()
        execute_process(
            COMMAND "${AMINDS_GIT_EXECUTABLE}" check-ignore -q "${CMAKE_BINARY_DIR}/"
            WORKING_DIRECTORY "${_ks_worktree}"
            RESULT_VARIABLE _ks_rc
            OUTPUT_QUIET
            ERROR_VARIABLE _ks_err)
        if(NOT _ks_rc STREQUAL "0")
            aminds_ks_refuse("the build directory ${CMAKE_BINARY_DIR} is inside the "
                "git work tree ${_ks_worktree} and `git check-ignore -q` did not "
                "report it ignored (exit ${_ks_rc}${_ks_err}). The image would carry "
                "the ROM's bytes into an unignored directory (milestone rule 1) - "
                "use build-rpi4-kickstart/ or a directory outside the tree.")
        endif()
        message(STATUS "R0449: build directory is ignored by git in ${_ks_worktree} - allowed")
    endif()

    # (c)
    if(NOT IS_ABSOLUTE "${AMINDS_KICKSTART_ROM}")
        aminds_ks_refuse("not an absolute path.")
    endif()
    if(NOT EXISTS "${AMINDS_KICKSTART_ROM}" OR IS_DIRECTORY "${AMINDS_KICKSTART_ROM}")
        aminds_ks_refuse("no such file.")
    endif()
    file(SIZE "${AMINDS_KICKSTART_ROM}" _ks_size)
    if(NOT _ks_size EQUAL AMINDS_KS_SIZE)
        aminds_ks_refuse("the file is ${_ks_size} bytes, not ${AMINDS_KS_SIZE} "
            "(Kickstart 1.3 rev 34.5).")
    endif()
    file(SHA256 "${AMINDS_KICKSTART_ROM}" _ks_sha)
    if(NOT _ks_sha STREQUAL AMINDS_KS_SHA256)
        aminds_ks_refuse("sha256 ${_ks_sha} is not Kickstart 1.3 rev 34.5's "
            "${AMINDS_KS_SHA256}. A different ROM is a different release's decision.")
    endif()

    # (d) 262,144 bytes -> 524,288 hex digits -> "0xNN," sixteen to a line.
    # CMake's regex has no {n} quantifier, hence the REPEATed row pattern.
    file(READ "${AMINDS_KICKSTART_ROM}" _ks_hex HEX)
    string(LENGTH "${_ks_hex}" _ks_hexlen)
    math(EXPR _ks_want "${AMINDS_KS_SIZE} * 2")
    if(NOT _ks_hexlen EQUAL _ks_want)
        aminds_ks_refuse("read ${_ks_hexlen} hex digits, expected ${_ks_want}.")
    endif()
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _ks_body "${_ks_hex}")
    string(REPEAT "0x[0-9a-f][0-9a-f]," 16 _ks_row)
    string(REGEX REPLACE "(${_ks_row})" "    \\1\n" _ks_body "${_ks_body}")
    file(WRITE "${AMINDS_KS_HEADER}"
"/* kickstart_image.h - GENERATED at configure time by src/hal/rpi4/CMakeLists.txt
 * (R0449) from AMINDS_KICKSTART_ROM, after the placement check and the size and
 * sha256 checks. IT CARRIES THE KICKSTART ROM'S BYTES: never commit, copy or
 * push it, nor the image built from it (Historical Boot milestone rule 1;
 * .gitignore names this file and build-rpi4-kickstart/). */
#ifndef AMINDS_HAL_RPI4_KICKSTART_IMAGE_H
#define AMINDS_HAL_RPI4_KICKSTART_IMAGE_H
#define KICKSTART_ROM_SIZE   ${AMINDS_KS_SIZE}u
#define KICKSTART_ROM_SHA256 \"${AMINDS_KS_SHA256}\"
static const unsigned char k_kickstart_rom[${AMINDS_KS_SIZE}] = {
${_ks_body}};
#endif
")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${AMINDS_KICKSTART_ROM}")
    add_compile_definitions(AMINDS_KICKSTART=1)
    include_directories(${CMAKE_BINARY_DIR})
    message(STATUS "R0449: Kickstart ROM accepted (${_ks_size} bytes, sha256 "
        "${AMINDS_KS_SHA256}); header generated - this is the Kickstart image")
endif()

# ------------------------------------------------------------------
# R0522 (ADR-0070 D2, ratified 2026-10-04) - THE BOARD'S HASH IMAGE, a
# diagnostic variant, OFF by default: the Kickstart loop attaches a line before
# the reset, runs the barriers after every boundary callback and prints one
# [BH] fold per field, the port's record sink prints the input as [BI] script
# lines through a 512 KiB RAM buffer, [BK] marks a key the script cannot carry,
# [BM] the power-on medium's identity, and the banner carries `board-hash=on`
# and the build identity (generated AT BUILD TIME, tools/build_identity.cmake).
# With the option OFF none of it is compiled - not the buffer, not the record
# unit, not the attach - and the bench images behave as before (the input
# port's NULL sink test is in every image: ADR-0070 D2's last item).
# The hash image needs the Kickstart stage (the loop it hashes lives there).
# ------------------------------------------------------------------
option(AMINDS_BOARD_HASH
    "R0522 (ADR-0070): the diagnostic image that hashes every barrier and records its input (needs AMINDS_KICKSTART_ROM)" OFF)
# R0589 (ADR-0095 D1, D6; spec AU-2, F2): THE ONE CLOSED-WORLD REFUSAL of AMINDS_UNPACED. It sits here, after the board-hash option (the last input declared), so that it names the
# first mismatch before any older refusal reads the combination (a combination an older refusal reads first is refused there: refused is what counts). The rule is "every input of
# the shipped configuration's chain at its shipped value": the inputs are named one by one, and the computed defaults themselves are read (each is ON only for the shipped
# configuration), so an option added later as a deny term of any of them is refused by construction (releases/R0589_Unpaced_Capacity/tests/host/check_r0589_structure.py U6 holds
# the lists closed against the file's AMINDS_* inputs). One message, naming the first mismatch (R0562's style).
if(AMINDS_UNPACED)
    set(_r0589_bad "")
    if(NOT AMINDS_KICKSTART_ROM)
        set(_r0589_bad "AMINDS_KICKSTART_ROM is not set (the shipped configuration boots the Kickstart ROM). Type -DAMINDS_KICKSTART_ROM=<the ROM's absolute path>")
    elseif(NOT AMINDS_LAYOUT STREQUAL "default")
        set(_r0589_bad "AMINDS_LAYOUT is ${AMINDS_LAYOUT} (the shipped configuration's is default). Type -DAMINDS_LAYOUT=default")
    endif()
    foreach(_r0589_v AMINDS_SMP_FAULT_TEST AMINDS_SMP_BARRIER AMINDS_SUBSTRATE_PROBE AMINDS_ENGINE_PROFILE AMINDS_VSYNC_ALIGN AMINDS_VSYNC_PROBE AMINDS_NO_MUSIC
                     AMINDS_BRINGUP_STAGES AMINDS_BOARD_HASH AMINDS_CORES_K AMINDS_CORES_K_ALLP AMINDS_CORES_K_PROBE AMINDS_CORES_FORCE_WAIT AMINDS_FLIP_CAL
                     AMINDS_CORE0_PROBE AMINDS_USB_PROBE)
        if(_r0589_bad STREQUAL "" AND ${_r0589_v})
            set(_r0589_bad "${_r0589_v} is ON (the shipped configuration has it OFF; one instrument per image). Type -D${_r0589_v}=OFF")
        endif()
    endforeach()
    foreach(_r0589_v AMINDS_SMP AMINDS_SMP_CORES AMINDS_FLIP_CORE AMINDS_FLIP_CUT AMINDS_DISK_MENU AMINDS_USB_HOST AMINDS_USB_KBD AMINDS_USB_PTR AMINDS_USB_PAD
                     AMINDS_USB_PAD2 AMINDS_EXT_DRIVES R0583_SIMD_NEON)
        if(_r0589_bad STREQUAL "" AND NOT ${_r0589_v})
            set(_r0589_bad "${_r0589_v} is OFF (the shipped configuration has it ON). Leave it out (its default is the shipped value) or type it ON")
        endif()
    endforeach()
    if(_r0589_bad STREQUAL "" AND NOT AMINDS_VSYNC_LEAD_US STREQUAL "0")
        set(_r0589_bad "AMINDS_VSYNC_LEAD_US is ${AMINDS_VSYNC_LEAD_US} (the shipped configuration's is 0). Leave it out")
    endif()
    if(_r0589_bad STREQUAL "" AND NOT AMINDS_SUBSTRATE_PROBE_SKIP STREQUAL "")
        set(_r0589_bad "AMINDS_SUBSTRATE_PROBE_SKIP is set (the shipped configuration's is empty). Leave it out")
    endif()
    foreach(_r0589_v _aminds_cores_default _aminds_flip_default _aminds_flip_cut_default _aminds_menu_default _aminds_usb_default _aminds_usb_kbd_default
                     _aminds_usb_ptr_default _aminds_usb_pad_default _aminds_usb_pad2_default _aminds_xd_default)
        if(_r0589_bad STREQUAL "" AND NOT ${_r0589_v})
            set(_r0589_bad "the computed default ${_r0589_v} is OFF: some input is not at the shipped configuration's value")
        endif()
    endforeach()
    string(TOLOWER "${AMINDS_IMAGE_NAME}" _r0589_name)
    if(_r0589_bad STREQUAL "" AND (NOT AMINDS_IMAGE_NAME MATCHES "^r[0-9][0-9][0-9][0-9]-u-" OR _r0589_name MATCHES "shipped"))
        set(_r0589_bad "AMINDS_IMAGE_NAME '${AMINDS_IMAGE_NAME}' is not r<NNNN>-u-<title> or contains 'shipped' (ADR-0095 D1: the image says what it is and is never delivered as shipped). Type -DAMINDS_IMAGE_NAME=r0590-u-<title>")
    endif()
    if(NOT _r0589_bad STREQUAL "")
        message(FATAL_ERROR "R0589: AMINDS_UNPACED=ON is refused - ${_r0589_bad}. The unpaced image is the shipped configuration plus this option and nothing else (ADR-0095 D1, D6).")
    endif()
    add_compile_definitions(AM_CORES_UNPACED=1)   # R0589 (AU-1): begins AM_CORES, so tests/r0542_frozen_view.py's mechanism (1) resolves it OFF (no main.c layer, F6)
endif()
message(STATUS "R0589 unpaced: ${AMINDS_UNPACED}")   # the build scripts' witness
if(AMINDS_BOARD_HASH)
    if(NOT AMINDS_KICKSTART_ROM)
        message(FATAL_ERROR "R0522: AMINDS_BOARD_HASH=ON needs AMINDS_KICKSTART_ROM - the hash image hashes the Kickstart loop")
    endif()
    if(AMINDS_SUBSTRATE_PROBE)
        message(FATAL_ERROR "R0534: AMINDS_SUBSTRATE_PROBE=ON with AMINDS_BOARD_HASH=ON is refused - the hash image's capture is parsed by a tool (ADR-0070) and the probe's lines would corrupt it")
    endif()
    # R0542 (ADR-0081 D6.2 refusal (11) and D6.3, the lift; ADR-0079 D4): the refusal stands for the substrate alone and is lifted only for
    # the cores hash images (H, W). The lift is the one change sitting (b) can refute: it is merged only after (b) reads equal and is
    # restored if (b) does not (ADR-0081 D15.2).
    if(AMINDS_SMP AND NOT AMINDS_SMP_CORES)
        message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused - the hash image is the proof that the board computes what the host computes and no board hash capture with the substrate exists (ADR-0078 D2). R0539: AMINDS_SMP defaults to ON - build the hash image with -DAMINDS_SMP=OFF. R0542: or give -DAMINDS_SMP_CORES=ON (the cores hash image, ADR-0081 D6)")
    endif()
    add_compile_definitions(AMINDS_BOARD_HASH=1)
endif()
message(STATUS "R0522 board hash image: ${AMINDS_BOARD_HASH}")
# R0536 (ADR-0075 D1): after the ROM handling above, where AMINDS_KICKSTART_ROM is settled
if(AMINDS_SMP_BARRIER AND NOT AMINDS_KICKSTART_ROM)
    message(FATAL_ERROR "R0536: AMINDS_SMP_BARRIER=ON needs AMINDS_KICKSTART_ROM - the shadow barrier's hook is in the Kickstart stage's loop (a stale option must not silently do nothing).")
endif()

# R0542 (ADR-0081 D6.2): THE THIRTEEN REFUSALS of the cores options, each saying what to type (the first seven are ADR-0080 D2.4's, the
# rest ADR-0081's; refusal (11) is the board-hash block's, above). R0535's rule: a combination nobody sits is not offered; R0536's: a stale
# option must not silently do nothing.
if(AMINDS_SMP_CORES AND NOT AMINDS_SMP)                                        # (1)
    message(FATAL_ERROR "R0542: AMINDS_SMP_CORES=ON needs AMINDS_SMP=ON - core 1 is released by the substrate (ADR-0080 D2.4). Type -DAMINDS_SMP=ON (or leave it out: it defaults to ON).")
endif()
if(AMINDS_SMP_CORES AND AMINDS_SMP_BARRIER)                                    # (2)
    message(FATAL_ERROR "R0542: AMINDS_SMP_CORES=ON with AMINDS_SMP_BARRIER=ON is refused - both claim smp_idle on core 1 (ADR-0081 D2.1). Type -DAMINDS_SMP_BARRIER=OFF.")
endif()
if(AMINDS_SMP_CORES AND AMINDS_SMP_FAULT_TEST)                                 # (3)
    message(FATAL_ERROR "R0542: AMINDS_SMP_CORES=ON with AMINDS_SMP_FAULT_TEST=ON is refused - cores 2 and 3 fault on purpose there; a combination nobody sits is not offered. Type -DAMINDS_SMP_FAULT_TEST=OFF.")
endif()
if(AMINDS_SMP_CORES AND AMINDS_SUBSTRATE_PROBE)                                # (4)
    message(FATAL_ERROR "R0542: AMINDS_SMP_CORES=ON with AMINDS_SUBSTRATE_PROBE=ON is refused - the probe clears .bss again at EL2; a combination nobody sits is not offered. Type -DAMINDS_SUBSTRATE_PROBE=OFF.")
endif()
if(AMINDS_SMP_CORES AND AMINDS_ENGINE_PROFILE)                                 # (5)
    message(FATAL_ERROR "R0542: AMINDS_SMP_CORES=ON with AMINDS_ENGINE_PROFILE=ON is refused - the profile image compiles out the Kickstart stage's governor; a combination nobody sits is not offered. Type -DAMINDS_ENGINE_PROFILE=OFF.")
endif()
if(AMINDS_CORES_K AND NOT AMINDS_SMP_CORES)                                    # (6)
    message(FATAL_ERROR "R0542: AMINDS_CORES_K=ON needs AMINDS_SMP_CORES=ON - the tripwire instrument measures the cores schedule (a stale option must not silently do nothing). Type -DAMINDS_SMP_CORES=ON.")
endif()
if(AMINDS_CORES_K AND NOT AMINDS_KICKSTART_ROM)                                # (7)
    message(FATAL_ERROR "R0542: AMINDS_CORES_K=ON needs AMINDS_KICKSTART_ROM - the class switch and the field-end reads are in the Kickstart stage's loop. Type -DAMINDS_KICKSTART_ROM=<the ROM's absolute path>.")
endif()
if(AMINDS_SMP_CORES AND NOT AMINDS_KICKSTART_ROM)                              # (8)
    message(FATAL_ERROR "R0542: AMINDS_SMP_CORES=ON needs AMINDS_KICKSTART_ROM - the machine is driven on the cores schedule only in the Kickstart stage (a stale option must not silently do nothing). Type -DAMINDS_KICKSTART_ROM=<the ROM's absolute path>.")
endif()
if(AMINDS_CORES_K_ALLP AND NOT AMINDS_CORES_K)                                 # R0555 (ADR-0085 D8.2)
    message(FATAL_ERROR "R0555: AMINDS_CORES_K_ALLP=ON needs AMINDS_CORES_K=ON - every interval P is a reading of the K instrument, research and acceptance only (ADR-0085 D8.2; the shipped options refuse K). Type -DAMINDS_CORES_K=ON -DAMINDS_FLIP_CORE=OFF.")
endif()
if(AMINDS_CORES_K_PROBE AND NOT AMINDS_CORES_K_ALLP)                           # R0558 (ADR-0085 A3 S1)
    message(FATAL_ERROR "R0558: AMINDS_CORES_K_PROBE=ON needs AMINDS_CORES_K_ALLP=ON - the pace-wait is read on the all-P K image, research only (ADR-0085 A3 S1; the shipped options refuse K). Type -DAMINDS_CORES_K_ALLP=ON.")
endif()
if(AMINDS_CORES_K AND AMINDS_BOARD_HASH)                                       # (9)
    message(FATAL_ERROR "R0542: AMINDS_CORES_K=ON with AMINDS_BOARD_HASH=ON is refused - the hash image has no class control (ADR-0079 D5.1); the tripwire image is built without the hash. Type -DAMINDS_BOARD_HASH=OFF.")
endif()
if(AMINDS_CORES_FORCE_WAIT AND (NOT AMINDS_SMP_CORES OR NOT AMINDS_BOARD_HASH OR AMINDS_CORES_K))   # (10)
    message(FATAL_ERROR "R0542: AMINDS_CORES_FORCE_WAIT=ON needs AMINDS_SMP_CORES=ON and AMINDS_BOARD_HASH=ON and is refused with AMINDS_CORES_K=ON - the forced-wait image is the hash-cores image with a delay before each step call (ADR-0081 D13). Type -DAMINDS_SMP_CORES=ON -DAMINDS_BOARD_HASH=ON -DAMINDS_CORES_K=OFF.")
endif()
if(AMINDS_SMP_CORES AND NOT AMINDS_LAYOUT STREQUAL "default")                  # (12)
    message(FATAL_ERROR "R0542: AMINDS_SMP_CORES=ON with AMINDS_LAYOUT=${AMINDS_LAYOUT} is refused - the pin layout's link script does not know the new units and align64 is the known-bad candidate; a combination nobody sits is not offered. Type -DAMINDS_LAYOUT=default.")
endif()
if(AMINDS_SMP_CORES AND AMINDS_VSYNC_ALIGN)                                    # (13)
    message(FATAL_ERROR "R0542: AMINDS_SMP_CORES=ON with AMINDS_VSYNC_ALIGN=ON is refused - a deferred flip on core 0 in an image whose class timing, hash or instrument is the thing sat; a combination nobody sits is not offered. Type -DAMINDS_VSYNC_ALIGN=OFF.")
endif()
# R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D8.2; SPEC 2.3) - THE FLIP CORE'S REFUSALS, (14)-(20), numbered after ADR-0081
# D6.2's thirteen, each saying what to type; refusal (13) stands. (16) is ten messages, so each names its option.
if(AMINDS_FLIP_CORE AND NOT AMINDS_SMP)                                         # (14)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP=ON - the flip worker runs on core 2, which the substrate releases (ADR-0084 D1.1). Type -DAMINDS_SMP=ON (or leave it out: it defaults to ON).")
endif()
if(AMINDS_FLIP_CORE AND NOT AMINDS_SMP_CORES AND NOT AMINDS_FLIP_CAL)           # (15)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON needs AMINDS_SMP_CORES=ON or AMINDS_FLIP_CAL=ON - the flip core is built into the cores Kickstart image or the calibration image only (ADR-0084 D8.2). Type -DAMINDS_SMP_CORES=ON (with the ROM) or -DAMINDS_FLIP_CAL=ON.")
endif()
if(AMINDS_FLIP_CORE AND AMINDS_BOARD_HASH)                                         # (16)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON with AMINDS_BOARD_HASH=ON is refused - the hash image is built with the flip core off, so the board hash covers the machine R0544's Oracle boots compare (ADR-0084 D15.3). Type -DAMINDS_BOARD_HASH=OFF.")
endif()
if(AMINDS_FLIP_CORE AND AMINDS_CORES_K)                                            # (16)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON with AMINDS_CORES_K=ON is refused - the tripwire image's class timing is the thing sat there; a combination nobody sits is not offered. Type -DAMINDS_CORES_K=OFF.")
endif()
if(AMINDS_FLIP_CORE AND AMINDS_CORES_FORCE_WAIT)                                   # (16)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON with AMINDS_CORES_FORCE_WAIT=ON is refused - the forced-wait image is a hash image; a combination nobody sits is not offered. Type -DAMINDS_CORES_FORCE_WAIT=OFF.")
endif()
if(AMINDS_FLIP_CORE AND AMINDS_SMP_BARRIER)                                        # (16)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON with AMINDS_SMP_BARRIER=ON is refused - the barrier instrument's workers claim the secondaries; a combination nobody sits is not offered. Type -DAMINDS_SMP_BARRIER=OFF.")
endif()
if(AMINDS_FLIP_CORE AND AMINDS_SMP_FAULT_TEST)                                     # (16)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON with AMINDS_SMP_FAULT_TEST=ON is refused - core 2 faults on purpose there; a combination nobody sits is not offered. Type -DAMINDS_SMP_FAULT_TEST=OFF.")
endif()
if(AMINDS_FLIP_CORE AND AMINDS_SUBSTRATE_PROBE)                                    # (16)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON with AMINDS_SUBSTRATE_PROBE=ON is refused - the probe clears .bss again at EL2; a combination nobody sits is not offered. Type -DAMINDS_SUBSTRATE_PROBE=OFF.")
endif()
if(AMINDS_FLIP_CORE AND AMINDS_ENGINE_PROFILE)                                     # (16)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON with AMINDS_ENGINE_PROFILE=ON is refused - the profile image compiles out the Kickstart stage's governor; a combination nobody sits is not offered. Type -DAMINDS_ENGINE_PROFILE=OFF.")
endif()
if(AMINDS_FLIP_CORE AND AMINDS_BRINGUP_STAGES)                                     # (16)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON with AMINDS_BRINGUP_STAGES=ON is refused - the bring-up stages call the mailbox from core 0 after boot; a combination nobody sits is not offered. Type -DAMINDS_BRINGUP_STAGES=OFF.")
endif()
if(AMINDS_FLIP_CORE AND AMINDS_NO_MUSIC)                                           # (16)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON with AMINDS_NO_MUSIC=ON is refused - a perturbation probe of the layout, not a flip-core image; a combination nobody sits is not offered. Type -DAMINDS_NO_MUSIC=OFF.")
endif()
if(AMINDS_FLIP_CORE AND AMINDS_VSYNC_ALIGN)                                        # (16)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CORE=ON with AMINDS_VSYNC_ALIGN=ON is refused - R0510-B's dormant deferred flip would call the mailbox from core 0 after the handover (ADR-0084 D8.2, D8.6). Type -DAMINDS_VSYNC_ALIGN=OFF.")
endif()
if(AMINDS_FLIP_CUT AND NOT AMINDS_FLIP_CORE)                                    # (17)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CUT=ON needs AMINDS_FLIP_CORE=ON - the cut moves the flip core's buffer switch to the field marker (ADR-0084 D6.1). Type -DAMINDS_FLIP_CORE=ON.")
endif()
if(AMINDS_FLIP_CUT AND NOT AMINDS_KICKSTART_ROM)                                # (18)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CUT=ON needs AMINDS_KICKSTART_ROM - the field marker is the Kickstart stage's presentation log (ADR-0084 D6.1). Type -DAMINDS_KICKSTART_ROM=<the ROM's absolute path>.")
endif()
if(AMINDS_FLIP_CUT AND AMINDS_FLIP_CAL)                                         # (19)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CUT=ON with AMINDS_FLIP_CAL=ON is refused - the calibration image has no machine and no field marker (ADR-0084 D9.1). Type -DAMINDS_FLIP_CUT=OFF.")
endif()
if(AMINDS_FLIP_CAL AND NOT AMINDS_FLIP_CORE)                                    # (20)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CAL=ON needs AMINDS_FLIP_CORE=ON - the calibration image is the flip worker without a machine (ADR-0084 D9.1). Type -DAMINDS_FLIP_CORE=ON.")
endif()
if(AMINDS_FLIP_CAL AND AMINDS_KICKSTART_ROM)                                    # (20)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CAL=ON with AMINDS_KICKSTART_ROM is refused - the calibration image has no machine (ADR-0084 D9.1). Type -DAMINDS_KICKSTART_ROM= (empty).")
endif()
if(AMINDS_FLIP_CAL AND AMINDS_SMP_CORES)                                        # (20)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CAL=ON with AMINDS_SMP_CORES=ON is refused - the calibration image has no machine and no Denise worker (ADR-0084 D9.1). Type -DAMINDS_SMP_CORES=OFF.")
endif()
if(AMINDS_FLIP_CAL AND AMINDS_BOARD_HASH)                                       # (20)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_CAL=ON with AMINDS_BOARD_HASH=ON is refused - the calibration image has no machine to hash (ADR-0084 D9.1). Type -DAMINDS_BOARD_HASH=OFF.")
endif()
# R0562 (specs/core0_probe.md section 2): the core-0 probe's refusals, each saying what to type
if(AMINDS_CORE0_PROBE AND NOT AMINDS_FLIP_CORE)                                     # R0562-1
    message(FATAL_ERROR "R0562: AMINDS_CORE0_PROBE=ON needs AMINDS_FLIP_CORE=ON - the probe measures the shipped flip-core image (a stale option must not silently do nothing). Type -DAMINDS_FLIP_CORE=ON (the default of the shipped configuration).")
endif()
if(AMINDS_CORE0_PROBE AND NOT AMINDS_FLIP_CUT)                                      # R0562-2
    message(FATAL_ERROR "R0562: AMINDS_CORE0_PROBE=ON needs AMINDS_FLIP_CUT=ON - the clean it measures is the cut's publication clean (fb_clean_lines_nohook). Type -DAMINDS_FLIP_CUT=ON.")
endif()
if(AMINDS_CORE0_PROBE AND NOT AMINDS_KICKSTART_ROM)                                 # R0562-3
    message(FATAL_ERROR "R0562: AMINDS_CORE0_PROBE=ON needs AMINDS_KICKSTART_ROM - the brackets are in the Kickstart stage's loop. Type -DAMINDS_KICKSTART_ROM=<the ROM's absolute path>.")
endif()
if(AMINDS_CORE0_PROBE AND AMINDS_BOARD_HASH)                                        # R0562-4
    message(FATAL_ERROR "R0562: AMINDS_CORE0_PROBE=ON with AMINDS_BOARD_HASH=ON is refused - the hash image has no flip core and the probe must not perturb the hash image. Type -DAMINDS_BOARD_HASH=OFF.")
endif()
if(AMINDS_CORE0_PROBE AND AMINDS_CORES_K)                                           # R0562-5
    message(FATAL_ERROR "R0562: AMINDS_CORE0_PROBE=ON with AMINDS_CORES_K=ON is refused - the K instrument's class timing is the thing sat there and it has no flip core (refusal 16). Type -DAMINDS_CORES_K=OFF.")
endif()
if(AMINDS_FLIP_CORE)
    # R0546 (ADR-0084 D8.1): AM_CORES_FLIP on every unit of a flip-core image (the worker, the cells, core 0's side under #ifdef); the
    # calibration image also AM_CORES_FLIP_CAL (D9.1). No OFF image defines either.
    add_compile_definitions(AM_CORES_FLIP=1)
    if(AMINDS_FLIP_CAL)
        add_compile_definitions(AM_CORES_FLIP_CAL=1)
    endif()
    # R0546 Gate 3 part B (ADR-0084 D6; specs/flip_core.md 1.3, commit B2): the cut at the field marker - the driver's on_frame calls the hook
    # fc_start installs (ks_cut). Part A's placeholder refusal of AMINDS_FLIP_CUT is removed here (R0542 Part B's re-cut is the precedent);
    # refusals (17)-(19) stand above.
    if(AMINDS_FLIP_CUT)
        add_compile_definitions(AM_CORES_FLIP_CUT=1)
    endif()
endif()
message(STATUS "R0546 flip: ${AMINDS_FLIP_CORE}, cut: ${AMINDS_FLIP_CUT}, cal: ${AMINDS_FLIP_CAL}")
message(STATUS "R0562 core0 probe: ${AMINDS_CORE0_PROBE}")
# R0564 (ADR-0086 D8; spec 9): the menu's refusals, then its one definition.
if(AMINDS_DISK_MENU AND NOT AMINDS_KICKSTART_ROM)                                    # R0564-1
    message(FATAL_ERROR "R0564: AMINDS_DISK_MENU=ON needs AMINDS_KICKSTART_ROM - the panel and the driver's step live in the Kickstart loop (ADR-0086 D8.1). Type -DAMINDS_KICKSTART_ROM=<the ROM's absolute path> or -DAMINDS_DISK_MENU=OFF.")
endif()
if(AMINDS_DISK_MENU AND AMINDS_FLIP_CAL)                                             # R0564-2
    message(FATAL_ERROR "R0564: AMINDS_DISK_MENU=ON with AMINDS_FLIP_CAL=ON is refused - the calibration image has no menu (ADR-0086 D8.4). Type -DAMINDS_DISK_MENU=OFF.")
endif()
# R0567 (ADR-0089 D2.2; spec 2): the probe's refusals, each saying what to type, then its one definition
if(AMINDS_USB_PROBE AND NOT AMINDS_FLIP_CORE)                                        # R0567-1
    message(FATAL_ERROR "R0567: AMINDS_USB_PROBE=ON needs AMINDS_FLIP_CORE=ON - the probe image is the shipped configuration plus the probe (ADR-0089 D2.2). Type -DAMINDS_FLIP_CORE=ON (or leave it out: it defaults to ON in the shipped configuration).")
endif()
if(AMINDS_USB_PROBE AND NOT AMINDS_KICKSTART_ROM)                                    # R0567-2
    message(FATAL_ERROR "R0567: AMINDS_USB_PROBE=ON needs AMINDS_KICKSTART_ROM - the Kickstart stage runs after the probe, so the same boot shows the machine undisturbed (ADR-0089 D2.2). Type -DAMINDS_KICKSTART_ROM=<the ROM's absolute path>.")
endif()
if(AMINDS_USB_PROBE AND AMINDS_BOARD_HASH)                                           # R0567-3
    message(FATAL_ERROR "R0567: AMINDS_USB_PROBE=ON with AMINDS_BOARD_HASH=ON is refused - the hash image must not be perturbed (ADR-0089 D2.2). Type -DAMINDS_BOARD_HASH=OFF.")
endif()
if(AMINDS_USB_PROBE AND AMINDS_CORES_K)                                              # R0567-4
    message(FATAL_ERROR "R0567: AMINDS_USB_PROBE=ON with AMINDS_CORES_K=ON is refused - one research instrument per image (ADR-0089 D2.2). Type -DAMINDS_CORES_K=OFF.")
endif()
if(AMINDS_USB_PROBE AND AMINDS_CORE0_PROBE)                                          # R0567-5
    message(FATAL_ERROR "R0567: AMINDS_USB_PROBE=ON with AMINDS_CORE0_PROBE=ON is refused - one research instrument per image (ADR-0089 D2.2). Type -DAMINDS_CORE0_PROBE=OFF.")
endif()
if(AMINDS_USB_PROBE)
    add_compile_definitions(AM_USB_PROBE=1)   # R0567: every edit of an existing file is under #ifdef AM_USB_PROBE
endif()
# R0570 (ADR-0091 D3.4, RATIFIED by Francesco 2026-11-24, "a: sì, ratifico (Recommended)"; spec 1.3): the external drives DF1-DF3 in the machine, behind
# AM_EXT_DRIVES, defined on EVERY unit of the image (machine and HAL: am_machine_t, am_bus_t, am_drive_t and am_machine_profile_t change layout under it),
# as AM_CORES is. [R0572 (ADR-0091 Amendment A1.2, RATIFIED by Francesco 2026-11-25): the option is DECLARED ABOVE the freeze of `_img_cfg` (after
# AMINDS_USB_HOST, where its default is computed), its default computed there; this block keeps the definition.]
if(AMINDS_EXT_DRIVES)
    add_compile_definitions(AM_EXT_DRIVES=1)
endif()
message(STATUS "R0572 ext drives: ${AMINDS_EXT_DRIVES}")   # the build scripts' and T-DEFAULT's witness
# R0571 (ADR-0092 D7.5, D10.3, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; his X1 "a: niente menu fino a P3 (Recommended)"; spec 1.3)
# refused AMINDS_EXT_DRIVES=ON with AMINDS_DISK_MENU=ON until P3 (R0571-1). [R0572 (ADR-0086 A3, ADR-0091 A1.2, RATIFIED by Francesco 2026-11-25; spec 9.2):
# LIFTED - the menu has its tabs and its row "in DF<k>". The reverse is allowed (the external drives without the menu: R0571's hotloop script builds it).
# Added, R0572-1: the external drives with the USB host are refused until an image carrying both is planned (R-XD-USBXD, ADR-0086 A3.11): the host is a
# deny term of the computed default, so the pair happens only when both are typed.] [R0577 (ADR-0091 Amendment A2.2, ADR-0086 Amendment A6, RATIFIED by Francesco 2026-12-01):
# R0572-1 is DELETED - the pair is the shipped image; no combination is refused for being a pair.]
# R0568 (ADR-0090 D2.2; spec 2): the USB host's refusals, each saying what to type, then its one definition and the configure witness. [R0577 (ADR-0090 Amendment A6.2, RATIFIED by Francesco
# 2026-12-01; DS-5.2, DS-5.3): R0568-2 admits the cores hash image H (AMINDS_BOARD_HASH with AMINDS_SMP_CORES) without the flip core; R0568-4 admits the host in H with the wire (AMINDS_USB_KBD) and
# without the forced wait - the image H+U the board Oracle reads; the hash image without the cores, the host-only hash image and W with the host stay refused.]
if(AMINDS_USB_HOST AND AMINDS_USB_PROBE)                                             # R0568-1
    message(FATAL_ERROR "R0568: AMINDS_USB_HOST=ON with AMINDS_USB_PROBE=ON is refused - one USB instrument per image; both take the init slot after the secondary release (ADR-0090 D2.2). Type -DAMINDS_USB_PROBE=OFF.")
endif()
if(AMINDS_USB_HOST AND NOT AMINDS_FLIP_CORE AND NOT (AMINDS_BOARD_HASH AND AMINDS_SMP_CORES))   # R0568-2 (R0577: widened for the cores hash image, ADR-0090 A6.2)
    message(FATAL_ERROR "R0568: AMINDS_USB_HOST=ON needs AMINDS_FLIP_CORE=ON, or AMINDS_BOARD_HASH=ON with AMINDS_SMP_CORES=ON (the cores hash image, ADR-0090 A6) - the host runs on core 3 of the shipped configuration or of the cores hash image (ADR-0090 D2.2, A6.2). Type -DAMINDS_FLIP_CORE=ON (or leave it out), or -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON.")
endif()
if(AMINDS_USB_HOST AND NOT AMINDS_KICKSTART_ROM)                                     # R0568-3
    message(FATAL_ERROR "R0568: AMINDS_USB_HOST=ON needs AMINDS_KICKSTART_ROM - the machine runs beside the host, so the same boot reads it undisturbed (ADR-0090 D2.2). Type -DAMINDS_KICKSTART_ROM=<the ROM's absolute path>.")
endif()
if(AMINDS_USB_HOST AND AMINDS_BOARD_HASH AND (NOT AMINDS_USB_KBD OR AMINDS_CORES_FORCE_WAIT))   # R0568-4 (R0577: lifted for H with the wire, not for W, ADR-0090 A6.2)
    message(FATAL_ERROR "R0568: AMINDS_USB_HOST=ON with AMINDS_BOARD_HASH=ON is refused, except in the cores hash image H with the wire, AMINDS_USB_KBD=ON, and without the forced wait, AMINDS_CORES_FORCE_WAIT=OFF - ADR-0090 A6 (ADR-0090 D2.2, A6.2). Type -DAMINDS_BOARD_HASH=OFF, or -DAMINDS_USB_KBD=ON -DAMINDS_CORES_FORCE_WAIT=OFF.")
endif()
if(AMINDS_USB_HOST AND AMINDS_CORES_K)                                               # R0568-5
    message(FATAL_ERROR "R0568: AMINDS_USB_HOST=ON with AMINDS_CORES_K=ON is refused - one research instrument per image (ADR-0090 D2.2). Type -DAMINDS_CORES_K=OFF.")
endif()
if(AMINDS_USB_KBD AND NOT AMINDS_USB_HOST)                                           # R0573-1
    message(FATAL_ERROR "R0573: AMINDS_USB_KBD=ON needs AMINDS_USB_HOST=ON - the keyboard is read by core 3's worker. Type -DAMINDS_USB_HOST=ON.")
endif()

if(AMINDS_USB_PTR AND NOT AMINDS_USB_KBD)                                            # R0574-1
    message(FATAL_ERROR "R0574: AMINDS_USB_PTR=ON needs AMINDS_USB_KBD=ON (and so AMINDS_USB_HOST=ON) - the mouse and the pad use the keyboard's virtual wire, packetizer and stage. Type -DAMINDS_USB_KBD=ON -DAMINDS_USB_HOST=ON.")
endif()
if(AMINDS_USB_PAD AND NOT AMINDS_USB_PTR)                                            # R0576-1
    message(FATAL_ERROR "R0576: AMINDS_USB_PAD=ON needs AMINDS_USB_PTR=ON (and so AMINDS_USB_KBD=ON and AMINDS_USB_HOST=ON) - the pad glue is usb_ptr.c's. Type -DAMINDS_USB_PTR=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_HOST=ON.")
endif()
if(AMINDS_USB_PAD2 AND NOT AMINDS_USB_PAD)                                           # R0578-1
    message(FATAL_ERROR "R0578: AMINDS_USB_PAD2=ON needs AMINDS_USB_PAD=ON (and so AMINDS_USB_PTR=ON, AMINDS_USB_KBD=ON and AMINDS_USB_HOST=ON) - the second player needs the pad pool, the virtual wire and core 3. Type -DAMINDS_USB_PAD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_HOST=ON.")
endif()
if(AMINDS_USB_HOST AND AMINDS_CORE0_PROBE AND NOT AMINDS_USB_KBD)                    # R0568-6 (lifted for AMINDS_USB_KBD only: R0573 KB-3.3, ADR-0090 A3.2)
    message(FATAL_ERROR "R0568: AMINDS_USB_HOST=ON with AMINDS_CORE0_PROBE=ON is refused - one research instrument per image (ADR-0090 D2.2). Type -DAMINDS_CORE0_PROBE=OFF.")
endif()
if(AMINDS_USB_HOST)
    add_compile_definitions(AM_CORES_USB=1)   # R0568: every edit of an existing C or assembly file is under #ifdef AM_CORES_USB
    message(STATUS "R0568 usb host: ON")      # the build scripts' witness (R-CORES-STALEDIR's form)
endif()
if(AMINDS_USB_KBD)
    add_compile_definitions(AM_CORES_USB_KBD=1)   # R0573 (KB-3.1): begins AM_CORES so tests/r0542_frozen_view.py resolves it OFF
    message(STATUS "R0573 usb kbd: ON")           # the build scripts' witness
endif()
if(AMINDS_USB_PTR)
    add_compile_definitions(AM_CORES_USB_PTR=1)   # R0574 (MJ-3.1): begins AM_CORES so tests/r0542_frozen_view.py resolves it OFF
    message(STATUS "R0574 usb ptr: ON")           # the build scripts' witness
endif()
if(AMINDS_USB_PAD)
    add_compile_definitions(AM_CORES_USB_PAD=1)   # R0576 (OP-3.1): begins AM_CORES so tests/r0542_frozen_view.py resolves it OFF
    message(STATUS "R0576 usb pad: ON")           # the build scripts' witness (OP-3.4)
endif()
if(AMINDS_USB_PAD2)
    add_compile_definitions(AM_CORES_USB_PAD2=1)  # R0578 (TP-3.1): on EVERY unit (the model's, the port's and the menu's structs change layout); begins AM_CORES so tests/r0542_frozen_view.py resolves it OFF
    message(STATUS "R0578 usb pad2: ON")          # the build scripts' witness
endif()
if(AMINDS_DISK_MENU)
    add_compile_definitions(AMINDS_DISK_MENU=1)
endif()
message(STATUS "R0564 disk menu: ${AMINDS_DISK_MENU}")
if(AMINDS_CORE0_PROBE)
    add_compile_definitions(AM_CORES_C0P=1)   # R0562 (specs/core0_probe.md section 2): every edit of an existing file is under #ifdef AM_CORES_C0P
endif()
if(AMINDS_SMP_CORES)
    # R0542 (ADR-0081 D6.1, D3.2; ADR-0080 D5.3): AM_CORES on every unit (the machine is the cores machine, 5,060,736 bytes), and
    # -mno-outline-atomics on every compile and on the link line, so that no C11 atomic becomes a call to an __aarch64_* helper the -nostdlib
    # link cannot resolve (R-CORES-RMW; W9 rule 6). AM_CORES_FRAME_HASH marks the H and W images (the frame-hash tap, the [BF] line, no
    # presentation window); AM_CORES_FORCE_WAIT marks W (read by board_cores.c alone, for kind=w: ADR-0081 D7.1).
    add_compile_definitions(AM_CORES=1)
    add_compile_options(-mno-outline-atomics)
    add_link_options(-mno-outline-atomics)
    if(AMINDS_BOARD_HASH)
        add_compile_definitions(AM_CORES_FRAME_HASH=1)
    endif()
    if(AMINDS_CORES_FORCE_WAIT)
        add_compile_definitions(AM_CORES_FORCE_WAIT=1)
        # R0542 A1 (ADR-0081 Amendment A1 D18.2, RATIFIED by Francesco 2026-10-12): the W image runs the record queue at a working depth of 32
        # of the 256-slot array, defined on EVERY unit of the image (the machine sources and the wrapper: one value of the macro in the image)
        add_compile_definitions(AM_DEN_DEPTH=32u)
    endif()
    if(AMINDS_CORES_K)
        # R0542 Part B (ADR-0081 D6.1, D10; SPEC 4.1): AM_CORES_SWITCH marks the K image - the machine's class switch
        # (am_machine_cores_set_class), the stage's switch and field-end read, the PMU pair and the K instrument of board_cores.c.
        add_compile_definitions(AM_CORES_SWITCH=1)
        if(AMINDS_CORES_K_ALLP)
            add_compile_definitions(AM_CORES_K_ALLP=1)   # R0555 (ADR-0085 D8.2): board_cores_k_class returns P for every interval
        endif()
        if(AMINDS_CORES_K_PROBE)
            add_compile_definitions(AM_CORES_K_PROBE=1)  # R0558 (ADR-0085 A3 S1): the pace-wait, tmaxf, nb and counter 1 = L2D_CACHE_REFILL
        endif()
    endif()
endif()
message(STATUS "R0542 cores: ${AMINDS_SMP_CORES}, K: ${AMINDS_CORES_K}, FORCE_WAIT: ${AMINDS_CORES_FORCE_WAIT}")

# R0374: the machine model, linked into kernel8.img for the first time.
# src/machine is platform-independent by construction (ADR-0008), so it
# is compiled here unmodified - this campaign's zero-diff requirement is
# literal, and `git diff` on src/machine/ and include/aminds/ is empty.
set(AMINDS_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../..)
include_directories(${AMINDS_ROOT}/include)

add_executable(aminds_rpi4_boot
    boot.S
    uart0.c
    mmu.c
    freestanding.c
    guest.c
    # R0436 (ADR-0044 D3/D5): the VideoCore mailbox framebuffer, the Pi 4
    # implementation of the HAL display sink. Board-specific (BCM2711
    # mailbox), confined to src/hal/rpi4/ per ADR-0008; the board-agnostic
    # boundary is include/aminds/am_display_sink.h. Not hardware-validated
    # here - the mailbox sequence is Francesco's bring-up VERIFY (D4).
    am_fb_rpi4.c
    # R0438 (ADR-0046 D3/D4/D5): the BCM2711 PWM audio device and its SPSC
    # ring, the Pi 4 implementation of the HAL audio sink. Board-specific
    # (BCM2711 PWM/clock/GPIO), confined to src/hal/rpi4/ per ADR-0008; the
    # board-agnostic boundary is include/aminds/am_audio_sink.h. Not
    # hardware-validated here - the device/divisor/format are Francesco's
    # bring-up VERIFY (D5).
    am_audio_rpi4.c
    # R0454 (ADR-0056 D1-D5, D7): the DREQ-paced DMA chain that feeds PWM1's
    # FIFO - the channel, the segment chain with per-segment holds, the
    # self-tests and the fallback. Part 1 (the chain logic) is also compiled
    # on the host by R0454's unit, against a simulated engine; part 2 (the
    # MMIO port) is Francesco's bring-up VERIFY (ADR-0056 D8).
    am_pwm_dma_rpi4.c
    am_audio_rs_window.c   # R0454 (ADR-0056 A3.5): the controller's instrument window, pure
    main.c
    # R0422 (R-c): the keyboard-input platform driver and the
    # platform-neutral packet decoder it drives. am_cia.c and
    # am_kbd_model.c are the machine sources the driver's sinks reach
    # (am_kbd_post_event / am_kbd_post_reset); they compile here
    # unmodified, the same zero-diff discipline as the rest of the
    # model (ADR-0008).
    kbd_input.c
    # R0479: the disk-change gesture. It is listed HERE as well as in the host
    # test, and that is the whole lesson of the cross-link failure R0471 hit:
    # a unit registered in one target only compiles, tests green, and fails at
    # the link of the image that actually ships. Build BOTH targets.
    am_disk_select.c
    # R0463 Gate 3 part 3 (ADR-0059 D4/D5/D6/D9, ADR-0060 S3.4; spec §8.1
    # item 10) - THE STORAGE PATH ENTERS THE IMAGE. am_storage_rpi4.c has no
    # MMIO: this is the same translation unit the host suite links and drives
    # against real FAT images (root CMakeLists.txt, test_storage_rpi4), so the
    # board runs what the host tested, not a replica (ADR-0059 D8).
    #
    # The vendored FatFs is compiled ONLY here and into those host HAL tests
    # (ADR-0060 S3.4, enforced by tests/check_storage_confinement.sh's CMake
    # clause, which allows a third_party/fatfs reference in exactly this file
    # and on a root test_* target line). ffsystem.c and diskio.c are NOT
    # vendored: Aminds writes the disk_* seam itself, in am_storage_rpi4.c.
    #
    # R0463 Gate 3 part 4: am_sd_rpi4.c, the EMMC2 block device, ENTERS THE
    # IMAGE - with the stage that reads the mailbox EMMC2 clock and hands it
    # in (spec §1.1), which is the condition part 3 recorded for its entry.
    # main.c now calls am_sd_rpi4_init/_read/_write/_read_as_found, installs
    # its wait hook (ADR-0059 D3 item 2) and prints its error names (spec §6,
    # I-SD18); its freestanding compilation stays covered by
    # tools/check_rpi4_driver_syntax.sh and its logic by the host suite.
    am_sd_rpi4.c
    am_storage_rpi4.c
    am_sha256.c
    ${AMINDS_ROOT}/third_party/fatfs/ff.c
    ${AMINDS_ROOT}/third_party/fatfs/ffunicode.c
    ${AMINDS_ROOT}/src/hal/am_input_bridge.c
    # R0520 (ADR-0068 D3, D4): the input port - the queue the bridge's sinks
    # push into and the boundary that enters the keyboard and pointing models
    ${AMINDS_ROOT}/src/hal/am_input_port.c
    # R0525 (ADR-0068 Amendment A2): disk-image I/O - the host half (the card,
    # from the published mirror) and the machine half (the disk change and the
    # publication), one HAL unit
    ${AMINDS_ROOT}/src/hal/am_disk_io.c
    # R0529 (ADR-0071): the disk swap's countdown - the drive stays empty for N
    # field boundaries between the eject and the insert; counts, calls nothing
    ${AMINDS_ROOT}/src/hal/am_disk_swap.c
    ${AMINDS_ROOT}/src/machine/am_bus.c
    ${AMINDS_ROOT}/src/machine/am_chipset.c
    ${AMINDS_ROOT}/src/machine/am_cia.c
    # R0518 (ADR-0066): Denise's process, out of am_chipset.c into its own file
    ${AMINDS_ROOT}/src/machine/am_denise.c
    # R0519 (ADR-0067): Paula's output process, out of am_chipset.c and am_bus.c
    ${AMINDS_ROOT}/src/machine/am_paula.c
    ${AMINDS_ROOT}/src/machine/am_kbd_model.c
    # R0471: the controller-port pointing/switch model. The Kickstart
    # stage's ks_on_start binds it and ks_field presents it, so the CROSS
    # image needs it as much as the host library does - and the first
    # build of this image failed to link without it, because R0471's own
    # criterion B14 ("the cross image builds") was never run.
    ${AMINDS_ROOT}/src/machine/am_pointing_model.c
    ${AMINDS_ROOT}/src/machine/am_cpu.c
    ${AMINDS_ROOT}/src/machine/am_drive.c
    ${AMINDS_ROOT}/src/machine/am_machine.c
    ${AMINDS_ROOT}/src/machine/am_memory.c
    ${AMINDS_ROOT}/src/machine/am_timing.c
)
# R0571 (ADR-0092 D2.3, D10.1; spec 1.2): the parser of /aminds/drives.txt, only in an image with the external drives (the target must exist
# before its sources are added, so this stands after the executable, as the menu's and the probe's do, rather than in the option's block).
if(AMINDS_EXT_DRIVES)
    target_sources(aminds_rpi4_boot PRIVATE ${AMINDS_ROOT}/src/hal/am_xd_config.c)
endif()
# R0564 (ADR-0086; spec 9): the menu unit and the generated font, beside am_disk_select.c's role - and, by R0479's lesson above, ALSO in the
# host targets that test them (root CMakeLists.txt, R0564's block). Under the option: an image without the menu does not carry them.
if(AMINDS_DISK_MENU)
    target_sources(aminds_rpi4_boot PRIVATE am_disk_menu.c am_menu_font.c)
endif()
# R0567 (ADR-0089 D1, D2.1; spec 2): the probe's two units, beside the menu's - under the option, so an image without the probe does not carry
# them. By R0479's lesson above their host target is the release's own tests (root CMakeLists.txt, R0567's block).
if(AMINDS_USB_PROBE)
    target_sources(aminds_rpi4_boot PRIVATE pcie_rpi4.c usb_probe.c)
endif()
# R0568 (ADR-0090 D1.1; spec 2): the USB host's units, beside the probe's - under the option. The four worker units carry the flip worker's
# flags (ADR-0084 D1.2) plus -fno-jump-tables and -fno-tree-switch-conversion (no .rodata reachable from core 3: Gate 2 C-7, C2-3); core 0's
# unit and the cells -fno-lto. By R0479's lesson their host targets are the release's own tests (root CMakeLists.txt, R0568's block).
if(AMINDS_USB_HOST)
    target_sources(aminds_rpi4_boot PRIVATE pcie_rpi4.c usb_boot.c smp_usb_ctx.c smp_usb_worker.S usb_worker.c usb_xhci.c usb_enum.c usb_hub.c)
    set_source_files_properties(usb_worker.c usb_xhci.c usb_enum.c usb_hub.c PROPERTIES
        COMPILE_OPTIONS "-fno-lto;-mno-outline-atomics;-fno-jump-tables;-fno-tree-switch-conversion")
    set_source_files_properties(usb_boot.c smp_usb_ctx.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
endif()
# R0573 (KB-3.10): the keyboard glue and the four unit objects of the K range carry the worker's flags plus -fno-tree-loop-distribute-patterns and
# -fno-optimize-sibling-calls (a call through a pointer stays blr + ret); am_keymap.c and am_hostmap.c (core 0's tables; the one function am_keymap_modifier is
# KB-5.7's exception) take -fno-lto so the exception is read from a plain object whose symbols are the source's names.
if(AMINDS_USB_KBD)
    target_sources(aminds_rpi4_boot PRIVATE usb_kbd.c
        ${AMINDS_ROOT}/src/hal/usbhid/am_hid_report.c ${AMINDS_ROOT}/src/hal/usbhid/am_kbd_state.c
        ${AMINDS_ROOT}/src/hal/usbhid/am_packetizer.c ${AMINDS_ROOT}/src/hal/usbhid/am_hid_mount.c
        ${AMINDS_ROOT}/src/hal/usbhid/am_keymap.c ${AMINDS_ROOT}/src/hal/usbhid/am_hostmap.c)
    set_source_files_properties(usb_kbd.c
        ${AMINDS_ROOT}/src/hal/usbhid/am_hid_report.c ${AMINDS_ROOT}/src/hal/usbhid/am_kbd_state.c
        ${AMINDS_ROOT}/src/hal/usbhid/am_packetizer.c ${AMINDS_ROOT}/src/hal/usbhid/am_hid_mount.c PROPERTIES
        COMPILE_OPTIONS "-fno-lto;-mno-outline-atomics;-fno-jump-tables;-fno-tree-switch-conversion;-fno-tree-loop-distribute-patterns;-fno-optimize-sibling-calls")
    set_source_files_properties(${AMINDS_ROOT}/src/hal/usbhid/am_keymap.c ${AMINDS_ROOT}/src/hal/usbhid/am_hostmap.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
endif()
# R0574 (MJ-3.8): the pointing glue and the two unit objects joining the K range (the converter and the pad decoder) carry R0573's list unchanged; the walk and the stored descriptor are CORE 0's
# (boot-time only: usb_boot.c) and take the default flags.
if(AMINDS_USB_PTR)
    target_sources(aminds_rpi4_boot PRIVATE usb_ptr.c
        ${AMINDS_ROOT}/src/hal/usbhid/am_mouse_report.c ${AMINDS_ROOT}/src/hal/usbhid/am_pad_report.c
        ${AMINDS_ROOT}/src/hal/usbhid/am_hid_descriptor.c ${AMINDS_ROOT}/src/hal/usbhid/am_pad_quirk.c)
    set_source_files_properties(usb_ptr.c
        ${AMINDS_ROOT}/src/hal/usbhid/am_mouse_report.c ${AMINDS_ROOT}/src/hal/usbhid/am_pad_report.c PROPERTIES
        COMPILE_OPTIONS "-fno-lto;-mno-outline-atomics;-fno-jump-tables;-fno-tree-switch-conversion;-fno-tree-loop-distribute-patterns;-fno-optimize-sibling-calls")
endif()
# R0576 (OP-3.6; ADR-0090 A5.3): the Pi-only selection and THE WALK JOIN THE K RANGE: both carry R0573's list (KB-3.10); core 0's one boot-time walk of the stored descriptor (MJ-10.1) then runs the
# same object, compiled with these flags (a flag, not an edit: the walk is a pure function; T-PTT re-run on the candidate shows the map unchanged). am_pad_quirk.c stays core 0's.
if(AMINDS_USB_PAD)
    target_sources(aminds_rpi4_boot PRIVATE am_hid_select.c)
    set_source_files_properties(am_hid_select.c ${AMINDS_ROOT}/src/hal/usbhid/am_hid_descriptor.c PROPERTIES
        COMPILE_OPTIONS "-fno-lto;-mno-outline-atomics;-fno-jump-tables;-fno-tree-switch-conversion;-fno-tree-loop-distribute-patterns;-fno-optimize-sibling-calls")
endif()

if(AMINDS_SUBSTRATE_PROBE)
    # R0534 (spec 2.4): the probe unit, compiled WITHOUT LTO. Under the project's
    # -flto the link inlines uart0.c into the probe and an LTO object holds no
    # machine code, so tests/check_substrate_probe.sh R9 (the unit's stores are
    # its stack frame's) could neither read nor trust it; with -fno-lto the unit
    # is real code that calls the LTO-built uart0_* across the unit boundary.
    # The shipped image does not contain the unit.
    target_sources(aminds_rpi4_boot PRIVATE substrate_probe.c)
    set_source_files_properties(substrate_probe.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
endif()

# R0583 (ADR-0094 D3; NP-5.4): the two kernels and the definition that makes am_denise.c and am_paula.c call them (above, R0583_SIMD_NEON)
if(R0583_SIMD_NEON)
    target_sources(aminds_rpi4_boot PRIVATE ${AMINDS_ROOT}/src/machine/am_den_neon.S ${AMINDS_ROOT}/src/machine/am_pa_neon.S)
    target_compile_definitions(aminds_rpi4_boot PRIVATE AM_SIMD_NEON=1)
    set(R0583_EXPECT_SIMD neon)
else()
    set(R0583_EXPECT_SIMD scalar)
endif()

if(AMINDS_SMP)
    # R0535 (ADR-0074 D1.1, spec 2.7): core 0's side compiled WITHOUT LTO, as the
    # probe's is, and for the same reason: tests/check_smp_release.sh R2/R3 read
    # the unit's object (exactly one sev after dc cvac and dsb sy; every dc civac
    # followed at once by dsb sy and the load), and an LTO object holds no
    # machine code. smp_entry.S is assembly; -flto does not apply to it. The
    # shipped image contains neither file.
    target_sources(aminds_rpi4_boot PRIVATE smp_rpi4.c smp_entry.S)
    set_source_files_properties(smp_rpi4.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
endif()

if(AMINDS_SMP_BARRIER)
    # R0536 (ADR-0075 D1): core 0's side compiled WITHOUT LTO, as smp_rpi4.c is and for the same reason
    # (tests/check_smp_barrier.sh reads the unit's object); smp_bar_worker.S is the workers' loop. Neither is in any OFF image.
    target_sources(aminds_rpi4_boot PRIVATE smp_bar.c smp_bar_worker.S)
    set_source_files_properties(smp_bar.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
endif()

if(AMINDS_SMP_CORES)
    # R0542 (ADR-0081 D2, D3, D17): the worker - the machine's am_cores.c compiled WITHOUT LTO (D3.2: the lock's exclusive pair then sits in
    # am_lock_take and am_lock_try alone, so W9 rule 7 is a fixed list; the precedent of smp_rpi4.c and smp_bar.c), the assembly loop
    # entered from smp_idle on core 1, its descriptor, the HAL printers of the cores stage and ONE wrapper unit: the forced-wait wrapper in W,
    # the K wrapper in K (R0542 Part B: it brackets each step call with the PMU pair and publishes the K cell), the neutral one in C and H.
    # No OFF image contains any of them.
    target_sources(aminds_rpi4_boot PRIVATE ${AMINDS_ROOT}/src/machine/am_cores.c smp_den_worker.S smp_den_ctx.c board_cores.c)
    set_source_files_properties(${AMINDS_ROOT}/src/machine/am_cores.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
    if(AMINDS_CORES_FORCE_WAIT)
        target_sources(aminds_rpi4_boot PRIVATE smp_den_worker_main_fw.c)
    elseif(AMINDS_CORES_K)
        target_sources(aminds_rpi4_boot PRIVATE smp_den_worker_main_k.c)
    else()
        target_sources(aminds_rpi4_boot PRIVATE smp_den_worker_main.c)
    endif()
    if(AMINDS_FLIP_CORE)
        # R0546 (ADR-0084 D1.2, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"; SPEC 2.2): the flip worker on
        # core 2 - its assembly entry, its descriptor and shared block, and its one C unit compiled WITHOUT LTO (the F-rules read its machine code in
        # the linked ELF: tests/check_flip_worker.sh; the precedent of am_cores.c). The cores image already carries -mno-outline-atomics everywhere.
        target_sources(aminds_rpi4_boot PRIVATE smp_flip_worker.S smp_flip_ctx.c smp_flip_worker_main.c)
        set_source_files_properties(smp_flip_worker_main.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
    endif()
endif()

if(AMINDS_FLIP_CAL)
    # R0546 (ADR-0084 D9.1; SPEC 2.2): THE CALIBRATION IMAGE - the flip worker without a machine run and without Denise's worker (no board_cores.c,
    # no am_cores.c): the same three worker files, the worker's unit -fno-lto and -mno-outline-atomics (D1.2; this image is not a cores image, so
    # the option is not global here), and core 0's calibration program (flip_cal.c, Gate 3 part A commit A5).
    target_sources(aminds_rpi4_boot PRIVATE smp_flip_worker.S smp_flip_ctx.c smp_flip_worker_main.c flip_cal.c)
    set_source_files_properties(smp_flip_worker_main.c PROPERTIES COMPILE_OPTIONS "-fno-lto;-mno-outline-atomics")
endif()

if(AMINDS_BOARD_HASH)
    # R0522 (ADR-0070 D2-D4): the buffer, and the shared record unit the host
    # tools link too; the build identity, regenerated on every build
    target_sources(aminds_rpi4_boot PRIVATE
        board_hash.c
        ${AMINDS_ROOT}/src/hal/am_input_record.c)
    set(_r0522_id_dir ${CMAKE_CURRENT_BINARY_DIR}/generated/build_identity)
    add_custom_target(aminds_build_identity
        COMMAND ${CMAKE_COMMAND} -DAMINDS_SRC=${AMINDS_ROOT}
                -DAMINDS_OUT=${_r0522_id_dir}/am_build_identity.h
                -P ${AMINDS_ROOT}/tools/build_identity.cmake
        BYPRODUCTS ${_r0522_id_dir}/am_build_identity.h
        COMMENT "R0522: the build identity (commit, dirty flag)")
    target_include_directories(aminds_rpi4_boot PRIVATE ${_r0522_id_dir})
    add_dependencies(aminds_rpi4_boot aminds_build_identity)
endif()

# R0460 (ADR-0057 D2/D5, RATIFIED 2026-09-12): the PMU measurement
# instrument SHIPS, in every image. The image's own layout is what the
# sitting measures, so a measurement build whose layout differed from the
# shipped one would measure the wrong thing (D6.1, alternative (F)). The
# file's research half - the per-engine profile's cycle source - stays
# behind AM_ENGINE_PROFILE inside the file itself.
target_sources(aminds_rpi4_boot PRIVATE am_pmu_rpi4.c)

if(AMINDS_ENGINE_PROFILE)
    # The research instrument's model-side accumulators (platform-
    # independent). Its board-specific half is in am_pmu_rpi4.c above.
    target_sources(aminds_rpi4_boot PRIVATE
        ${AMINDS_ROOT}/src/machine/am_engine_profile.c
    )
endif()

# freestanding.c IMPLEMENTS memset and memcpy. At -O2 a compiler will
# recognise those loops as memset/memcpy and replace them with calls -
# to themselves - until the 16 KiB stack is gone. -fno-builtin does not
# reliably prevent it; loop distribution is a separate pass. Gate 4
# disassembles the object and proves neither function calls itself.
set_source_files_properties(freestanding.c PROPERTIES
    COMPILE_OPTIONS "-fno-tree-loop-distribute-patterns")
set_target_properties(aminds_rpi4_boot PROPERTIES SUFFIX ".elf")

# R0463 Gate 3 part 3: ff.h, ffconf.h and diskio.h, for am_storage_rpi4.c and
# for FatFs itself. PRIVATE, on this target only - nothing else in the image
# may see them (ADR-0060 S3.4).
target_include_directories(aminds_rpi4_boot PRIVATE ${AMINDS_ROOT}/third_party/fatfs)

# R0463 Gate 3 part 3 (spec §8.1 item 10, I-SD13) - THE IMAGE KEEPS THE
# STORAGE PATH ON PURPOSE.
#
# Nothing calls it yet: this part deliberately wires no stage, because the
# load and the write-back need R0462's medium (ADR-0061 ratified, its Gate 3
# not built). Under -flto the link therefore sees five entry points that
# nobody references and is entitled to discard them, the vendored FatFs with
# them - leaving an image whose storage path exists only in the source tree,
# and ADR-0059 D3's boot-image clause guarding a path the image does not
# carry.
#
# --undefined names each entry point as an undefined symbol the link must
# resolve, which it does from am_storage_rpi4.c. It is the smallest mechanism
# that says what is meant: KEEP IT, and say so in the build rather than in a
# comment. A fake caller in main.c would have been the alternative and was
# rejected - it would be code that exists to defeat an optimiser, in the one
# file the wiring release must edit honestly.
#
# tools/check_rpi4_boot_image.sh asserts, in the cross `verify`, that all five
# are actually defined in the linked ELF: a retention that silently stops
# working must FAIL, not ship. When the stage calls them for real, this block
# becomes unnecessary and goes (I-SD13's own trigger).
#
# Gate 3 part 4: the BLOCK DEVICE's entry points join the list, and the list
# stays. In the Kickstart image the stage now calls all of these for real, so
# the retention is redundant THERE - but every other configuration compiles
# the stage out (it lives behind AMINDS_KICKSTART), and in those images the
# retention is still the only thing that carries the storage path. Keeping one
# list means the boot-image check asserts the same eleven symbols on every
# image, instead of a clause that quietly means different things in different
# builds. I-SD13 stays open on those terms.
foreach(_r0463_sym am_storage_list am_storage_load am_storage_status
                   am_storage_writeback am_storage_error_name
                   am_sd_rpi4_init am_sd_rpi4_read am_sd_rpi4_write
                   am_sd_rpi4_set_wait_hook am_sd_rpi4_read_as_found
                   am_sd_rpi4_error_name)
    target_link_options(aminds_rpi4_boot PRIVATE "-Wl,--undefined=${_r0463_sym}")
endforeach()

target_link_options(aminds_rpi4_boot PRIVATE
    -nostdlib
    -T ${CMAKE_CURRENT_SOURCE_DIR}/link.ld
)
if(AMINDS_CORE0_PROBE)
    # R0562 (specs/core0_probe.md section 4): the present drain's bracket without touching src/machine - the linker redirects the call to core0_probe.c's wrapper (which calls __real_). The probe is HAL-only:
    # no src/machine file is edited (the record digests are not bracketed: specs/core0_probe.md section 4, ADR-0085 Amendment A4).
    target_sources(aminds_rpi4_boot PRIVATE core0_probe.c)
    target_link_options(aminds_rpi4_boot PRIVATE -Wl,--wrap=am_bus_present)
endif()
set_target_properties(aminds_rpi4_boot PROPERTIES
    LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/link.ld
)

add_custom_command(
    TARGET aminds_rpi4_boot POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary
            $<TARGET_FILE:aminds_rpi4_boot>
            ${CMAKE_CURRENT_BINARY_DIR}/kernel8.img
    COMMENT "Producing kernel8.img"
)

add_custom_target(verify
    COMMAND ${CMAKE_COMMAND} -E echo "Checking aminds_rpi4_boot.elf..."
    COMMAND ${CMAKE_COMMAND} -E env
            RPI4_OBJDUMP=${CMAKE_OBJDUMP}
            RPI4_READELF=${RPI4_READELF}
            RPI4_NM=${RPI4_TOOLCHAIN_BIN}/aarch64-none-elf-nm
            bash ${CMAKE_CURRENT_SOURCE_DIR}/../../../tools/check_rpi4_boot_image.sh
            --expect-simd ${R0583_EXPECT_SIMD}
            $<TARGET_FILE:aminds_rpi4_boot>
            ${CMAKE_CURRENT_BINARY_DIR}/kernel8.img
    DEPENDS aminds_rpi4_boot
    COMMENT "R0123 Host-Side static bring-up checks"
)


# R0460 (ADR-0057 D3): candidate C4's contract, asserted at build time. A
# pinned pattern that stops matching must FAIL THE BUILD, never fall
# through to *(.text*) and leave a policy that looks applied and is not.
if(AMINDS_LAYOUT STREQUAL "pin")
    add_custom_command(
        TARGET aminds_rpi4_boot POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E env
                RPI4_NM=${CMAKE_NM}
                bash ${AMINDS_ROOT}/tools/check_layout_pin.sh
                $<TARGET_FILE:aminds_rpi4_boot>
        COMMENT "R0460 C4: asserting the pinned hot path's order"
        VERBATIM)
endif()
