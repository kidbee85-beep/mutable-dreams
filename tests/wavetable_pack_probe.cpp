#ifdef NDEBUG
#error "verification requires active assertions"
#endif
/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * Satin/Spectral half tables: (1) every pair of neighbouring points of every full 257-point row, rebuilt by wt_pair from the stored half rows, is bit-identical to the 2.4 table
 * (given as MD_OLD_TABLES, the 2.4 satin_tables.inc); (2) the audio stream of Satin and Spectral voices over notes, tone, harmonics, shape and pitch bend is hashed on stdout
 * and compared between this tree and a frozen reference (MD_REFERENCE_DSP). */
#ifdef MD_REFERENCE_DSP
#include MD_REFERENCE_DSP
#else
#include "dsp/dreams.cpp"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"CHECK FAILED line %d: %s\n",__LINE__,#c);std::abort();}}while(0)
static uint64_t H=1469598103934665603ull,bytes_out=0;
static void put(const void *p,size_t n){const unsigned char *b=(const unsigned char*)p;for(size_t i=0;i<n;i++)H=(H^b[i])*1099511628211ull;bytes_out+=n;std::fwrite(p,1,n,stdout);}
static float lr[512];static int16_t stems[256*8];
static void render(unsigned n){while(n){unsigned z=n>128?128:n;md_render_stems(lr,z,{stems,stems,256});for(unsigned i=0;i<2*z;i++)CHECK(std::isfinite(lr[i]));put(lr,2*z*sizeof(float));put(stems,z*8*sizeof(int16_t));n-=z;}}
#if defined(MD_OLD_TABLES) && !defined(MD_REFERENCE_DSP)
namespace oldtab{
#include MD_OLD_TABLES
}
static void check_tables(){
 unsigned pairs=0;
 for(int which=0;which<2;which++)for(int band=0;band<4;band++)for(int shape=0;shape<4;shape++){
  const float *half=(which?spectral_table:satin_table)[band][shape];const float *full=(which?oldtab::spectral_table:oldtab::satin_table)[band][shape];
  for(int at=0;at<256;at++){float a,b;wt_pair(half,at,a,b);uint32_t x[2],y[2];std::memcpy(x,&a,4);std::memcpy(x+1,&b,4);std::memcpy(y,full+at,4);std::memcpy(y+1,full+at+1,4);CHECK(x[0]==y[0]&&x[1]==y[1]);pairs++;}
 }
 std::fprintf(stderr,"TABLES %u point pairs bit-identical (2 tables x 16 rows x 256)\n",pairs);
}
#endif
int main(){
#if defined(MD_OLD_TABLES) && !defined(MD_REFERENCE_DSP)
 check_tables();static_assert(sizeof(satin_table)==4*4*129*4&&sizeof(spectral_table)==4*4*129*4,"half rows");
#endif
 unsigned runs=0;
 for(int model:{MD_SATIN,MD_SPECTRAL})for(int note:{24,36,48,60,72,84,96,108})for(int tone:{0,330,660,1000})for(int harm:{0,500,1000})for(int shape:{0,500,1000})for(int wheel:{0,16383}){
  md_init();md_patch p=*md_state();p.seed=0x1f2e3d4cu;p.locked=1;p.quality=1;p.journey.mode=0;p.kit.enabled=0;p.fx_level=300;
  for(unsigned i=0;i<6;i++){p.track[i].mute=i!=0;p.track[i].send=0;}
  auto &t=p.track[0];t.model=model;t.note=note>96?96:note;t.level=700;t.tone=tone;t.harm=harm;t.shape=shape;t.filter=2;t.cutoff=900;t.resonance=200;t.attack=60;t.decay=700;
  CHECK(md_load(&p));for(unsigned i=0;i<6;i++)md_set_midi_route(i,i?0:1);
  md_midi(0xb0,101,0,0);md_midi(0xb0,100,0,0);md_midi(0xb0,6,24,0);md_midi(0xe0,wheel&127,wheel>>7,0);
  md_midi(0x90,note,100,0);render(MD_RATE/8);md_midi(0x80,note,0,0);render(MD_RATE/16);runs++;
 }
 // all 312 factory Biomes with their own Satin/Spectral voices
 for(int id=0;id<MD_BIOMES;id++){md_init();CHECK(md_command(MD_SCENE,0,id));md_render(lr,1);if(md_pending_biome()>=0){CHECK(md_command(MD_SCENE_CONFIRM,0,1));md_render(lr,1);}CHECK(md_command(MD_PLAY,0,1));render(MD_RATE*2);}
 std::fprintf(stderr,"PASS wavetable audio runs=%u + %d Biomes bytes=%llu fnv=%016llx\n",runs,MD_BIOMES,(unsigned long long)bytes_out,(unsigned long long)H);
}
