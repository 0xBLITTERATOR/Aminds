#include <stddef.h>
#include "smp_flip_ctx.h"
_Static_assert(offsetof(smp_flip_ctx_t, shared) == FCTX_SHARED, "smp_flip_worker.S loads the shared block's address at FCTX_SHARED");
smp_flip_ctx_t g_flip_ctx __attribute__((aligned(128)));
