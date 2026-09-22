/* research: dump host frames of a guest as PPM (window vpos 44..299, 904 periods -> 452 lores px) and a per-frame line-hash summary,
 * to tell whether frame CONTENT moves between frames (model) or not (presentation). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_display_sink.h"
static am_bus_trace_t tr; static am_bus_trace_record_t recs[8192]; static unsigned long long vposr_reads=0, vhposr_reads=0;
static am_machine_t m; static am_disk_medium_t med; static uint8_t rom[262144];
static uint16_t fb[312][912]; static uint16_t prevfb[312][912]; static int prevlof=-1; static int thislof=-1; static unsigned thisbplcon0=0; /* lof latched at the field's FIRST WINDOW LINE, i.e. inside the field the lines belong to; on_frame fires after the wrap toggled the flop */ static uint64_t linehash[312]; static uint64_t prevhash[312]; static uint64_t prev2hash[312]; static int have_prev=0;
static uint32_t from_frame, to_frame; static const char *outdir;
static void on_line(void *ctx, const am_display_line_t *l){ (void)ctx; if (l->vpos == 44) { thislof = (int)m.timing.lof; thisbplcon0 = m.chipset.bplcon0; } if (l->vpos < 312) { unsigned i; uint64_t h=1469598103934665603ull;
    for (i=0;i<l->units && i<912;i++){ fb[l->vpos][i]=l->colour[i]; h^=l->colour[i]; h*=1099511628211ull; } linehash[l->vpos]=h; } }
static void on_frame(void *ctx){ (void)ctx; uint32_t f=m.timing.frame; if (f>=from_frame && f<=to_frame) {
    char name[512]; FILE *o; unsigned y,x; unsigned moved=0, first=0, last=0;
    if (have_prev) { for (y=44;y<300;y++) if (linehash[y]!=prevhash[y]) { if(!moved) first=y; last=y; moved++; } }
    { unsigned m2=0; printf("frame %u lace=%d bplcon0@44=$%04X lof(field just published, latched at vpos 44)=%d: lines changed vs previous = %u%s", f, (int)m.timing.lace, thisbplcon0, thislof, moved, moved?" (":"\n"); if (moved) printf("vpos %u..%u)", first, last);
      if (have_prev>1) { for (y=44;y<300;y++) if (linehash[y]!=prev2hash[y]) m2++; printf("  vs two frames back = %u\n", m2); } else printf("  (no two-back comparison yet)\n");
      /* F-IP1 discriminator: weave this field with the previous one both ways over the interlaced region and sum |row - next row| (12-bit RGB channel sums) */
      if (have_prev>=1 && prevlof>=0 && thislof>=0 && prevlof != thislof && moved) { unsigned long long eA=0,eB=0; unsigned yy;
        /* weave A: lof=1 field on even rows (upper), lof=0 field on odd rows */
        const uint16_t (*up)[912]  = thislof ? fb : prevfb; const uint16_t (*lo)[912] = thislof ? prevfb : fb;
        for (yy=first; yy<last; yy++) for (x=0;x<904;x++) { unsigned a=up[yy][x], b=lo[yy][x], c=up[yy+1][x];
          #define CH(v,s) (((v)>>(s))&15)
          eA += abs((int)CH(a,8)-(int)CH(b,8))+abs((int)CH(a,4)-(int)CH(b,4))+abs((int)CH(a,0)-(int)CH(b,0)) + abs((int)CH(b,8)-(int)CH(c,8))+abs((int)CH(b,4)-(int)CH(c,4))+abs((int)CH(b,0)-(int)CH(c,0));
          /* weave B: swapped */ { unsigned a2=lo[yy][x], b2=up[yy][x], c2=lo[yy+1][x];
          eB += abs((int)CH(a2,8)-(int)CH(b2,8))+abs((int)CH(a2,4)-(int)CH(b2,4))+abs((int)CH(a2,0)-(int)CH(b2,0)) + abs((int)CH(b2,8)-(int)CH(c2,8))+abs((int)CH(b2,4)-(int)CH(c2,4))+abs((int)CH(b2,0)-(int)CH(c2,0)); } }
        printf("   weave energy over vpos %u..%u: A (lof=1 upper, F-IP1) = %llu   B (lof=0 upper) = %llu   ratio B/A = %.2f\n", first, last, eA, eB, eA? (double)eB/eA : 0.0);
        { unsigned long long wA=0,wB=0; for (yy=44; yy<299; yy++) for (x=258;x<898;x++) { unsigned a=up[yy][x], b=lo[yy][x], c=up[yy+1][x];
          wA += abs((int)CH(a,8)-(int)CH(b,8))+abs((int)CH(a,4)-(int)CH(b,4))+abs((int)CH(a,0)-(int)CH(b,0)) + abs((int)CH(b,8)-(int)CH(c,8))+abs((int)CH(b,4)-(int)CH(c,4))+abs((int)CH(b,0)-(int)CH(c,0));
          { unsigned a2=lo[yy][x], b2=up[yy][x], c2=lo[yy+1][x];
          wB += abs((int)CH(a2,8)-(int)CH(b2,8))+abs((int)CH(a2,4)-(int)CH(b2,4))+abs((int)CH(a2,0)-(int)CH(b2,0)) + abs((int)CH(b2,8)-(int)CH(c2,8))+abs((int)CH(b2,4)-(int)CH(c2,4))+abs((int)CH(b2,0)-(int)CH(c2,0)); } }
          printf("   weave energy over the WINDOW (vpos 44..298, periods 258..897): A = %llu   B = %llu   (raw framebuffer units = these x 17)\n", wA, wB); }
        printf("   CPU reads this field: VPOSR($DFF004)=%llu VHPOSR($DFF006)=%llu\n", vposr_reads, vhposr_reads); } vposr_reads=0; vhposr_reads=0; }
    /* vertical shift test: does line y of this frame equal line y+d of the previous, for d in -3..3? */
    if (0) { int d; for (d=-3; d<=3; d++) { unsigned eq=0; for (y=48;y<296;y++) if (linehash[y]==prevhash[y+d]) eq++; printf("   shift %+d: %u/248 lines equal\n", d, eq); } }
    snprintf(name,sizeof name,"%s/f%05u.ppm",outdir,f); o=fopen(name,"wb"); if(o){ fprintf(o,"P6\n452 256\n255\n");
      for (y=44;y<300;y++) for (x=0;x<904;x+=2){ uint16_t c=fb[y][x]; unsigned char px[3]={(unsigned char)(((c>>8)&15)*17),(unsigned char)(((c>>4)&15)*17),(unsigned char)((c&15)*17)}; fwrite(px,1,3,o);} fclose(o);} }
    memcpy(prev2hash,prevhash,sizeof prev2hash); memcpy(prevhash,linehash,sizeof prevhash); memcpy(prevfb,fb,sizeof prevfb); prevlof=thislof; have_prev++; }
