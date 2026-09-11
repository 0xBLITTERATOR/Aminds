/* scratch (never committed): run the R0459 music guest on the host model;
 * check Paula's per-channel state against the score frame by frame, and
 * write the mixed stereo tap to a WAV. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_chipset.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_timing.h"
#include "valkyries_score.h"
static am_machine_t g_m; static unsigned char img[65536];
static int16_t *pcm; static size_t npcm, cap;
static void on_sample(void *c, int16_t l, int16_t r){ (void)c; if(npcm+2>cap){cap=cap?cap*2:1<<20; pcm=realloc(pcm,cap*2);} pcm[npcm++]=l; pcm[npcm++]=r; }
static void wr32(FILE*f,uint32_t v){fwrite(&v,4,1,f);} static void wr16(FILE*f,uint16_t v){fwrite(&v,2,1,f);}
int main(int argc,char**argv){ FILE*f=fopen(argv[1],"rb"); size_t n=fread(img,1,sizeof img,f); fclose(f);
 am_machine_t*m=&g_m; unsigned char vec[8]={0,7,0x80,0, 0,0,0x10,0}; uint32_t i; am_audio_sink_t s; unsigned bad=0, checked=0;
 if(am_machine_init(m)) return 1; for(i=0;i<n;i++) am_memory_storage_write8(&m->memory,0xFFC+i,img[i]);
 if(am_memory_load_rom(&m->memory,vec,8)||am_machine_reset(m)||am_memory_set_overlay(&m->memory,0)) return 2;
 s.on_sample=on_sample; s.ctx=NULL; am_machine_attach_audio_sink(m,&s);
 /* expected per-channel state, advanced by the score as frames pass */
 uint16_t eper[4]={400,400,400,400}, evol[4]={0,0,0,0}; unsigned ev=0; long gframe=-1; unsigned last_v=999; unsigned long long start_cck=0;
 while(!m->cpu.stopped && m->timing.cck < 40ull*AM_TIMING_CCK_HZ_PAL){
   if(am_machine_step(m)) return 3;
   unsigned v=m->timing.vpos;
   if(v==40 && last_v!=40){ /* a mid-field sample point, well after the guest's line-20 tick */
     if(gframe<0){ if(m->chipset.dmacon & 0x000F){ gframe=0; start_cck=m->timing.cck; } }
     else gframe++;
     if(gframe>=0 && gframe < (long)VALK_END_FRAME - (long)VALK_FADE_FRAMES){
       while(ev<VALK_EVENTS && k_valk_events[3*ev] <= (unsigned)gframe){ unsigned c=k_valk_events[3*ev+1]>>8; if(k_valk_events[3*ev+2]){eper[c]=k_valk_events[3*ev+2]; evol[c]=k_valk_events[3*ev+1]&0xFF;} else evol[c]=0; ev++; }
       for(unsigned c=0;c<4;c++){ checked++; if(m->chipset.aud_per[c]!=eper[c] || m->chipset.aud_vol[c]!=evol[c]){ if(bad<8) printf("frame %ld ch%u: model per=%u vol=%u expected per=%u vol=%u\n",gframe,c,m->chipset.aud_per[c],m->chipset.aud_vol[c],eper[c],evol[c]); bad++; } }
     }
   }
   last_v=v;
 }
 printf("stopped=%d frames_counted=%ld cck_from_dma_on=%llu (%.3f s) checks=%u mismatches=%u samples=%zu\n",m->cpu.stopped,gframe,(unsigned long long)(m->timing.cck-start_cck),(double)(m->timing.cck-start_cck)/AM_TIMING_CCK_HZ_PAL,checked,bad,npcm/2);
 FILE*o=fopen(argv[2],"wb"); uint32_t rate=3546895/64; fwrite("RIFF",1,4,o); wr32(o,36+npcm*2); fwrite("WAVEfmt ",1,8,o); wr32(o,16); wr16(o,1); wr16(o,2); wr32(o,rate); wr32(o,rate*4); wr16(o,4); wr16(o,16); fwrite("data",1,4,o); wr32(o,npcm*2); fwrite(pcm,2,npcm,o); fclose(o);
 return 0; }
