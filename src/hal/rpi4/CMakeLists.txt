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
    # Reaches boot.S too (it is preprocessed): the MDCR_EL2 trap clear.
    add_compile_definitions(AM_ENGINE_PROFILE)
endif()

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
    # R0440 (ADR-0048 D1/D2/D6): the BCM2711 DMA channel that copies each
    # converted line into the framebuffer, so the copy leaves Core 0. Driven
    # from am_fb_rpi4.c and from nowhere else; board-specific (BCM2711 DMA
    # controller), confined to src/hal/rpi4/ per ADR-0008. Not
    # hardware-validated here - the channel the firmware grants, the
    # 0xC000_0000 alias and the cache coherency are Francesco's bring-up
    # VERIFY (D4); the arithmetic is proven host-side inside `verify`
    # (releases/R0440_Display_DMA_Line_Copy/tests/host/test_dma_arith.c).
    am_dma_rpi4.c
    # R0438 (ADR-0046 D3/D4/D5): the BCM2711 PWM audio device and its SPSC
    # ring, the Pi 4 implementation of the HAL audio sink. Board-specific
    # (BCM2711 PWM/clock/GPIO), confined to src/hal/rpi4/ per ADR-0008; the
    # board-agnostic boundary is include/aminds/am_audio_sink.h. Not
    # hardware-validated here - the device/divisor/format are Francesco's
    # bring-up VERIFY (D5).
    am_audio_rpi4.c
    main.c
    # R0422 (R-c): the keyboard-input platform driver and the
    # platform-neutral packet decoder it drives. am_cia.c and
    # am_kbd_model.c are the machine sources the driver's sinks reach
    # (am_kbd_post_event / am_kbd_post_reset); they compile here
    # unmodified, the same zero-diff discipline as the rest of the
    # model (ADR-0008).
    kbd_input.c
    ${AMINDS_ROOT}/src/hal/am_input_bridge.c
    ${AMINDS_ROOT}/src/machine/am_bus.c
    ${AMINDS_ROOT}/src/machine/am_chipset.c
    ${AMINDS_ROOT}/src/machine/am_cia.c
    ${AMINDS_ROOT}/src/machine/am_kbd_model.c
    ${AMINDS_ROOT}/src/machine/am_cpu.c
    ${AMINDS_ROOT}/src/machine/am_machine.c
    ${AMINDS_ROOT}/src/machine/am_memory.c
    ${AMINDS_ROOT}/src/machine/am_timing.c
)

if(AMINDS_ENGINE_PROFILE)
    # The instrument's two halves: the model-side accumulators (platform-
    # independent) and the A72 PMU cycle source (board-specific, ADR-0008).
    target_sources(aminds_rpi4_boot PRIVATE
        am_pmu_rpi4.c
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

target_link_options(aminds_rpi4_boot PRIVATE
    -nostdlib
    -T ${CMAKE_CURRENT_SOURCE_DIR}/link.ld
)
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
            $<TARGET_FILE:aminds_rpi4_boot>
            ${CMAKE_CURRENT_BINARY_DIR}/kernel8.img
    DEPENDS aminds_rpi4_boot
    COMMENT "R0123 Host-Side static bring-up checks"
)
