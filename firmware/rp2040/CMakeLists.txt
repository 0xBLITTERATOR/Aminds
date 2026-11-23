# firmware/rp2040/CMakeLists.txt - R0424 (R-d), Solution B keyboard firmware.
#
# The RP2040 producer of the packet stream (ADR-0034 D4 as amended by A2,
# R0566): its own glue (src/main.c: TinyUSB and the Pico SDK) and TinyUSB's
# configuration (include/tusb_config.h). The portable units it runs - the
# virtual keyboard MCU - live in src/hal/usbhid/ and are proven in the root
# build's host tests (tests/hal/usbhid/). NOT part of the host `verify`: it
# targets a freestanding MCU. THIS file builds the on-device image, which
# is Francesco's to flash and validate.
#
#   cmake -B build-rp2040 -S firmware/rp2040 \
#         -DPICO_SDK_PATH=/path/to/pico-sdk
#   cmake --build build-rp2040        # -> aminds_kbd.uf2
#
cmake_minimum_required(VERSION 3.13)
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)   # from the Pico SDK; Francesco provides
project(aminds_kbd C CXX ASM)
# R0472 Gate 4 diagnostic switch (explained beside its use below). TinyUSB's
# log level is read from the variable LOG inside pico_sdk_init()
# (pico-sdk lib/tinyusb/hw/bsp/rp2040/family.cmake), so it is set first.
option(AMINDS_TUSB_LOG "Diagnostic: TinyUSB log and stdio on UART1 GP4" OFF)
if(AMINDS_TUSB_LOG)
    set(LOG 2)
endif()
pico_sdk_init()

set(AMINDS_USBHID ${CMAKE_SOURCE_DIR}/../../src/hal/usbhid)   # R0566 (ADR-0034 A2.3): the portable units
add_executable(aminds_kbd
    src/main.c                # USB HID host + wiring (SDK glue)
    ${AMINDS_USBHID}/am_kbd_state.c       # the state machine (host-tested)
    ${AMINDS_USBHID}/am_packetizer.c      # the packetizer (host-tested)
    ${AMINDS_USBHID}/am_keymap.c          # HID usage -> Amiga raw position table
    ${AMINDS_USBHID}/am_hostmap.c         # R0564: HID usage -> host function table (host-tested)
    ${AMINDS_USBHID}/am_hid_report.c      # HID report SET -> key EDGES (host-tested)
    ${AMINDS_USBHID}/am_hid_mount.c       # HID interfaces -> keyboard presence (host-tested)
    ${AMINDS_USBHID}/am_mouse_report.c    # R0473: boot MOUSE report -> pointing events (host-tested)
    ${AMINDS_USBHID}/am_hid_descriptor.c  # R0472: the HID report-descriptor walk (host-tested)
    ${AMINDS_USBHID}/am_pad_report.c      # R0472: pad report -> SW_STATE (host-tested)
    ${AMINDS_USBHID}/am_pad_quirk.c       # R0472 C-PAD3: the Competition Pro's stored descriptor (host-tested)
)
target_include_directories(aminds_kbd PRIVATE
    include
    ${AMINDS_USBHID}                    # R0566: the units' headers, which src/main.c includes by name
    ${CMAKE_SOURCE_DIR}/../../include   # for aminds/am_packet.h, shared verbatim
)
target_link_libraries(aminds_kbd PRIVATE
    pico_stdlib
    tinyusb_host tinyusb_board
    hardware_pio hardware_uart
)
# 2026-09-03: stdio must NOT share uart0 with the packet stream. That
# wire carries 5-byte frames to the Pi and nothing else; one SDK printf
# or panic message inside a frame would reach the Pi as a corrupt packet
# and read, on the validation report, as a baud or wiring fault. USB
# stdio is off too: this device is a USB HOST, and enabling both roles
# on one controller is not what the firmware is for.
pico_enable_stdio_usb(aminds_kbd 0)

# R0472 Gate 4 (2026-10-03): a DIAGNOSTIC build, OFF by default, never the
# image of record. The Speedlink Competition Pro never reaches
# tuh_hid_mount_cb on the Pico (zero packets in two sittings, while keyboard
# and mouse work with the same firmware), and TinyUSB stops silently at
# whichever enumeration step fails. ON routes stdio, and TinyUSB's own log
# at level 2, to UART1 on GP4 (pin 6) - a SEPARATE wire from the packet
# stream on uart0/GP0, so the reason above still holds for that wire.
#   cmake -B build-rp2040-diag -S firmware/rp2040 -DPICO_SDK_PATH=... -DAMINDS_TUSB_LOG=ON
if(AMINDS_TUSB_LOG)
    target_compile_definitions(aminds_kbd PRIVATE
        AMINDS_TUSB_LOG=1
        PICO_DEFAULT_UART=1 PICO_DEFAULT_UART_TX_PIN=4 PICO_DEFAULT_UART_RX_PIN=5)
    pico_enable_stdio_uart(aminds_kbd 1)
else()
    pico_enable_stdio_uart(aminds_kbd 0)
endif()

pico_add_extra_outputs(aminds_kbd)   # produces the .uf2
