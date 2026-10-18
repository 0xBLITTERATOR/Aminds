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
# R0546 Gate 4 finding B1-HANG, option A (Francesco, 2026-10-16, "1": the first option of the finding's section 8): the sixteenth term, NOT
# AMINDS_FLIP_DIAG - a diagnostic kernel is never the shipped configuration (its recipes type -DAMINDS_SMP_CORES=ON); OFF, its default, computes
# what the condition computed before. The option is below the flip core's three.
# R0546 B1-HANG, the layout lottery (Francesco, 2026-10-18, "ok test con più disposizioni"; docs/gate4_lottery.md): the seventeenth term, NOT
# AMINDS_FLIP_LOT - a lottery kernel is never the shipped configuration (its recipes type -DAMINDS_SMP_CORES=ON); OFF, its default, computes what
# the condition computed before. The option is below AMINDS_FLIP_DIAG.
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
   AND NOT AMINDS_NO_MUSIC AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_FLIP_CAL
   AND NOT AMINDS_FLIP_DIAG AND NOT AMINDS_FLIP_LOT)
    set(_aminds_cores_default ON)
endif()
option(AMINDS_SMP_CORES "R0542 (ADR-0081 D6), default ON for the shipped configuration since R0543 (ADR-0082 D1): Denise's replay on core 1 - the machine built with AM_CORES, core 1 running the worker (needs AMINDS_SMP and AMINDS_KICKSTART_ROM; -DAMINDS_SMP_CORES=OFF = the pre-R0543 image, byte for byte)" ${_aminds_cores_default})
option(AMINDS_CORES_K "R0542 (ADR-0081 D6, D10): the tripwire image's instrument - the class switch, the PMU pair on core 1, the [CK] lines (needs AMINDS_SMP_CORES and AMINDS_KICKSTART_ROM; refused with AMINDS_BOARD_HASH)" OFF)
option(AMINDS_CORES_FORCE_WAIT "R0542 (ADR-0081 D13): the forced-wait image - a fixed-LFSR delay of lfsr % 4,697 ticks before each step call on core 1, and (R0542 A1, ADR-0081 Amendment A1 D18-D19) the hold before it and a working depth of 32 (needs AMINDS_SMP_CORES and AMINDS_BOARD_HASH; refused with AMINDS_CORES_K)" OFF)

