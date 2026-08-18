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

add_compile_options(
    -Wall -Wextra -Werror
    -ffreestanding
    -fno-builtin
    -mgeneral-regs-only
)

add_executable(aminds_rpi4_boot
    boot.S
    uart0.c
    main.c
)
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
            bash ${CMAKE_CURRENT_SOURCE_DIR}/../../../tools/check_rpi4_boot_image.sh
            $<TARGET_FILE:aminds_rpi4_boot>
            ${CMAKE_CURRENT_BINARY_DIR}/kernel8.img
    DEPENDS aminds_rpi4_boot
    COMMENT "R0123 Host-Side static bring-up checks"
)
