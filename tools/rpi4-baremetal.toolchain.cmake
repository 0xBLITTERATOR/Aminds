# tools/rpi4-baremetal.toolchain.cmake
#
# CMake toolchain file for cross-compiling the R0123 Raspberry Pi 4
# bare-metal bootstrap (src/hal/rpi4/). Reserved for exactly this
# purpose since R0002 - see tools/README.md.
#
# Usage (from the repository root; CMAKE_TOOLCHAIN_FILE must be an
# absolute path - CMake does not reliably resolve a relative one
# against the repository root here):
#   cmake -B build-rpi4 -S src/hal/rpi4 \
#         -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake"
#
# Defaults to the Arm GNU Toolchain (aarch64-none-elf, freestanding, no
# libc) confirmed present on the project owner's own machine at
# RPI4_TOOLCHAIN_BIN below. Override with
# -DRPI4_TOOLCHAIN_BIN=/path/to/bin if installed elsewhere.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

if(NOT DEFINED RPI4_TOOLCHAIN_BIN)
    set(RPI4_TOOLCHAIN_BIN
        "$ENV{HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin"
        CACHE PATH "Directory containing aarch64-none-elf-gcc and friends")
endif()

set(CMAKE_C_COMPILER   "${RPI4_TOOLCHAIN_BIN}/aarch64-none-elf-gcc")
set(CMAKE_ASM_COMPILER "${RPI4_TOOLCHAIN_BIN}/aarch64-none-elf-gcc")
set(CMAKE_OBJCOPY      "${RPI4_TOOLCHAIN_BIN}/aarch64-none-elf-objcopy" CACHE FILEPATH "objcopy")
set(CMAKE_OBJDUMP      "${RPI4_TOOLCHAIN_BIN}/aarch64-none-elf-objdump" CACHE FILEPATH "objdump")
set(RPI4_READELF       "${RPI4_TOOLCHAIN_BIN}/aarch64-none-elf-readelf" CACHE FILEPATH "readelf")

# A freestanding binary linked with a custom linker script cannot pass
# CMake's default "try_compile as an executable" compiler sanity check
# (there is no _start/entry CMake's own probe program expects). Falling
# back to a static-library try-compile is the standard CMake pattern
# for bare-metal toolchain files.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_FIND_ROOT_PATH "${RPI4_TOOLCHAIN_BIN}/..")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
