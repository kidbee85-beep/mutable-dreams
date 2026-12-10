/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * Independent actual-app proof: invalidation must finish before the audio
 * command queue can run, including seven-bit generation wrap and fresh reads. */
#define main platform_main
#include "../base/host/plat_host.c"
#undef main
#include <assert.h>
static uint8_t bytes[224];static unsigned count;
static int wire(unsigned cmd,const uint8_t *data,unsigned n){
 uint8_t p[64]={0x7d,0x4d,0x44,cmd,17};assert(n<=sizeof(p)-5);
 if(n)memcpy(p+5,data,n);hsx_n=0;assert(app_sysex(p,n+5));
 assert(hsx_n>=8&&hsx_out[4]==cmd&&hsx_out[5]==17&&hsx_out[hsx_n-1]==0xf7);
 count=0;unsigned at=7;
 while(at<hsx_n-1){uint8_t mask=hsx_out[at++];for(unsigned j=0;j<7&&at<hsx_n-1;j++){assert(count<sizeof bytes);bytes[count++]=hsx_out[at++]|(((mask>>j)&1u)<<7);}}
 return hsx_out[6];
}
static void rejected(unsigned offset,unsigned oldgen){
 uint8_t b[3]={offset&127,offset>>7,oldgen};
 assert(wire(5,b,2)==3&&count==0);assert(wire(5,b,3)==3&&count==0);
}
int main(void){
 boot();run_ms(100);dream_dismiss_intro();md_patch before=*md_project_state();
 assert(sizeof md_stored_snapshot==3840&&((uintptr_t)md_stored_snapshot&3u)==0);
 assert(!wire(8,0,0));unsigned oldgen=md_stored_generation;
 assert(md_stored_size==sizeof before&&!memcmp(md_stored_snapshot,&before,sizeof before));
 app_panic(); /* No run_ms or render may occur before the next assertions. */
 assert(md_stored_size==0&&md_stored_generation==((oldgen+1)&127));
 memset(APP_BACKUP_BUF,0xa5,3840); /* the borrow can overwrite every byte now */
 rejected(0,oldgen);rejected(224,oldgen);rejected(2464,oldgen);
 puts("PASS synchronous invalidation finishes before audio queue drains; all stale reads reject after borrowed-buffer writes");
 run_ms(10);
 for(unsigned i=0;i<127;i++){app_panic();assert(md_stored_size==0);run_ms(10);}
 assert(md_stored_generation==oldgen);rejected(0,oldgen);
 puts("PASS generation wrap cannot revive an invalidated snapshot, including legacy no-generation requests");
 assert(!wire(8,0,0));uint8_t gen=md_stored_generation;
 uint8_t actual[sizeof(md_patch)];unsigned at=0;
 while(at<sizeof actual){uint8_t b[3]={at&127,at>>7,gen};assert(!wire(5,b,3));unsigned want=sizeof actual-at;if(want>224)want=224;assert(count==want);memcpy(actual+at,bytes,count);at+=count;}
 assert(!memcmp(actual,md_project_state(),sizeof actual));
 puts("PASS fresh complete snapshot after full scratch overwrite remains byte-exact through real SysEx and final partial chunk");
 return 0;
}
