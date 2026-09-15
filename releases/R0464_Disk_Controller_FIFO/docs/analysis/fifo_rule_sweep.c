/* R0464 repaired-rules sweep (session scratch). Not project code. */
#include <stdio.h>
#include <string.h>
#define TOTAL 4000
static unsigned char hp[TOTAL];
static void build(int start_long){int t=0,L=start_long;while(t<TOTAL){int n=L?228:227;for(int i=0;i<n&&t+i<TOTAL;i++)hp[t+i]=(unsigned char)(i>255?255:i);t+=n;L=!L;}}
static int slot(int t){int h=hp[t];return h==7||h==9||h==11;}
/* gate: returns 1 if DMACON gate open at t */
static int gs,gd; static int gate(int t){return !(gd>0 && t>=gs && t<gs+gd);}
static void read_sim(int P,int phase,int arm,int order,int len,int*peak,int*ovf,int*done){
 int n=0,lc=0,active=0; *peak=0;*ovf=0;*done=0;
 for(int t=0;t<TOTAL;t++){
  if(t==arm){active=1;lc=len;n=0;}
  int g=gate(t);
  for(int k=0;k<2;k++){
   int doArr=(order==0)?(k==0):(k==1);
   if(doArr){ if(t>=phase && (t-phase)%P==0 && active&&g&&lc>0){ if(n<3){n++;lc--; if(n>*peak)*peak=n;} else (*ovf)++; } }
   else { if(active&&g&&slot(t)&&n>0){ n--; if(n==0&&lc==0){active=0;*done=t;} } }
  }
 }
}
static void write_sim(int P,int phase,int arm,int order,int len,int*und,int*done,int*taken){
 int n=0,lc=0,active=0,started=0; *und=0;*done=0;*taken=0;
 for(int t=0;t<TOTAL;t++){
  if(t==arm){active=1;lc=len;n=0;started=0;}
  int g=gate(t);
  for(int k=0;k<2;k++){
   int doSlot=(order==0)?(k==0):(k==1);
   if(doSlot){ if(active&&g&&slot(t)){ if(lc>0&&n<3){n++;lc--;} if(n==3||(lc==0&&n>0))started=1; } }
   else { if(t>=phase && (t-phase)%P==0){ if(!(active&&g)) continue; if(!started) continue;
            if(n>0){n--;(*taken)++; if(n==0&&lc==0){active=0;*done=t;}} else if(lc>0)(*und)++; } }
  }
 }
}
int main(void){
 int peak,ovf,done,und,taken;
 /* 1. steady state, P=100..120, every arm over a line pair, every phase, both orders, both parities */
 for(int P=100;P<=120;P++){
  int rpk=0,rov=0,wun=0,rnd=0,wnd=0;
  for(int sl=0;sl<2;sl++){ build(sl);
   for(int order=0;order<2;order++)
    for(int arm=0;arm<455;arm++)
     for(int ph=0;ph<P;ph++){
      gd=0;
      read_sim(P,ph+arm,arm,order,12,&peak,&ovf,&done); if(peak>rpk)rpk=peak; rov+=ovf; if(!done)rnd++;
      write_sim(P,ph+arm,arm,order,12,&und,&done,&taken); wun+=und; if(!done||taken!=12)wnd++;
     }
  }
  printf("P=%d read_peak=%d read_ovf_cases=%d read_notdone=%d | write_underruns=%d write_notdone_or_short=%d\n",P,rpk,rov,rnd,wun,wnd);
 }
 /* 2. write short lengths 1..3 at P=112 */
 for(int len=1;len<=3;len++){int bad=0;for(int sl=0;sl<2;sl++){build(sl);for(int order=0;order<2;order++)for(int arm=0;arm<455;arm++)for(int ph=0;ph<112;ph++){gd=0;write_sim(112,ph+arm,arm,order,len,&und,&done,&taken);if(und||!done||taken!=len)bad++;}}printf("write len=%d bad=%d\n",len,bad);}
 /* 3. suspend windows at P=112: count cases with ovf/und>0 */
 build(0);
 {int rc=0,wc=0,tot=0; int durs[]={5,6,7,8,20,100,227,228,300,455,700};
  for(int order=0;order<2;order++) for(int s=300;s<760;s++) for(unsigned di=0;di<sizeof durs/sizeof*durs;di++) for(int ph=0;ph<112;ph+=4){
   gs=s;gd=durs[di]; tot++;
   read_sim(112,ph,0,order,20,&peak,&ovf,&done); if(ovf>0)rc++;
   write_sim(112,ph,0,order,20,&und,&done,&taken); if(und>0)wc++;
  }
  printf("suspend: cases=%d read_overflow_cases=%d write_underrun_cases=%d\n",tot,rc,wc);
  gd=0;}
 return 0;
}
