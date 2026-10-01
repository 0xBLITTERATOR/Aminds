#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_bus.h"
/* Blit-start rate: BLTSIZE writes (CPU, via the bus trace) per scanline and per frame.
   Prints, per 250 frames: blits in the window, max per frame, max per single scanline,
   and the number of lines with >=2 starts. Then the global maxima with their frame/vpos. */
static am_machine_t g_m; static am_disk_medium_t g_med; static unsigned char g_rom[262144];
static am_bus_trace_record_t g_rec[65536]; static am_bus_trace_t g_tr;
int main(int argc,char**argv){ am_machine_t *m=&g_m; FILE *f; size_t n; unsigned fr,hi; unsigned long long limit; uint32_t seen=0;
    unsigned win_blits=0,win_maxframe=0,win_maxline=0,win_lines2=0,frame_blits=0,line_blits=0; unsigned cur_vpos=9999, cur_fr=0; unsigned gmaxline=0,gmaxline_fr=0,gmaxline_vp=0,gmaxframe=0,gmaxframe_fr=0; unsigned long long total=0;
    hi=atoi(argv[3]);
    f=fopen(argv[1],"rb"); n=fread(g_rom,1,sizeof g_rom,f); fclose(f); f=fopen(argv[2],"rb"); if(fread(g_med.bytes,1,sizeof g_med.bytes,f)!=AM_DISK_MEDIUM_BYTES) return 3; fclose(f);
    am_machine_init(m); am_memory_load_rom(&m->memory,g_rom,(uint32_t)n); am_machine_reset(m); am_machine_disk_insert(m,&g_med);
    if(am_bus_trace_attach(&m->bus,&g_tr,g_rec,65536u)!=AM_OK) return 6;
    for(fr=1;fr<=hi;fr++){ limit=(unsigned long long)fr*AM_TIMING_CCK_PER_FRAME_PAL; frame_blits=0;
        while(m->timing.cck<limit){ uint32_t i; if(am_machine_step(m)!=AM_OK) return 4;
            for(i=seen;i<g_tr.count;i++){ am_bus_trace_record_t*r=&g_rec[i]; if(r->is_write && (r->address&0xFFFFFFu)==0xDFF058u){
                    /* vpos of the write: approximate by the machine's vpos now (the step just ended) */
                    unsigned vp=m->timing.vpos;
                    if(vp!=cur_vpos || fr!=cur_fr){ if(line_blits>win_maxline) win_maxline=line_blits; if(line_blits>=2) win_lines2++; if(line_blits>gmaxline){gmaxline=line_blits;gmaxline_fr=fr;gmaxline_vp=cur_vpos;} line_blits=0; cur_vpos=vp; cur_fr=fr; }
                    line_blits++; frame_blits++; win_blits++; total++; } }
            if(g_tr.count>=60000u){ seen=0; g_tr.count=0; } else seen=g_tr.count; }
        if(frame_blits>win_maxframe) win_maxframe=frame_blits; if(frame_blits>gmaxframe){gmaxframe=frame_blits;gmaxframe_fr=fr;}
        if(fr%250==0){ printf("frames %5u-%5u: blits %6u  max/frame %4u  max/line %2u  lines>=2: %u\n",fr-249,fr,win_blits,win_maxframe,win_maxline,win_lines2); win_blits=win_maxframe=win_maxline=win_lines2=0; } }
    printf("TOTAL blits %llu; max per frame %u (frame %u); max per scanline %u (frame %u, vpos %u); trace dropped %u\n",total,gmaxframe,gmaxframe_fr,gmaxline,gmaxline_fr,gmaxline_vp,g_tr.dropped);
    return 0; }
