/* the explorer's glue: FC_YIELD becomes a switch to the scheduler */
#ifndef FC_CELLS_CTX_H
#define FC_CELLS_CTX_H
void fc_yield_hook(void);
#define FC_YIELD() fc_yield_hook()
#include "fc_cells.h"
#endif
