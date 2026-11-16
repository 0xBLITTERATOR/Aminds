/* deny.c - RESEARCH ONLY: counts the 68000's refused chip-bus slots by cause in a field window. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
extern unsigned long long am_rs_deny[8];
static am_machine_t m; static am_disk_medium_t medA; static uint8_t rom[262144];
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"rb");fread(rom,1,262144,f);fclose(f);f=fopen(argv[2],"rb");fread(medA.bytes,1,sizeof medA.bytes,f);fclose(f);
  uint32_t f0=strtoul(argv[3],0,0),f1=strtoul(argv[4],0,0);
  am_machine_init(&m); am_memory_load_rom(&m.memory,rom,sizeof rom); am_machine_reset(&m); am_machine_disk_insert(&m,&medA);
  int z=0;
  while(m.timing.frame<f1){ if(!z && m.timing.frame>=f0){ memset(am_rs_deny,0,sizeof am_rs_deny); z=1; }
    if(am_machine_step(&m)!=AM_OK){puts("STEP FAILED");return 4;} }
  unsigned long long t=am_rs_deny[1]+am_rs_deny[2]+am_rs_deny[3];
  printf("fields %u..%u: CPU slot checks refused by bitplanes %llu, copper %llu, blitter %llu (refused total %llu); granted %llu\n",f0,f1,am_rs_deny[1],am_rs_deny[2],am_rs_deny[3],t,am_rs_deny[4]);
  printf("  share of refusals: bitplanes %.1f%%, copper %.1f%%, blitter %.1f%%\n",100.0*am_rs_deny[1]/t,100.0*am_rs_deny[2]/t,100.0*am_rs_deny[3]/t);
  printf("  refused colour clocks per field: %.0f (a field is 70824 colour clocks)\n",(double)t/(f1-f0));
  return 0;
}
