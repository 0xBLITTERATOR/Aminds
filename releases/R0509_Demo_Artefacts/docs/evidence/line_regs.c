#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_bus.h"
static am_machine_t g_m; static am_disk_medium_t g_med; static unsigned char g_rom[262144];
static am_bus_trace_record_t g_rec[65536]; static am_bus_trace_t g_tr;
/* last values seen written (read from the chipset at the end of the step that wrote them) */
static uint16_t L_con0,L_con1,L_amod,L_bmod,L_cmod; static uint32_t L_apt,L_cpt,L_dpt;
int main(int argc,char**argv){ am_machine_t *m=&g_m; FILE *f; size_t n; unsigned fr,lo,hi; unsigned long long limit; uint32_t seen=0;
    lo=atoi(argv[3]); hi=atoi(argv[4]);
    f=fopen(argv[1],"rb"); n=fread(g_rom,1,sizeof g_rom,f); fclose(f); f=fopen(argv[2],"rb"); if(fread(g_med.bytes,1,sizeof g_med.bytes,f)!=AM_DISK_MEDIUM_BYTES) return 3; fclose(f);
    am_machine_init(m); am_memory_load_rom(&m->memory,g_rom,(uint32_t)n); am_machine_reset(m); am_machine_disk_insert(m,&g_med);
    for(fr=1;fr<=hi;fr++){ limit=(unsigned long long)fr*AM_TIMING_CCK_PER_FRAME_PAL;
        if(fr==lo){ if(am_bus_trace_attach(&m->bus,&g_tr,g_rec,65536u)!=AM_OK) return 6; }
        while(m->timing.cck<limit){ uint32_t i; int w40=0,w42=0,w50=0,w52=0,w48=0,w4A=0,w54=0,w56=0,w64=0,w62=0,w60=0,w58=0; if(am_machine_step(m)!=AM_OK) return 4;
            if(fr<lo) continue;
            for(i=seen;i<g_tr.count;i++){ am_bus_trace_record_t*r=&g_rec[i]; if(!r->is_write) continue; switch(r->address&0xFFFFFFu){ case 0xDFF040:w40=1;break; case 0xDFF042:w42=1;break; case 0xDFF050:w50=1;break; case 0xDFF052:w52=1;break; case 0xDFF048:w48=1;break; case 0xDFF04A:w4A=1;break; case 0xDFF054:w54=1;break; case 0xDFF056:w56=1;break; case 0xDFF064:w64=1;break; case 0xDFF062:w62=1;break; case 0xDFF060:w60=1;break; case 0xDFF058:w58=1;break; default:break; } }
            if(g_tr.count>=60000u){ seen=0; g_tr.count=0; } else seen=g_tr.count;
            /* capture BEFORE a possible BLTSIZE in the same step: if BLTSIZE also written this step, the pointer values may be post-blit - flag it */
            if(w40) L_con0=m->chipset.blt_con0; if(w42) L_con1=m->chipset.blt_con1; if(w64) L_amod=m->chipset.blt_mod[0]; if(w62) L_bmod=m->chipset.blt_mod[1]; if(w60) L_cmod=m->chipset.blt_mod[2];
            if((w50||w52)&&!w58) L_apt=m->chipset.blt_pt[0]; if((w48||w4A)&&!w58) L_cpt=m->chipset.blt_pt[2]; if((w54||w56)&&!w58) L_dpt=m->chipset.blt_pt[3];
            if(w58 && (L_con1&1u)) printf("f%u L con0=%04X con1=%04X apt=%04X amod=%d bmod=%d cmod=%d cpt=%06X dpt=%06X h=%u w=%u same_step_ptr=%d\n",fr,L_con0,L_con1,(unsigned)(L_apt&0xFFFF),(int16_t)L_amod,(int16_t)L_bmod,(int16_t)L_cmod,(unsigned)L_cpt,(unsigned)L_dpt,(unsigned)m->chipset.blt_height,(unsigned)m->chipset.blt_width,(w48||w4A||w50||w52)); } }
    return 0; }
