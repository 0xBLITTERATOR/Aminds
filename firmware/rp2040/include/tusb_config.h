/*
 * tusb_config.h - TinyUSB configuration for the RP2040 keyboard host
 * (R0424, R-d). Skeleton for the Pico-SDK build; not compiled host-side.
 * Host mode, HID host enabled, one hub tier for through-a-hub keyboards.
 */
#ifndef TUSB_CONFIG_H
#define TUSB_CONFIG_H

#define CFG_TUSB_MCU          OPT_MCU_RP2040
#define CFG_TUSB_OS           OPT_OS_PICO

// Aggiungi queste righe per definire la modalità della porta USB (Host)
#define CFG_TUSB_RHPORT0_MODE (OPT_MODE_HOST)
// Se in futuro vorrai usare anche la seconda porta USB come Device, decommenta:
// #define CFG_TUSB_RHPORT1_MODE (OPT_MODE_DEVICE)

#define CFG_TUH_ENABLED       1     /* USB HOST */
#define CFG_TUH_HID           4     /* up to 4 HID interfaces */
#define CFG_TUH_HUB           1
#define CFG_TUH_DEVICE_MAX    (CFG_TUH_HUB ? 5 : 1)
#define CFG_TUH_ENUMERATION_BUFSIZE 256

#endif /* TUSB_CONFIG_H */
