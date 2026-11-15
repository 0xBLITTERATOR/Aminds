#include <stdio.h>
#include <stddef.h>
#include "aminds/am_machine.h"
#define O(t,f) printf("%-40s %8zu\n", #t "." #f, offsetof(t,f))
int main(void){
  O(am_machine_t,cpu); O(am_machine_t,memory); O(am_machine_t,timing); O(am_machine_t,chipset); O(am_machine_t,bus);
  printf("sizeof chipset %zu bus %zu machine %zu\n", sizeof(am_chipset_t), sizeof(am_bus_t), sizeof(am_machine_t));
  O(am_chipset_t,aud_lc); O(am_chipset_t,aud_per); O(am_chipset_t,aud_percnt_stored); O(am_chipset_t,aud_state); O(am_chipset_t,aud_quiet);O(am_chipset_t,aud_lencnt);O(am_chipset_t,aud_datpend);O(am_chipset_t,aud_outsample);O(am_chipset_t,aud_vol);O(am_chipset_t,aud_dr);
  O(am_chipset_t,intreq); O(am_chipset_t,dmacon); O(am_chipset_t,clxdat); O(am_chipset_t,den_rec); O(am_chipset_t,den_hpos); O(am_chipset_t,clx_merged); O(am_chipset_t,aud_lazy_debt); O(am_chipset_t,aud_lazy_left);
  O(am_chipset_t,dma_slot_taken);
  return 0;}
