/*
 * pads_iface.h - R0576 Gate 3 (T-PADGLUE): THE NAMES THE GLUE TESTS ASSUME, in one place. The specification names usbh_ptr_pad_walk, the pipe record's field pm (0 none, n = slot + 1),
 * stat.px[16] with OP-11.2's indices, USBH_REC_PADCLS, the pool of 8 slots (map, last word, used flag), the combined word, the last-sent word and the dirty flag (OP-6.4, OP-6.5,
 * OP-7.5), without naming the C members of the glue's state; they are macros here.
 */
#ifndef R0576_PADS_IFACE_H
#define R0576_PADS_IFACE_H

#include "usb_host.h"
#include "usb_cells.h"

#define PXS          (usbh_state.ptr)
#define PX(i)        (PXS.px[(i)])                   /* the LIVE px words (the snapshot is usb_cells_t.stat.px[], same indices) */
#define SLOT_USED(i) (PXS.ps[(i)].used)
#define SLOT_SW(i)   (PXS.ps[(i)].sw)
#define SLOT_MAP(i)  (PXS.ps[(i)].map)
#define COMB()       ((uint32_t)PXS.pd_comb)
#define SENT()       ((uint32_t)PXS.pd_sent)
#define DIRTY()      ((uint32_t)PXS.pd_dirty)
#define NSLOTS       8                               /* OP-6.4: AM_HID_MOUNT_SLOTS */

/* stat.px[] (OP-11.2), spec order, TX_ prefixed so that the glue's own names cannot clash */
enum { TX_WALK = 0, TX_DRV, TX_NOTJOY, TX_STRUCT, TX_OTHER, TX_FULL, TX_MOUNT, TX_UNMOUNT, TX_RID, TX_OR, TX_DEFER, TX_FLUSH, TX_COLL, TX_DTMAX, TX_PRJ, TX_MFULL, TX_N };

#endif
