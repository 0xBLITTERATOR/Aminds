/* R0576 Gate 2 attempt 2 scratch probe: the UNEDITED walk and decoder (src/hal/usbhid), read from the worktree, never edited. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include "am_hid_descriptor.h"
#include "am_pad_report.h"
static int hex(const char *s, uint8_t *d){ int n=0; while(s[0]&&s[1]&&s[0]!=' '&&s[0]!='\n'){ unsigned v; sscanf(s,"%2x",&v); d[n++]=(uint8_t)v; s+=2;} return n; }
static void fixmap(am_pad_map_t *m){ /* SPEC OP-5.4 step 5 as written */
  am_pad_field_t *f[3]={&m->hat,&m->axis_x,&m->axis_y}; int32_t *lo[3]={&m->hat_logical_min,&m->x_logical_min,&m->y_logical_min}; int32_t *hi[3]={&m->hat_logical_max,&m->x_logical_max,&m->y_logical_max};
  for(int k=0;k<3;k++) if(f[k]->found && *lo[k]>=0 && *hi[k]<0 && f[k]->bit_size<32) *hi[k]=(int32_t)((uint32_t)*hi[k] & ((1u<<f[k]->bit_size)-1u)); }
static void pm(const am_pad_map_t *m){ printf("ok=%d rid=%u hat=%d@%u/%u[%d,%d] x=%d@%u/%u[%d,%d] y=%d@%u/%u[%d,%d] b0=%d@%u/%u b1=%d@%u/%u\n",m->ok,m->report_id,
  m->hat.found,m->hat.bit_offset,m->hat.bit_size,(int)m->hat_logical_min,(int)m->hat_logical_max,m->axis_x.found,m->axis_x.bit_offset,m->axis_x.bit_size,(int)m->x_logical_min,(int)m->x_logical_max,
  m->axis_y.found,m->axis_y.bit_offset,m->axis_y.bit_size,(int)m->y_logical_min,(int)m->y_logical_max,m->button[0].found,m->button[0].bit_offset,m->button[0].bit_size,m->button[1].found,m->button[1].bit_offset,m->button[1].bit_size); }
int main(void){ static char line[70000]; static uint8_t d[32768], r[4096];
  while(fgets(line,sizeof line,stdin)){ am_pad_map_t m; char *p=line+2; int n;
    if(line[0]=='W'){ n=hex(p,d); am_hid_descriptor_walk(d,(uint16_t)n,&m); pm(&m); }
    else if(line[0]=='D'||line[0]=='F'){ n=hex(p,d); p=strchr(p,' ')+1; int rn=hex(p,r); am_hid_descriptor_walk(d,(uint16_t)n,&m); if(line[0]=='F') fixmap(&m); pm(&m); printf("sw=0x%02x\n", am_pad_report_to_sw(&m,r,(uint16_t)rn)); }
    else if(line[0]=='T'){ n=hex(p,d); int reps=atoi(strchr(p,' ')+1); struct timespec a,b; clock_gettime(CLOCK_MONOTONIC,&a); volatile int s=0; for(int k=0;k<reps;k++) s+=am_hid_descriptor_walk(d,(uint16_t)n,&m); clock_gettime(CLOCK_MONOTONIC,&b);
      printf("len=%d ok=%d %.3f us/walk\n", n, m.ok, ((b.tv_sec-a.tv_sec)*1e9+(b.tv_nsec-a.tv_nsec))/1e3/reps); }
    fflush(stdout); } return 0; }
