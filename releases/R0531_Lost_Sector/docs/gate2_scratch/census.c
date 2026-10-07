/* R0531 Gate 2, revision 2 (condition C3): a loss census that is INDEPENDENT of any inside-test predicate.
 *
 * It never calls or replicates span_inside_run. Instead it keeps, for the run in progress, a stamp per ring position:
 * the index in the write stream (0,1,2,...) of the LATEST word written to that position during this run (-1 = not
 * written by this run). When the run ends and the machine has decoded it, a candidate sector is found by its sync pair
 * in the final ring and
 *   valid : format 0xFF, track, sector < 11, header and data checksums good;
 *   whole : all 542 words of the span are stamped by this run, and stamp[i+k] == stamp[i]+k for every k (the newest word
 *           at every position, contiguous in stream order);
 *   LOSS  : valid && whole && the medium, after the decode, does not hold the sector's 512 data bytes.
 * (Gate 0's census used a `phys` flag and a replica of the predicate; see docs/gate0_scratch/lostsector.c.)
 * Usage: census rom adf fields dump [word0]. Compile against either library (see the logs' header lines). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_drive.h"
static am_machine_t m; static am_disk_medium_t med; static uint8_t before[AM_DISK_MEDIUM_BYTES];
static uint8_t rom[262144];
static uint16_t ring[AM_DRIVE_TRACK_WORDS_NTSC]; static int32_t stamp[AM_DRIVE_TRACK_WORDS_NTSC]; static uint32_t LEN;
static uint16_t wa(uint32_t p){ return ring[p%LEN]; }
static uint32_t half(uint32_t p){ return ((((uint32_t)wa(p))<<16)|wa(p+1))&0x55555555u; }
static uint32_t lng(uint32_t o,uint32_t e){ return (half(o)<<1)|half(e); }
static int runs=0, losses=0, whole_valid=0;
static void diff_medium(void){
    int n=0; for(uint32_t b=0;b<1760;b++) if(memcmp(before+b*512,med.bytes+b*512,512)){ printf(" %u",b); n++; }
    memcpy(before,med.bytes,sizeof before); printf("  (%d blocks changed)\n",n); }
static void analyse(uint32_t frame,uint8_t tcyl,uint8_t tside,uint32_t first,uint32_t N,uint32_t last){
    runs++;
    printf("RUN %d f=%u trk=%u(c%u h%u) first=%u N=%u last=%u sat=%d\n",runs,frame,2*tcyl+tside,tcyl,tside,first,N,last,N>=LEN);
    for(uint32_t i=0;i<LEN;i++){
        if(wa(i)!=0x4489||wa(i+1)!=0x4489||wa(i+LEN-1)==0x4489) continue;
        uint32_t info=lng(i+2,i+4); unsigned fmt=info>>24, trk=(info>>16)&255, sec=(info>>8)&255, togap=info&255;
        uint32_t hck=0; for(int j=0;j<10;j++) hck^=half(i+2+2*j);
        uint32_t dck=0; for(int j=0;j<256;j++) dck^=half(i+30+2*j);
        int hok = lng(i+22,i+24)==hck, dok = lng(i+26,i+28)==dck;
        int valid = fmt==0xFF && trk==(unsigned)(2*tcyl+tside) && sec<11 && hok && dok;
        /* wholeness from the stream stamps, never from a predicate */
        int whole = stamp[i%LEN]>=0;
        for(uint32_t k=1;k<542&&whole;k++){ int32_t s=stamp[(i+k)%LEN]; if(s<0||s!=stamp[i%LEN]+(int32_t)k) whole=0; }
        int same=1; if(valid){ uint32_t o=((2u*tcyl+tside)*11u+sec)*512u; for(int j=0;j<128;j++){ uint32_t v=lng(i+30+2*j,i+286+2*j);
            if(med.bytes[o+4*j]!=(v>>24)||med.bytes[o+4*j+1]!=((v>>16)&255)||med.bytes[o+4*j+2]!=((v>>8)&255)||med.bytes[o+4*j+3]!=(v&255)){same=0;break;}}}
        const char *tag="";
        if(valid&&whole){ whole_valid++; if(!same){ tag="  <<< LOSS: valid, whole by stream order, medium differs after the decode"; losses++; } }
        if(valid) printf("   sync@%5u s0=%5d sec=%2u togap=%2u valid=1 whole=%d same=%d%s\n",i,stamp[i%LEN],sec,togap,whole,same,tag);
    }
    printf("  medium changed:"); diff_medium();
}
/* stamp the positions the run wrote since the last look */
static void stamp_to(uint32_t *last,uint32_t *N,uint32_t newlast){
    uint32_t d=(newlast+LEN-*last)%LEN;
    for(uint32_t k=1;k<=d;k++){ stamp[(*last+k)%LEN]=(int32_t)(*N); (*N)++; }
    *last=newlast; }
int main(int argc,char**argv){
    if(argc<5){fprintf(stderr,"census rom adf fields dump [word0]\n");return 2;}
    FILE*f=fopen(argv[1],"rb"); if(!f||fread(rom,1,sizeof rom,f)!=sizeof rom)return 2; fclose(f);
    f=fopen(argv[2],"rb"); if(!f||fread(med.bytes,1,sizeof med.bytes,f)!=sizeof med.bytes)return 2; fclose(f);
    uint32_t NF=atoi(argv[3]); uint32_t word0 = argc>5?atoi(argv[5]):0;
    if(am_machine_init(&m)||am_memory_load_rom(&m.memory,rom,sizeof rom)||am_machine_reset(&m)){puts("setup failed");return 3;}
    m.drive.word=(uint16_t)word0;   /* scratch-only: shift the rotational phase */
    if(am_machine_disk_insert(&m,&med)){puts("insert failed");return 3;}
    memcpy(before,med.bytes,sizeof before);
    LEN=m.drive.trk_len;
    int rec_prev=0; uint32_t first=0,last=0,N=0; uint8_t tcyl=0,tside=0;
    while(m.timing.frame<NF){
        if(am_machine_step(&m)!=AM_OK){printf("step fail pc=%08X\n",m.cpu.pc);return 4;}
        int rec=m.drive.recording;
        if(rec){
            if(!rec_prev || m.drive.wspan_first!=first){
                if(rec_prev){ memcpy(ring,m.drive.trk,sizeof ring); analyse(m.timing.frame,tcyl,tside,first,N,last); printf("  (note: next run began in the same step)\n"); }
                for(uint32_t i=0;i<LEN;i++) stamp[i]=-1;
                first=m.drive.wspan_first; tcyl=m.drive.trk_cyl; tside=m.drive.trk_side;
                /* the first look: positions first .. wspan_last hold stream words 0 .. */
                last=(first+LEN-1)%LEN; N=0; stamp_to(&last,&N,m.drive.wspan_last);
            } else stamp_to(&last,&N,m.drive.wspan_last);
        } else if(rec_prev){
            stamp_to(&last,&N,m.drive.wspan_last);
            memcpy(ring,m.drive.trk,sizeof ring); analyse(m.timing.frame,tcyl,tside,first,N,last);
        }
        rec_prev=rec;
    }
    printf("END f=%u runs=%d whole_valid=%d LOSSES=%d gen=%u bad_sectors=%u dirty=%u recording=%u motor=%u\n",m.timing.frame,runs,whole_valid,losses,med.generation,m.drive.bad_sectors,m.drive.trk_dirty,m.drive.recording,m.drive.motor);
    f=fopen(argv[4],"wb"); fwrite(med.bytes,1,sizeof med.bytes,f); fclose(f);
    return 0; }
