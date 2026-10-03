/* Scratch instrument: counts RESET-instruction executions (cpu.reset_line
 * rising edges) over a Reference run, and machine resets (frame rewinds). */
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_display_sink.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static am_machine_t g_m; static unsigned char g_rom[262144]; static am_disk_medium_t g_med;
static unsigned fields=0, want=0; static int done=0;
static void on_line(void *c, const am_display_line_t *l){(void)c;(void)l;}
static void on_frame(void *c){(void)c; fields++; if(fields>=want) done=1;}
static int load(const char*p,unsigned char*b,size_t cap,size_t*got){FILE*f=fopen(p,"rb");if(!f)return -1;*got=fread(b,1,cap,f);fclose(f);return 0;}
int main(int argc,char**argv){
  size_t n; am_display_sink_t ds; memset(&ds,0,sizeof ds); unsigned long long steps=0, resets=0; int prev=0; uint64_t lastcck=0; unsigned long long rewinds=0;
  if(argc<4)return 2; want=(unsigned)atoi(argv[3]);
  if(am_machine_init(&g_m)!=AM_OK)return 3;
  if(load(argv[1],g_rom,sizeof g_rom,&n))return 2; if(am_memory_load_rom(&g_m.memory,g_rom,(uint32_t)n)!=AM_OK)return 3;
  if(am_machine_reset(&g_m)!=AM_OK)return 3;
  if(load(argv[2],g_med.bytes,sizeof g_med.bytes,&n))return 2; if(am_machine_disk_insert(&g_m,&g_med)!=AM_OK)return 3;
  ds.on_line=on_line; ds.on_frame=on_frame; am_machine_attach_display_sink(&g_m,&ds);
  while(!done){ if(am_machine_step(&g_m)!=AM_OK)return 5; steps++;
    if(g_m.cpu.reset_line && !prev){ resets++; printf("RESET instruction at field %u vpos %u pc=%08x\n",fields,(unsigned)g_m.timing.vpos,(unsigned)g_m.cpu.pc); }
    prev=g_m.cpu.reset_line; if(g_m.timing.cck<lastcck) rewinds++; lastcck=g_m.timing.cck; }
  printf("fields %u steps %llu RESET_instructions %llu timing_rewinds %llu\n",fields,steps,resets,rewinds); return 0; }
