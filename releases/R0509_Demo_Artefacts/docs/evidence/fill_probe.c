/* fill_probe: snapshot ring slot 4 (0x63588..0x66760) of frame 6750 at the
   moment the fill blit is set up (BLTCON0 write = 0x09F0 seen on the bus)
   and after it completes; write both as PNG-ready raw files; also run a
   reference exclusive fill (AHRM: carry toggles on each set bit scanning
   right-to-left per row... the blitter fills along the word stream in DESC
   order: from the last word of the last row backward) over the pre-fill
   bitmap and count where our post-fill differs. */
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
#define SLOT 0x63588u
#define SZ 12760u
static unsigned char pre[SZ], post[SZ];
int main(int argc,char**argv){ am_machine_t *m=&g_m; FILE *f; size_t n; unsigned fr,target; unsigned long long limit; uint32_t seen=0; int have_pre=0,have_post=0,armed=0;
    target=atoi(argv[3]);
    f=fopen(argv[1],"rb"); n=fread(g_rom,1,sizeof g_rom,f); fclose(f); f=fopen(argv[2],"rb"); if(fread(g_med.bytes,1,sizeof g_med.bytes,f)!=AM_DISK_MEDIUM_BYTES) return 3; fclose(f);
    am_machine_init(m); am_memory_load_rom(&m->memory,g_rom,(uint32_t)n); am_machine_reset(m); am_machine_disk_insert(m,&g_med);
    for(fr=1;fr<=target+1;fr++){ limit=(unsigned long long)fr*AM_TIMING_CCK_PER_FRAME_PAL;
        if(fr==target){ if(am_bus_trace_attach(&m->bus,&g_tr,g_rec,65536u)!=AM_OK) return 6; }
        while(m->timing.cck<limit){ uint32_t i; int con0w=0,sizew=0; if(am_machine_step(m)!=AM_OK) return 4;
            if(fr<target) continue;
            for(i=seen;i<g_tr.count;i++){ am_bus_trace_record_t*r=&g_rec[i]; if(!r->is_write) continue; uint32_t a=r->address&0xFFFFFFu; if(a==0xDFF040u) con0w=1; if(a==0xDFF058u) sizew=1; }
            if(g_tr.count>=60000u){ seen=0; g_tr.count=0; } else seen=g_tr.count;
            if(con0w && m->chipset.blt_con0==0x09F0u && !have_pre){ memcpy(pre,&m->memory.chip[SLOT],SZ); have_pre=1; armed=1; printf("pre-fill snapshot at frame %u vpos %u\n",fr,(unsigned)m->timing.vpos); }
            else if(armed && sizew){ armed=2; }
            else if(armed==2 && !m->chipset.blt_busy && !have_post){ memcpy(post,&m->memory.chip[SLOT],SZ); have_post=1; printf("post-fill snapshot at frame %u vpos %u\n",fr,(unsigned)m->timing.vpos); break; } }
        if(have_post) break; }
    if(!have_pre||!have_post){ printf("snapshots: pre=%d post=%d\n",have_pre,have_post); return 1; }
    f=fopen("fill_pre.bin","wb"); fwrite(pre,1,SZ,f); fclose(f); f=fopen("fill_post.bin","wb"); fwrite(post,1,SZ,f); fclose(f);
    /* reference exclusive fill, descending: process rows from last to first, within a row from the rightmost bit to the leftmost; carry starts 0 (FCI=0) at the LAST word of the blit and continues across rows? The blitter's fill carry is per ROW: it resets to FCI at the start of each row (AHRM: "the fill carry is reset at the beginning of each line"). */
    { unsigned y,x; unsigned diff=0, rows_diff=0; static unsigned char ref[SZ]; memcpy(ref,pre,SZ);
      for(y=0;y<290;y++){ int carry=0; unsigned rd=0; for(x=0;x<352;x++){ unsigned xx=351-x; unsigned byte=y*44+(xx>>3); unsigned bit=7-(xx&7); int in=(pre[byte]>>bit)&1; int out=in^carry; if(in) carry^=1; /* exclusive: output = in XOR carry(before)? AHRM: exclusive fill clears the right boundary... try both forms below */ ref[byte]=(unsigned char)((ref[byte]&~(1u<<bit))|((unsigned)out<<bit)); }
        for(x=0;x<44;x++) if(ref[y*44+x]!=post[y*44+x]) rd++; if(rd){ rows_diff++; diff+=rd; } }
      printf("reference EFE (out = in XOR carry_before, carry toggles on set bits, right-to-left, per-row reset) vs our post-fill: %u bytes differ in %u rows\n",diff,rows_diff); }
    return 0; }
