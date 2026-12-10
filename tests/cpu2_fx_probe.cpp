#ifdef NDEBUG
#error "CPU2 FX verification requires active assertions"
#endif
#include <cstdlib>
#include <cstdio>
#undef MD_CPU2_CHECK
#define MD_CPU2_CHECK(condition) do { if(!(condition)) {std::fprintf(stderr,"CHECK FAILED line %d: %s\n",__LINE__,#condition);std::abort();} } while(0)
/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * CPU2 FX prototype parity probe. Same source runs against the frozen serial reference (dreams.cpp of 60a7c65, via MD_REFERENCE_DSP)
 * and the candidate; the byte stream (audio, stems, every echo/room/shimmer/tape/grain/RNG state, effect counters excluded) must be identical. */
#ifdef MD_REFERENCE_DSP
#include MD_REFERENCE_DSP
#else
#include "dsp/dreams.cpp"
#endif
#include <cstdio>
#include <cfenv>
#include <cmath>
static uint64_t H=1469598103934665603ull;static uint64_t total_bytes=0;
static void put(const void *p,size_t n){const unsigned char *b=(const unsigned char*)p;for(size_t i=0;i<n;i++)H=(H^b[i])*1099511628211ull;total_bytes+=n;
 if(std::fwrite(p,1,n,stdout)!=n)std::abort();}