# R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D8.1-D8.4; specs/flip_core.md 2.2) - THE FLIP CORE. Three options, all
# OFF through Gate 3 (D8.4: with all three OFF every image is byte-identical to the base, the shipped Kickstart image included); the macros begin
# AM_CORES (D8.1: tests/r0542_frozen_view.py resolves the AM_CORES* conditionals OFF for the frozen checks). Their refusals, (14)-(20), follow
# R0542's thirteen below; the banner tokens sit after smp-cores=on's place.
option(AMINDS_FLIP_CORE "R0546 (ADR-0084 D1, D3, D4): the flip worker on core 2, the cells, the N buffers and core 0's publication (AM_CORES_FLIP; needs AMINDS_SMP and AMINDS_SMP_CORES or AMINDS_FLIP_CAL; OFF through Gate 3)" OFF)
option(AMINDS_FLIP_CUT "R0546 (ADR-0084 D6): the buffer switch at the field marker (AM_CORES_FLIP_CUT; needs AMINDS_FLIP_CORE and AMINDS_KICKSTART_ROM; OFF through Gate 3)" OFF)
option(AMINDS_FLIP_CAL "R0546 (ADR-0084 D9): the calibration image of sitting (a) - no machine (AM_CORES_FLIP_CAL; needs AMINDS_FLIP_CORE; refused with AMINDS_KICKSTART_ROM, AMINDS_SMP_CORES, AMINDS_BOARD_HASH)" OFF)
# R0546 Gate 4 finding B1-HANG (docs/gate4_finding_b1_hang.md), option A, chosen by Francesco 2026-10-16 ("1", read as option A, the first of section
# 8's list) - THE DIAGNOSTIC KERNELS, A RESEARCH-ONLY INPUT, NEVER A PRODUCT. OFF (the default, and the value of the shipped recipe and of every other
# recipe) compiles nothing. D1: H_guard = 12,000 us (M's value, AM_FC_CAL_H_GUARD_US) in place of annotation A-1's 1,000 us; D2: D1 and phi = 0 in
# place of A-1's -4,907 us (the run sheet's third kernel is D2 with -DAMINDS_FLIP_CUT=OFF). Outside ADR-0084's numbers BY DESIGN, as the diagnosis of
# a stop; nothing is judged on these kernels (releases/R0546_Flip_Core/docs/gate4_diag_kernels.md). The sixteenth deny term of the cores default
# above; refusals (21) below; the banner token flip-diag=D1|D2 (D4|D5 below); the definitions AM_CORES_FLIP_DIAG_HG12 and AM_CORES_FLIP_DIAG_PHI0 (smp_flip_ctx.h).
# The bisection's second round (2026-10-17, the cut implicated: docs/gate4_finding_b1_hang.md Addendum 1; docs/gate4_diag2_kernels.md), both D2 with
# the cut and needing AMINDS_FLIP_CUT=ON: D4, D2 and a per-field trace of core 0's cut path on the console from field 3,700
# (AM_CORES_FLIP_DIAG_TRACE, main.c); D5, D2 with ks_cut called directly by fb_on_frame instead of through the hook (AM_CORES_FLIP_DIAG_DIRECT).
# The last round (Francesco, 2026-10-17: "a"; docs/gate4_diag3_kernels.md), both D2 with the cut and with D2's .data/.bss layout byte for byte (the
# build compares them by nm): D6, D2 and a busy-wait at the marker and the governor with D4's print cost, from field 3,700, no new data
# (AM_CORES_FLIP_DIAG_PACE; flip_diag_pace.c without LTO, main.c); D7, D2 and core 0's breadcrumbs in an area outside .data/.bss with core 3's watchdog (AM_CORES_FLIP_DIAG_WATCH;
# flip_diag_watch.c without LTO, in .text.boot; core 3 leaves smp_idle - ADR-0084 D1.1's "core 3 idle" departed from for this diagnosis only).
# The fourth round (Francesco, 2026-10-17: "R0546: D9 e D8"; docs/gate4_finding_b1_hang.md Addendum 3 C6; docs/gate4_diag4_kernels.md): D9, D2 with the
# wait hook removed from the publication's clean only, D2's .data/.bss layout byte for byte (the build compares them by nm) (AM_CORES_FLIP_DIAG_NOHOOK,
# am_fb_rpi4.c). D8 is not a value: as specified it cannot keep D2's layout (docs/gate4_diag4_kernels.md section 5), and it waits for his decision.
# The fifth round (Francesco, 2026-10-17: "R0546: D10."; docs/gate4_finding_b1_hang.md Addendum 4 D3; docs/gate4_diag5_kernels.md), both D7 with the
# cut and with D2's .data/.bss layout byte for byte (the build compares them by nm): D10 (value DA), D7 and pc breadcrumbs through the wait hook's path - around
# every DMA, PWM and UART register read, at the publication's clean's line address at each hook call, the append, the cleans and barriers, the
# fallback - with core 3's field trigger, its dump of .data, g_chain, g_audio and the 17 control blocks, and its labelled register probes
# (AM_CORES_FLIP_DIAG_WATCH, AM_CORES_FLIP_DIAG_HOOK and AM_CORES_FLIP_DIAG_HOOKALL; am_fb_rpi4.c, am_audio_rpi4.c, am_pwm_dma_rpi4.c, kbd_input.c,
# uart0.c, main.c, flip_diag_watch.c); D10r, D10 with the crumbs around the register reads only (no AM_CORES_FLIP_DIAG_HOOKALL). Their values are DA
# (D10; A, ten in hexadecimal) and DR (D10r): the banner's token keeps D2's two characters, because a longer one moves the disk name's tail merge in
# .rodata and with it .data (docs/gate4_diag5_kernels.md section 5). Both link with a WPA partition target of 10,775 (below; measured, section 5).
set(AMINDS_FLIP_DIAG OFF CACHE STRING "R0546 B1-HANG option A: DIAGNOSTIC kernels only - OFF (default), D1 (H_guard 12 ms), D2 (D1 and phi 0), D4 (D2 and the cut path's trace), D5 (D2 with ks_cut called directly), D6 (D2 and D4's print cost as a busy-wait), D7 (D2 and core 3's breadcrumb watchdog), D9 (D2 without the wait hook in the publication's clean), DA (kernel D10: D7 and the wait hook's breadcrumbs, core 3's dump and probes), DR (kernel D10r: D10 with the register reads' breadcrumbs only); needs AMINDS_FLIP_CORE with AMINDS_SMP_CORES (D4-DR also AMINDS_FLIP_CUT); never a product")
set_property(CACHE AMINDS_FLIP_DIAG PROPERTY STRINGS OFF D1 D2 D4 D5 D6 D7 D9 DA DR)
# R0546 B1-HANG, THE LAYOUT LOTTERY (Francesco, 2026-10-18, verbatim: "ok test con più disposizioni"; docs/gate4_lottery.md) - DIAGNOSTIC AND
# CANDIDATE kernels only, never a product. U<nn>: the F kernel (State of the Art, cut on, A-1's numbers) LINKED at placement nn; X<nn>: the same plus
# D9's change (the publication's clean without the wait hook, AM_CORES_FLIP_DIAG_NOHOOK; every other caller keeps it) - the CANDIDATE fix, which
# drops one "every wait feeds the FIFO" call site of ADR-0056 and as a product needs an ADR-0056 annotation and his decision. The placement is
# link-time only (the compiled code is F's or X00's): a generated copy of link.ld with four pads - A before .text's inputs (all code), B after
# LTO partition 0's .text (the machine against the HAL glue), C inside .data (g_clean_stride and g_fc_virt_req against their cache line), E
# before .bss (whole pages: .bss, the stacks) - from the table _aminds_lot_rows below; row 00 is (0,0,0,0), so U00 is F byte for byte. No
# banner token (it would make U00 differ from F): the 13-character image name says the variant, and refusal (22) ties it to the value. The
# seventeenth deny term of the cores default; refusals (22) below.
set(AMINDS_FLIP_LOT OFF CACHE STRING "R0546 B1-HANG layout lottery: DIAGNOSTIC/CANDIDATE kernels only - OFF (default), U00-U15 (F at placement nn; U00 is F), X00-X15 (F with D9's change, the candidate fix, at placement nn); needs the F recipe with -DAMINDS_SMP_CORES=ON and the image name r0546-lot-<value> (U00: r0546-bench-f); never a product")
set_property(CACHE AMINDS_FLIP_LOT PROPERTY STRINGS OFF
    U00 U01 U02 U03 U04 U05 U06 U07 U08 U09 U10 U11 U12 U13 U14 U15
    X00 X01 X02 X03 X04 X05 X06 X07 X08 X09 X10 X11 X12 X13 X14 X15)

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
    if(AMINDS_FLIP_DIAG)
        string(APPEND _img_cfg " flip-diag=${AMINDS_FLIP_DIAG}")   # R0546 B1-HANG option A: the diagnostic kernel says which one it is
    endif()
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
if(NOT AMINDS_FLIP_DIAG MATCHES "^(OFF|D1|D2|D4|D5|D6|D7|D9|DA|DR)$")           # (21)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_DIAG=${AMINDS_FLIP_DIAG} is refused - the diagnostic kernels of finding B1-HANG are OFF, D1, D2, D4, D5, D6, D7, D9, DA (D10) or DR (D10r). Type -DAMINDS_FLIP_DIAG=OFF (or leave it out).")
endif()
if(AMINDS_FLIP_DIAG AND NOT AMINDS_FLIP_CORE)                                   # (21)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_DIAG=${AMINDS_FLIP_DIAG} needs AMINDS_FLIP_CORE=ON - a diagnostic kernel changes the flip core's numbers (finding B1-HANG, option A). Type -DAMINDS_FLIP_CORE=ON -DAMINDS_SMP_CORES=ON.")
endif()
if(AMINDS_FLIP_DIAG AND AMINDS_FLIP_CAL)                                        # (21)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_DIAG=${AMINDS_FLIP_DIAG} with AMINDS_FLIP_CAL=ON is refused - the diagnostic kernels are the F kernel's code with a number changed, not the calibration image. Type -DAMINDS_FLIP_CAL=OFF.")
endif()
if((AMINDS_FLIP_DIAG STREQUAL "D4" OR AMINDS_FLIP_DIAG STREQUAL "D5") AND NOT AMINDS_FLIP_CUT)   # (21)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_DIAG=${AMINDS_FLIP_DIAG} needs AMINDS_FLIP_CUT=ON - D4 traces and D5 calls the cut at the field marker (finding B1-HANG, option A). Type -DAMINDS_FLIP_CUT=ON.")
endif()
if((AMINDS_FLIP_DIAG STREQUAL "D6" OR AMINDS_FLIP_DIAG STREQUAL "D7") AND NOT AMINDS_FLIP_CUT)   # (21)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_DIAG=${AMINDS_FLIP_DIAG} needs AMINDS_FLIP_CUT=ON - D6 and D7 are D2 with the cut at the field marker, the image that stops (finding B1-HANG, option A). Type -DAMINDS_FLIP_CUT=ON.")
endif()
if(AMINDS_FLIP_DIAG STREQUAL "D9" AND NOT AMINDS_FLIP_CUT)                     # (21)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_DIAG=${AMINDS_FLIP_DIAG} needs AMINDS_FLIP_CUT=ON - D9 changes the publication's clean of the cut, the image that stops (finding B1-HANG, option A). Type -DAMINDS_FLIP_CUT=ON.")
endif()
if(AMINDS_FLIP_DIAG MATCHES "^(DA|DR)$" AND NOT AMINDS_FLIP_CUT)                # (21)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_DIAG=${AMINDS_FLIP_DIAG} needs AMINDS_FLIP_CUT=ON - DA (D10) and DR (D10r) instrument the wait hook inside the publication's clean of the cut, the image that stops (finding B1-HANG, option A). Type -DAMINDS_FLIP_CUT=ON.")
endif()
# R0546 B1-HANG, the layout lottery (Francesco, 2026-10-18, "ok test con più disposizioni"; docs/gate4_lottery.md): REFUSALS (22). A lottery kernel
# is the F kernel (or F with D9's change) at another placement, so everything but the placement must be F's: the flip core with the cut, no
# diagnostic value, no vsync probe, F's configuration string on State of the Art, and the image name that says the variant.
if(NOT AMINDS_FLIP_LOT MATCHES "^(OFF|[UX](0[0-9]|1[0-5]))$")                   # (22)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_LOT=${AMINDS_FLIP_LOT} is refused - the layout lottery's kernels are OFF, U00-U15 or X00-X15 (finding B1-HANG). Type -DAMINDS_FLIP_LOT=OFF (or leave it out).")
endif()
if(AMINDS_FLIP_LOT AND (NOT AMINDS_FLIP_CORE OR NOT AMINDS_FLIP_CUT))           # (22)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_LOT=${AMINDS_FLIP_LOT} needs AMINDS_FLIP_CORE=ON and AMINDS_FLIP_CUT=ON - the lottery places the F kernel, the image that stops (finding B1-HANG). Type -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_SMP_CORES=ON.")
endif()
if(AMINDS_FLIP_LOT AND AMINDS_FLIP_DIAG)                                        # (22)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_LOT=${AMINDS_FLIP_LOT} with AMINDS_FLIP_DIAG=${AMINDS_FLIP_DIAG} is refused - a lottery kernel is F's code (X: with D9's change alone), not a diagnostic kernel's. Type -DAMINDS_FLIP_DIAG=OFF.")
endif()
if(AMINDS_FLIP_LOT AND AMINDS_VSYNC_PROBE)                                      # (22)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_LOT=${AMINDS_FLIP_LOT} with AMINDS_VSYNC_PROBE=ON is refused - the F recipe types it OFF. Type -DAMINDS_VSYNC_PROBE=OFF.")
endif()
set(_aminds_lot_cfg "layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk=State of the Art (Spaceballs).adf")
if(AMINDS_FLIP_LOT AND NOT _img_cfg STREQUAL _aminds_lot_cfg)                   # (22)
    message(FATAL_ERROR "R0546: AMINDS_FLIP_LOT=${AMINDS_FLIP_LOT} with the configuration [${_img_cfg}] is refused - a lottery kernel is the F kernel on State of the Art, whose configuration is [${_aminds_lot_cfg}]. Type the F recipe (build_lot_images.sh).")
