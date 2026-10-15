/* smp_flip_ctx.h - R0546 Gate 1 PROTOTYPE: the flip worker's descriptor, one word (the address of the shared block), filled by core 0 before the start flag. */
#ifndef AMINDS_HAL_RPI4_SMP_FLIP_CTX_H
#define AMINDS_HAL_RPI4_SMP_FLIP_CTX_H
#include <stdint.h>
typedef struct smp_flip_ctx { uint64_t shared; } smp_flip_ctx_t;
extern smp_flip_ctx_t g_flip_ctx;
#define FCTX_SHARED 0
#endif