int main(int argc,char**argv){ FILE*f; am_display_sink_t sink; if(argc<6) return 2;
    f=fopen(argv[1],"rb"); if(!f) return 2; if(fread(rom,1,sizeof rom,f)!=sizeof rom) return 2; fclose(f);
    f=fopen(argv[2],"rb"); if(!f) return 2; if(fread(med.bytes,1,sizeof med.bytes,f)!=sizeof med.bytes) return 2; fclose(f);
    from_frame=(uint32_t)atol(argv[3]); to_frame=(uint32_t)atol(argv[4]); outdir=argv[5];
    if(am_machine_init(&m)!=AM_OK) return 3; if(am_memory_load_rom(&m.memory,rom,(uint32_t)sizeof rom)!=AM_OK) return 3;
    if(am_machine_reset(&m)!=AM_OK) return 3; if(am_machine_disk_insert(&m,&med)!=AM_OK) return 3;
    if (am_bus_trace_attach(&m.bus,&tr,recs,8192u)!=AM_OK) return 3;
    memset(&sink,0,sizeof sink); sink.on_line=on_line; sink.on_frame=on_frame; if(am_machine_attach_display_sink(&m,&sink)!=AM_OK) return 3;
    while (m.timing.frame <= to_frame) { uint32_t i; if (am_machine_step(&m)!=AM_OK) return 4; for (i=0;i<tr.count;i++) if (tr.records[i].kind==(uint8_t)AM_BUS_TRACE_CYCLE && !tr.records[i].is_write) { uint32_t a=tr.records[i].address&0xFFFFFFu; if (a==0xDFF004u) vposr_reads++; else if (a==0xDFF006u) vhposr_reads++; } tr.count=0; }
    return 0; }
