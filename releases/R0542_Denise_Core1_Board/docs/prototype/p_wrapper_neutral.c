/* PROTOTYPE (scratch): the neutral wrapper unit (W4: stdint, stddef, machine headers). */
#include <stdint.h>
#include <stddef.h>
#include "aminds/am_cores.h"
void smp_den_worker_main(am_cores_t *c)
{
    (void)am_cores_worker_run(c);
}
