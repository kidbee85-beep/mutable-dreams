/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * Deterministic output/stem/PCM fixtures for an independent 2.4 -> 2.5 comparison.
 * Run the same probe against both engines. Host audio is not device headroom.
 */
#include "dsp/dreams.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/stat.h>

extern "C" float md_audio_output24(int32_t *,const float *,unsigned,unsigned,float,float);
static float lr[256];
static int16_t stems[128*8];
static int32_t pcm[256];
static uint64_t hash_bytes(uint64_t h,const void *data,size_t bytes){
 const unsigned char *p=(const unsigned char *)data;
 for(size_t k=0;k<bytes;k++)h=(h^p[k])*1099511628211ull;
 return h;
}
static void command(int c,int i,int v){assert(md_command(c,i,v));}
static void fixture(const char *dir,int kind,bool match){
 md_init();md_set_level_match(match);
 const int biome=kind==1?2:kind==2?269:kind==4?64:0;
 command(MD_SCENE,0,biome);md_render(lr,128);
 if(md_pending_biome()>=0){command(MD_SCENE_CONFIRM,0,1);md_render(lr,128);}
 if(kind==3){md_patch p=*md_state();p.biome_id=-1;assert(md_load(&p));}
 if(kind==4){
  command(MD_TONE_PRESET,0,110);command(MD_LEVEL,0,700);
  command(MD_HITS,0,2);command(MD_LENGTH,0,16);
 }
 command(MD_PLAY,0,1);
 const std::string path=std::string(dir)+"/case-"+std::to_string(kind)+(match?"-on.f32":"-off.f32");
 FILE *f=fopen(path.c_str(),"wb");assert(f);
 uint64_t stemhash=1469598103934665603ull,pcmhash=stemhash;
 double power=0,peak=0;unsigned clipped=0;float gain=1.f;
 const unsigned warm=3u*MD_RATE/128u,blocks=7u*MD_RATE/128u;
 for(unsigned b=0;b<blocks;b++){
  memset(stems,0,sizeof stems);md_render_stems(lr,128,{stems,stems,128});
  for(float x:lr){assert(std::isfinite(x));assert(fabsf(x)<=1.f);}
  gain=md_audio_output24(pcm,lr,128,4096,gain,1.f);
  for(int32_t x:pcm)assert(x>=-8388608&&x<=8388607);
  if(b<warm)continue;
  assert(fwrite(lr,sizeof lr,1,f)==1);
  stemhash=hash_bytes(stemhash,stems,sizeof stems);pcmhash=hash_bytes(pcmhash,pcm,sizeof pcm);
  for(float x:lr){power+=(double)x*x;peak=fmax(peak,fabs(x));clipped+=fabsf(x)>=1.f;}
 }
 assert(fclose(f)==0);
 printf("%d\t%d\t%.9f\t%.9f\t%u\t%016llx\t%016llx\n",kind,match,
        sqrt(power/((blocks-warm)*256u)),peak,clipped,
        (unsigned long long)stemhash,(unsigned long long)pcmhash);
}
int main(int argc,char **argv){
 assert(argc==2);assert(mkdir(argv[1],0755)==0);
 puts("case\tmatch\trms\tpeak\tclipped\tstem_fnv64\tpcm_fnv64");
 for(int kind=0;kind<5;kind++)for(int match=0;match<2;match++)fixture(argv[1],kind,match);
 puts("PASS finite bounded mix and 24-bit PCM; comparison requires both reference and candidate files");
}
