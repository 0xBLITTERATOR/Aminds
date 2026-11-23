/*
 * ref_dm_wrap.c - R0569 T-LN-LOOK's reference: R0564's text code, VERBATIM (ref/am_disk_menu_r0564.c, a copy of
 * src/hal/rpi4/am_disk_menu.c as it is at the base of R0569 (last changed by c04efd0b), pinned by sha256 in
 * test_dm_longname_look.c), compiled in its own translation unit with its twelve public symbols renamed by the macros below, so
 * that the base composer and the new one link into one executable and can be compared cell for cell. Only the names change; the
 * file is not edited (a copy whose hash differs fails at start-up).
 */
#define am_disk_menu_init             r0564_am_disk_menu_init
#define am_disk_menu_filter_key       r0564_am_disk_menu_filter_key
#define am_disk_menu_filter_pointing  r0564_am_disk_menu_filter_pointing
#define am_disk_menu_reset            r0564_am_disk_menu_reset
#define am_disk_menu_host             r0564_am_disk_menu_host
#define am_disk_menu_host_step        r0564_am_disk_menu_host_step
#define am_disk_menu_counters         r0564_am_disk_menu_counters
#define am_disk_menu_drv_poll         r0564_am_disk_menu_drv_poll
#define am_disk_menu_drv_view         r0564_am_disk_menu_drv_view
#define am_disk_menu_drv_outcome      r0564_am_disk_menu_drv_outcome
#define am_disk_menu_drv_answered     r0564_am_disk_menu_drv_answered
#define am_dm_row_text                r0564_am_dm_row_text
#include "ref/am_disk_menu_r0564.c"
