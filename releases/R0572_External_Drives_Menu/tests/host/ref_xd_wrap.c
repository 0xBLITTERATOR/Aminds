/*
 * ref_xd_wrap.c - R0572 T-XD-IDENT's reference: R0569's menu unit (R0564 + Amendment A2) VERBATIM (ref/am_disk_menu_r0569.c, a copy of
 * src/hal/rpi4/am_disk_menu.c at main f53ce3b4, which is R0569's text), compiled in its own translation unit WITHOUT AM_EXT_DRIVES and with
 * its public symbols renamed, so that the base composer and the new one link into one executable and are compared cell for cell. Only the
 * names change; the copy is pinned by sha256 in test_xd_menu.c (a copy whose hash differs fails at start-up).
 */
#undef AM_EXT_DRIVES
#define am_disk_menu_init             r0569_am_disk_menu_init
#define am_disk_menu_filter_key       r0569_am_disk_menu_filter_key
#define am_disk_menu_filter_pointing  r0569_am_disk_menu_filter_pointing
#define am_disk_menu_reset            r0569_am_disk_menu_reset
#define am_disk_menu_host             r0569_am_disk_menu_host
#define am_disk_menu_host_step        r0569_am_disk_menu_host_step
#define am_disk_menu_counters         r0569_am_disk_menu_counters
#define am_disk_menu_drv_poll         r0569_am_disk_menu_drv_poll
#define am_disk_menu_drv_view         r0569_am_disk_menu_drv_view
#define am_disk_menu_drv_outcome      r0569_am_disk_menu_drv_outcome
#define am_disk_menu_drv_answered     r0569_am_disk_menu_drv_answered
#define am_dm_row_text                r0569_am_dm_row_text
#include "ref/am_disk_menu_r0569.c"
