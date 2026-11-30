#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "am_hid_descriptor.h"
int main(void){ char line[8192];
 while(fgets(line,sizeof line,stdin)){ uint8_t d[2048]; int n=0; for(char*p=line; p[0]&&p[1]&&p[0]!='\n'; p+=2){ unsigned v; sscanf(p,"%2x",&v); d[n++]=v; }
  am_pad_map_t m; bool ok=am_hid_descriptor_walk(d,(uint16_t)n,&m);
  printf("%d %u h%d:%u/%u [%d,%d] x%d:%u/%u [%d,%d] y%d:%u/%u [%d,%d] b%d:%u b%d:%u\n",ok,m.report_id,m.hat.found,m.hat.bit_offset,m.hat.bit_size,(int)m.hat_logical_min,(int)m.hat_logical_max,
   m.axis_x.found,m.axis_x.bit_offset,m.axis_x.bit_size,(int)m.x_logical_min,(int)m.x_logical_max,m.axis_y.found,m.axis_y.bit_offset,m.axis_y.bit_size,(int)m.y_logical_min,(int)m.y_logical_max,
   m.button[0].found,m.button[0].bit_offset,m.button[1].found,m.button[1].bit_offset);} return 0;}