static void states(){
 put(tape,sizeof tape);put(echo,sizeof echo);put(room,sizeof room);put(room_diffusion,sizeof room_diffusion);put(shimmer_buf,sizeof shimmer_buf);
 const float f[]={fx_smooth,delay_smooth,echo_lp,fx_highpass_in,fx_highpass_out,shimmer_lp,shimmer_dc,shimmer_g,feedback_lp,grain_noise_smooth,grain_noise_lp,dcx[0],dcx[1],dcy[0],dcy[1],room_lp[0],room_lp[1],room_lp[2],room_lp[3],smooth[3]};put(f,sizeof f);
 const uint32_t u[]={echo_head,room_head[0],room_head[1],room_head[2],room_head[3],diffusion_head[0],diffusion_head[1],shimmer_w,shimmer_d,(uint32_t)shimmer_dirty,(uint32_t)fx_active,writehead,grainclock,tape_valid,rng,stmlib::Random::state(),stem_rng};put(u,sizeof u);
 put(grains,sizeof grains);put(&stats.peak,sizeof stats.peak);put(&stats.grain_writes,sizeof stats.grain_writes);put(&stats.nonfinite,sizeof stats.nonfinite);
}
#ifdef MD_CPU2_FX
static uint64_t fx_total[5];
static void fx_accumulate(){uint32_t c[5];md_fx_stats(c);for(int i=0;i<5;i++)fx_total[i]+=c[i];}   /* md_init clears the counters */
#else
static void fx_accumulate(){}
#endif
static int16_t ring[600*8];
struct Cfg{int fx,room,delay_ms,delay_fb,air,noise,feedback,quality,freeze,reverse,pitch,send_d,send_r,itinera;};
static void run(const Cfg &c,unsigned id,unsigned seed){
 const unsigned sizes[]={1,7,31,32,33,63,64,65,127,128,129,255,256,40,64,64};
 fx_accumulate();md_init();md_set_air(c.air);stem_rng=0x2545f491u^seed;
 MD_CPU2_CHECK(md_command(MD_SCENE,0,id));unsigned lrt[2];(void)lrt;float lr[512];md_render(lr,1);if(md_pending_biome()>=0){MD_CPU2_CHECK(md_command(MD_SCENE_CONFIRM,0,1));md_render(lr,1);}
 md_patch p=*md_state();p.journey.mode=0;p.kit.enabled=0;p.seed=0x12345678u^seed;p.fx_level=c.fx;p.reverb_time=c.room;p.delay_ms=c.delay_ms;p.delay_fb=c.delay_fb;p.grain_noise=c.noise;p.feedback=c.feedback;p.quality=c.quality;p.reverse=c.reverse;p.grain_pitch=c.pitch;p.macro[3]=900;
 for(auto &e:p.ext){e.delay_send=c.send_d;e.reverb_send=c.send_r;}
#ifdef MD_ECHO_WOW_PROBE
 p.motion.echo_wow=(uint8_t)(100u-(seed*37u)%61u);   /* 40..100: ECHO-MOTION on from the start (a different depth per run) */
#endif
 MD_CPU2_CHECK(md_load(&p));
 if(c.itinera)MD_CPU2_CHECK(md_command(MD_ITINERA_START,c.itinera-1,md_itinera_defaults(c.itinera-1)&~3u));
 else MD_CPU2_CHECK(md_command(MD_PLAY,0,1));
 unsigned pos=500;
 for(unsigned block=0;block<260;block++){
  if(block%31==0)for(int t=0;t<6;t++)md_midi(0x90|t,48+t*3+(block%5),80+t*4,0);
  if(block%31==9)for(int t=0;t<6;t++)md_midi(0x80|t,48+t*3+((block-9)%5),0,0);
  if(block==100)md_command(MD_FREEZE,0,1);if(block==140)md_command(MD_FREEZE,0,c.freeze);
  if(block==170)md_command(MD_FX_LEVEL,0,0);if(block==215)md_command(MD_FX_LEVEL,0,c.fx?c.fx:700);   /* FX off long enough to rest_fx(), then on again */
  if(block==60)md_set_air((c.air+1)&3);if(block==120)md_set_air(c.air);
#ifdef MD_ROOM_HOLD_PROBE
  if(block==50)md_set_room_hold(1);if(block==100)md_set_room_hold(0);if(block==130)md_set_room_hold(1);if(block==175)md_set_room_hold(0);if(block==225)md_set_room_hold(1);   /* in, out, in again during the FX-off gap and its return */
#endif
#ifdef MD_SHIMMER2_PROBE
  if(block==30)md_set_shimmer2(1);if(block==80)md_set_shimmer2(2);if(block==95)md_set_shimmer2(1);if(block==140)md_set_shimmer2(0);if(block==185)md_set_shimmer2(2);if(block==225)md_set_shimmer2(1);   /* on, switch kind while sounding, off, on again */
#endif
#ifdef MD_ECHO_WOW_PROBE
  if(!c.itinera){if(block==80)MD_CPU2_CHECK(md_command(MD_ECHO_WOW,0,25));if(block==190)MD_CPU2_CHECK(md_command(MD_ECHO_WOW,0,0));if(block==245)MD_CPU2_CHECK(md_command(MD_ECHO_WOW,0,100));}   /* depth glides, off (snaps to 0) and on again; like DELAY_FB not a command during a dream */
#endif
  const unsigned n=sizes[block%16];for(auto &v:ring)v=0x1234;
  md_render_stems(lr,n,{ring+pos*8,ring,600-pos});for(unsigned k=0;k<2*n;k++)MD_CPU2_CHECK(std::isfinite(lr[k]));
  put(lr,n*2*sizeof(float));for(unsigned k=0;k<n;k++)put(ring+((pos+k)%600)*8,16);pos=(pos+n)%600;
  if(block%13==0)states();
 }
 states();
}
int main(){
 if(const char *r=std::getenv("MD_ROUND")){if(*r=='u')MD_CPU2_CHECK(std::fesetround(FE_UPWARD)==0);if(*r=='d')MD_CPU2_CHECK(std::fesetround(FE_DOWNWARD)==0);if(*r=='z')MD_CPU2_CHECK(std::fesetround(FE_TOWARDZERO)==0);}
 const unsigned ids[]={111,0,37,299,282,264,7,220};
 const Cfg cfgs[]={
  {700,500,300,500,0,0,500,1,0,0,0,300,450,0},   /* echo+room, no shimmer */
  {800,850,349,560,3,300,800,1,0,0,0,700,800,0}, /* long room, AIR 3 shimmer, noise air, feedback */
  {1000,100,40,0,1,0,100,0,1,1,-7,0,1000,0},     /* ECO, reverse, frozen tape, only room */
  {400,400,350,800,2,1000,850,1,0,0,12,1000,0,0},/* heavy echo feedback, AIR 2 */
  {0,500,300,500,3,200,700,1,0,0,0,300,300,0},   /* FX off from the start (idle path), grain only */
  {900,700,250,600,2,100,600,1,0,0,0,500,600,1}, /* Itinera: moving room + level gain */
  {900,700,250,600,0,0,600,1,0,0,-12,500,600,2}, /* second dream */
 };
 unsigned n=0;
 for(const auto &c:cfgs)for(unsigned i=0;i<(c.itinera?1u:3u);i++){run(c,ids[(n+i)%8],n*7+i);n++;}
 #ifdef MD_CPU2_FX
 fx_accumulate();
 {const uint64_t *c=fx_total;std::fprintf(stderr,"FX_COUNTS accepted=%llu completed=%llu serial_small=%llu serial_refused=%llu serial_idle=%llu\n",(unsigned long long)c[0],(unsigned long long)c[1],(unsigned long long)c[2],(unsigned long long)c[3],(unsigned long long)c[4]);
  MD_CPU2_CHECK(c[0]==c[1]);
  #ifdef MD_EXPECT_OFFLOAD
  MD_CPU2_CHECK(c[0]>1000&&c[2]>0&&c[4]>0);
  #endif
 }
 #endif
 std::fprintf(stderr,"PASS runs=%u bytes=%llu fnv=%016llx\n",n,(unsigned long long)total_bytes,(unsigned long long)H);
}