endif()
if(AMINDS_FLIP_LOT)
    if(AMINDS_FLIP_LOT STREQUAL "U00")
        set(_aminds_lot_name "r0546-bench-f")   # U00 is the F kernel itself, byte for byte: its name is F's
    else()
        string(TOLOWER "r0546-lot-${AMINDS_FLIP_LOT}" _aminds_lot_name)
    endif()
    if(NOT AMINDS_IMAGE_NAME STREQUAL _aminds_lot_name)                         # (22)
        message(FATAL_ERROR "R0546: AMINDS_FLIP_LOT=${AMINDS_FLIP_LOT} with the image name ${AMINDS_IMAGE_NAME} is refused - the banner carries no lottery token (U00 must be F byte for byte), so the 13-character name says the variant. Type -DAMINDS_IMAGE_NAME=${_aminds_lot_name}.")
    endif()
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
    # R0546 B1-HANG option A: the diagnostic kernels' definitions (smp_flip_ctx.h); refusals (21) above
    if(AMINDS_FLIP_DIAG MATCHES "^(D1|D2|D4|D5|D6|D7|D9|DA|DR)$")
        add_compile_definitions(AM_CORES_FLIP_DIAG_HG12=1)
    endif()
    if(AMINDS_FLIP_DIAG MATCHES "^(D2|D4|D5|D6|D7|D9|DA|DR)$")
        add_compile_definitions(AM_CORES_FLIP_DIAG_PHI0=1)
    endif()
    if(AMINDS_FLIP_DIAG STREQUAL "D4")
        add_compile_definitions(AM_CORES_FLIP_DIAG_TRACE=1)    # D4: the cut path's trace (main.c, am_fb_rpi4.c)
    endif()
    if(AMINDS_FLIP_DIAG STREQUAL "D5")
        add_compile_definitions(AM_CORES_FLIP_DIAG_DIRECT=1)   # D5: ks_cut called directly by fb_on_frame
    endif()
    if(AMINDS_FLIP_DIAG STREQUAL "D6")
        add_compile_definitions(AM_CORES_FLIP_DIAG_PACE=1)     # D6: D4's print cost as a busy-wait, no new data (flip_diag_pace.c, main.c)
    endif()
    if(AMINDS_FLIP_DIAG MATCHES "^(D7|DA|DR)$")
        add_compile_definitions(AM_CORES_FLIP_DIAG_WATCH=1)    # D7: the breadcrumbs and core 3's watchdog (flip_diag_watch.c, main.c, am_fb_rpi4.c, guest.c, smp_entry.S)
    endif()
    if(AMINDS_FLIP_DIAG MATCHES "^(DA|DR)$")
        add_compile_definitions(AM_CORES_FLIP_DIAG_HOOK=1)     # DA (D10), DR (D10r): the register reads' pc crumbs, the field trigger, the dump and the probes (flip_diag_watch.c, am_audio_rpi4.c, am_pwm_dma_rpi4.c, uart0.c, am_fb_rpi4.c, main.c)
    endif()
    if(AMINDS_FLIP_DIAG STREQUAL "DA")
        add_compile_definitions(AM_CORES_FLIP_DIAG_HOOKALL=1)  # DA (D10): the hook path's other pc crumbs (main.c, am_fb_rpi4.c, am_audio_rpi4.c, am_pwm_dma_rpi4.c, kbd_input.c)
    endif()
    if(AMINDS_FLIP_DIAG STREQUAL "D9" OR AMINDS_FLIP_LOT MATCHES "^X")
        add_compile_definitions(AM_CORES_FLIP_DIAG_NOHOOK=1)   # D9, and the lottery's X kernels (D9's change on F): the publication's clean without the wait hook (am_fb_rpi4.c)
    endif()
