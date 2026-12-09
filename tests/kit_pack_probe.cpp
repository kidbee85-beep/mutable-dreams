#ifdef NDEBUG
#error "verification requires active assertions"
#endif
/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * Lossless kit PCM packing: (1) MODE dump: every sample decoded with the engine's own decoder (sequential, and by skipping through blocks) written as int16 to stdout;
 * tools/run_flash_lossless.py compares that with the 2.4 12-bit data. (2) default: audio stream of the kit (all 5 banks x 8 pads x 4 tunes, dense stealing, and every
 * factory Biome for 3 s with its kit) hashed to stdout, compared between the packed tree and a frozen unpacked reference (MD_REFERENCE_DSP). */
#ifdef MD_REFERENCE_DSP
#include MD_REFERENCE_DSP
#else
#include "dsp/dreams.cpp"
#endif
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"CHECK FAILED line %d: %s\n",__LINE__,#c);std::abort();}}while(0)
static uint64_t H=1469598103934665603ull,bytes_out=0;
static void put(const void *p,size_t n){const unsigned char *b=(const unsigned char*)p;for(size_t i=0;i<n;i++)H=(H^b[i])*1099511628211ull;bytes_out+=n;std::fwrite(p,1,n,stdout);}
static float lr[512];
static void render(unsigned frames){while(frames){unsigned n=frames>128?128:frames;md_render(lr,n);for(unsigned k=0;k<n*2;k++)CHECK(std::isfinite(lr[k]));put(lr,n*2*sizeof(float));frames-=n;}}
static void cmd(int c,int t,int v){CHECK(md_command(c,t,v));render(1);}
int main(int argc,char **argv){
#ifndef MD_REFERENCE_DSP
 if(argc>1&&!std::strcmp(argv[1],"dump")){
  for(unsigned s=0;s<40;s++){
   const unsigned size=kit_samples[s].size;KitVoice v;std::memset(&v,0,sizeof v);v.sample=(uint8_t)s;v.next=kit_samples[s].data;v.block=0xffffffffu;
   for(unsigned at=0;at+1<size;at++){int a,b;kit_pair(v,at,a,b);int16_t x=(int16_t)a;put(&x,2);if(at+2==size){x=(int16_t)b;put(&x,2);}
    // the b value must equal the next sample
    if(at+2<size){int a2,b2;KitVoice w=v;kit_pair(w,at+1,a2,b2);CHECK(a2==b);}}
   // forward jumps: strides that skip whole blocks must give the same values as the sequential walk
   const unsigned strides[]={7,33,100,257};
   for(unsigned st:strides){KitVoice w;std::memset(&w,0,sizeof w);w.sample=(uint8_t)s;w.next=kit_samples[s].data;w.block=0xffffffffu;KitVoice r;std::memset(&r,0,sizeof r);r.sample=(uint8_t)s;r.next=kit_samples[s].data;r.block=0xffffffffu;
    for(unsigned at=0;at+1<size;at+=st){int a,b,ra,rb;kit_pair(w,at,a,b);KitVoice fresh;std::memset(&fresh,0,sizeof fresh);fresh.sample=(uint8_t)s;fresh.next=kit_samples[s].data;fresh.block=0xffffffffu;kit_pair(fresh,at,ra,rb);CHECK(a==ra&&b==rb);}}
   // a restart (position going back) falls back to the first block
   {KitVoice w;std::memset(&w,0,sizeof w);w.sample=(uint8_t)s;w.next=kit_samples[s].data;w.block=0xffffffffu;int a,b,c,d;kit_pair(w,size-2,a,b);kit_pair(w,0,c,d);int e,f;KitVoice z;std::memset(&z,0,sizeof z);z.sample=(uint8_t)s;z.next=kit_samples[s].data;z.block=0xffffffffu;kit_pair(z,0,e,f);CHECK(c==e&&d==f);}
  }
  std::fprintf(stderr,"DUMP samples=%u bytes=%llu\n",80000u,(unsigned long long)bytes_out);return 0;
 }
#else
 (void)argc;(void)argv;
#endif
 md_init();cmd(MD_SCENE,0,64);if(md_pending_biome()>=0)cmd(MD_SCENE_CONFIRM,0,1);
 md_patch base=*md_state();for(auto &t:base.track)t.mute=1;base.track[3].mute=0;base.track[3].level=900;base.track[3].speed=1;base.track[3].prob=1000;base.kit.enabled=1;base.macro[3]=0;base.fx_level=0;
 for(int bank=0;bank<5;bank++)for(int pad=0;pad<8;pad++)for(int tune:{-12,-5,0,12}){
  md_init();base.kit.bank=bank;base.kit.pads[pad].tune=tune;CHECK(md_load(&base));cmd(MD_KIT_TRIGGER,3,pad);render(MD_RATE*2);
 }
 for(int b=0;b<5;b++){md_init();base.kit.bank=b;base.kit.hiss=60;base.track[3].send=800;base.fx_level=700;base.tempo=220;CHECK(md_load(&base));
  for(int k=0;k<300;k++){cmd(MD_KIT_TRIGGER,3,(k*5+b)%8);render(900+(k%7)*113);}}
 for(int id=0;id<MD_BIOMES;id++){md_init();cmd(MD_SCENE,0,id);if(md_pending_biome()>=0)cmd(MD_SCENE_CONFIRM,0,1);cmd(MD_PLAY,0,1);render(MD_RATE*3);}
 std::fprintf(stderr,"PASS kit audio bytes=%llu fnv=%016llx\n",(unsigned long long)bytes_out,(unsigned long long)H);
}
