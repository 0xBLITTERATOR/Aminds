#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include <stdio.h>
#include <string.h>
static am_machine_t g; static am_line_t l;
static void w16(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static void reg(am_machine_t *m, uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&m->chipset, off, v); }
static void resume(am_machine_t *m)
{
    (void)am_memory_set_overlay(&m->memory, 0);
    reg(m, 0x080, 0u); reg(m, 0x082, 0x2F00u); reg(m, 0x088, 0u);
    w16(m, 0x1000u, 0x60FEu);
    m->cpu.pc = 0x1000u;
}
static int setup(am_machine_t *m)
{
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK || am_machine_reset(m) != AM_OK) return 0;
    w16(m, 0x2F00u, 0xFFFFu); w16(m, 0x2F02u, 0xFFFEu);
    resume(m);
    return 1;
}
int main(void){
  int n, j; am_status_t st;
  for (n = 63; n <= 66; n += 1) {
    if(!setup(&g)) return 2; memset(&l,0,sizeof l);
    (void)am_line_attach(&g,&l); (void)am_machine_line(&g,&l);
    for (j=0;j<n;j++) { st=am_machine_reset(&g); if (st!=AM_OK) { printf("reset %d st=%d\n",j,(int)st); break; } }
    resume(&g);
    st=am_machine_line(&g,&l);
    printf("n=%d first line call st=%d digests=%u fifo=%u barriers=%u\n",n,(int)st,g.n_reset_digests,am_bus_den_closed_count(&g.bus),l.barriers);
    for (j=0;j<3;j++){ st=am_machine_line(&g,&l); printf("   again st=%d digests=%u fifo=%u barriers=%u\n",(int)st,g.n_reset_digests,am_bus_den_closed_count(&g.bus),l.barriers);} 
    st=am_machine_step(&g); printf("   step st=%d fifo=%u\n",(int)st,am_bus_den_closed_count(&g.bus));
    (void)am_line_detach(&g,&l);
    st=am_line_attach(&g,&l); printf("   reattach st=%d digests=%u\n",(int)st,g.n_reset_digests);
    st=am_machine_line(&g,&l); printf("   line after reattach st=%d barriers=%u\n",(int)st,l.barriers); (void)am_line_detach(&g,&l);
  }
  return 0;
}