endif()
message(STATUS "R0546 flip: ${AMINDS_FLIP_CORE}, cut: ${AMINDS_FLIP_CUT}, cal: ${AMINDS_FLIP_CAL}")
if(AMINDS_FLIP_DIAG)
    message(STATUS "R0546 flip diag: ${AMINDS_FLIP_DIAG} (a DIAGNOSTIC kernel of finding B1-HANG, not a product)")
endif()
# R0546 B1-HANG, the layout lottery (docs/gate4_lottery.md): THE PLACEMENT TABLE, one row "A:B:C:E" (bytes) per variant 00-15. Row 00 is F's own
# placement. A and B are multiples of 16 (the alignment of every LTO partition's .text, so the code moves whole) with A mod 64 = 16 (nn mod 4) and
# B mod 64 = 16 (nn div 4): the sixteen pairs of offsets within a 64-byte line once each; A up to 816 and A + B up to 1,168, under the 1,284 bytes
# between F's last code and the vectors at 0x116000, so the vectors, .rodata and everything after stay where F has them. C = 4 (5 nn mod 16): the
# sixteen 4-byte slots of g_clean_stride's 64-byte line once each. E = 4,096 ((nn mod 4 + nn div 4) mod 4): .bss, the stacks and g_machine at F's
# page or 1-3 pages up (L1D/L2 set indices), a Latin square against the two code residues. A row's link script is generated from link.ld at
# configure time (the anchors must each occur once, or the configure fails); link.ld itself is unchanged and every other image links it as before.
set(_aminds_ld ${CMAKE_CURRENT_SOURCE_DIR}/link.ld)
if(AMINDS_FLIP_LOT)
    set(_aminds_lot_rows "0:0:0:0;464:192:20:4096;96:384:40:8192;560:128:60:12288;128:336:16:4096;592:80:36:8192;224:272:56:12288;688:16:12:0;256:224:32:8192;720:416:52:12288;352:160:8:0;816:352:28:4096;384:112:48:12288;16:304:4:0;480:48:24:4096;112:240:44:8192")
    string(SUBSTRING "${AMINDS_FLIP_LOT}" 1 2 _aminds_lot_nn)
    math(EXPR _aminds_lot_i "1${_aminds_lot_nn} - 100")
    list(GET _aminds_lot_rows ${_aminds_lot_i} _aminds_lot_row)
    string(REPLACE ":" ";" _aminds_lot_f "${_aminds_lot_row}")
    list(GET _aminds_lot_f 0 _aminds_lot_a)
    list(GET _aminds_lot_f 1 _aminds_lot_b)
    list(GET _aminds_lot_f 2 _aminds_lot_c)
    list(GET _aminds_lot_f 3 _aminds_lot_e)
    file(READ ${CMAKE_CURRENT_SOURCE_DIR}/link.ld _aminds_lot_ld)
    set(_aminds_lot_t0 "        *(.text) *(.text.*)\n")
    set(_aminds_lot_t1 "        . += ${_aminds_lot_a};   /* R0546 lottery ${AMINDS_FLIP_LOT}: pad A, all code */\n        *.ltrans0.ltrans.o(.text)\n        . += ${_aminds_lot_b};   /* pad B: the machine against LTO partition 0 (the HAL glue) */\n        *(.text) *(.text.*)\n")
    set(_aminds_lot_d0 "    .data      : { *(.data) *(.data.*) } :data\n")
    set(_aminds_lot_d1 "    .data      : { . += ${_aminds_lot_c}; *(.data) *(.data.*) } :data   /* R0546 lottery ${AMINDS_FLIP_LOT}: pad C */\n    . += ${_aminds_lot_e};   /* pad E: .bss in whole pages */\n")
    foreach(_aminds_lot_anchor _aminds_lot_t0 _aminds_lot_d0)
        string(FIND "${_aminds_lot_ld}" "${${_aminds_lot_anchor}}" _aminds_lot_p0)
        string(FIND "${_aminds_lot_ld}" "${${_aminds_lot_anchor}}" _aminds_lot_p1 REVERSE)
        if(_aminds_lot_p0 EQUAL -1 OR NOT _aminds_lot_p0 EQUAL _aminds_lot_p1)
            message(FATAL_ERROR "R0546: the layout lottery's anchor '${${_aminds_lot_anchor}}' is not in link.ld exactly once - the pads cannot be placed (docs/gate4_lottery.md).")
        endif()
    endforeach()
    string(REPLACE "${_aminds_lot_t0}" "${_aminds_lot_t1}" _aminds_lot_ld "${_aminds_lot_ld}")
    string(REPLACE "${_aminds_lot_d0}" "${_aminds_lot_d1}" _aminds_lot_ld "${_aminds_lot_ld}")
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/link_r0546_lot.ld.tmp "${_aminds_lot_ld}")
    configure_file(${CMAKE_CURRENT_BINARY_DIR}/link_r0546_lot.ld.tmp ${CMAKE_CURRENT_BINARY_DIR}/link_r0546_lot.ld COPYONLY)
    set(_aminds_ld ${CMAKE_CURRENT_BINARY_DIR}/link_r0546_lot.ld)
    if(AMINDS_FLIP_LOT MATCHES "^X")
        set(_aminds_lot_kind "a CANDIDATE-fix kernel (D9's change)")
    else()
        set(_aminds_lot_kind "a DIAGNOSTIC kernel (F's code)")
    endif()
    message(STATUS "R0546 flip lottery: ${AMINDS_FLIP_LOT} (pads A=${_aminds_lot_a} B=${_aminds_lot_b} C=${_aminds_lot_c} E=${_aminds_lot_e}; ${_aminds_ld}) - ${_aminds_lot_kind} of finding B1-HANG, not a product")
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
        if(AMINDS_FLIP_DIAG STREQUAL "D6")
            # R0546 B1-HANG, DIAGNOSTIC kernel D6 only: D4's print cost as a busy-wait, WITHOUT LTO, no data object (docs/gate4_diag3_kernels.md)
            target_sources(aminds_rpi4_boot PRIVATE flip_diag_pace.c)
            set_source_files_properties(flip_diag_pace.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
        endif()
        if(AMINDS_FLIP_DIAG MATCHES "^(D7|DA|DR)$")
            # R0546 B1-HANG, DIAGNOSTIC kernel D7 only: the recorder and core 3's watchdog, WITHOUT LTO and -Os, all of it in .text.boot (the gap
            # before .text's 2,048-aligned start), no data object, no memset (docs/gate4_diag3_kernels.md) [DA, DR: the same unit with its D10 parts]
            target_sources(aminds_rpi4_boot PRIVATE flip_diag_watch.c)
            set_source_files_properties(flip_diag_watch.c PROPERTIES COMPILE_OPTIONS "-fno-lto;-Os;-fno-tree-loop-distribute-patterns")
        endif()
        if(AMINDS_FLIP_DIAG MATCHES "^(DA|DR)$")
            # R0546 B1-HANG, DIAGNOSTIC kernels D10 (DA) and D10r (DR) only: THE LINK'S WPA PARTITION TARGET, so that D2's .data/.bss layout is kept
            # (docs/gate4_diag5_kernels.md section 5, measured). GCC's balanced partitioner closes a partition beyond 9/8 of its target
            # (lto-min-partition, 10,000 by default: 11,250); D10's crumbs put partition 0 at 11,336 estimated insns (D10r 11,297), past it, which
            # moves am_sd_rpi4_set_wait_hook and fifteen .bss objects into the next partition (D8's shift). With a target of 10,775 the cut is
            # 12,121, partition 0 keeps every function and every data object D2 gives it, in D2's order, and nm shows D2's data layout byte for
            # byte; 10,700-10,875 all do (the build compares with D2), 10,775 is the middle. The other partitions are re-cut (14 in place of 15),
            # which moves code and the order of some .rodata constants, not data. A diagnostic link option only; no other image carries it.
            target_link_options(aminds_rpi4_boot PRIVATE "--param=lto-min-partition=10775")
        endif()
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
    -T ${_aminds_ld}
)
set_target_properties(aminds_rpi4_boot PROPERTIES
    LINK_DEPENDS ${_aminds_ld}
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
