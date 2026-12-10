#ifdef NDEBUG
#error "CPU2 FX verification requires active assertions"
#endif
#include <cstdlib>
#include <cstdio>
#undef MD_CPU2_CHECK
#define MD_CPU2_CHECK(condition) do { if(!(condition)) {std::fprintf(stderr,"CHECK FAILED line %d: %s\n",__LINE__,#condition);std::abort();} } while(0)
/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * CPU2 FX prototype fault paths (host, device-test backend). Needs -DMD_CPU2_FX -DMD_MIX_DEVICE -DMD_MIX_DEVICE_TEST (no fault-injection define needed). */
#define MD_FX_PROBE 1
#include "dsp/dreams.cpp"
static unsigned fx_probe_echo_head(){return echo_head;}
static struct FxHookInit{FxHookInit(){fx_probe_echo_head_hook=&fx_probe_echo_head;}} fx_hook_init;
#include <cmath>
static void load_fx_patch(unsigned seed){
 md_init();md_set_air(2);stem_rng=0x2545f491u^seed;float lr[512];
 MD_CPU2_CHECK(md_command(MD_SCENE,0,111));md_render(lr,1);if(md_pending_biome()>=0){MD_CPU2_CHECK(md_command(MD_SCENE_CONFIRM,0,1));md_render(lr,1);}
 md_patch p=*md_state();p.journey.mode=0;p.kit.enabled=0;p.fx_level=800;p.reverb_time=700;p.delay_ms=300;p.delay_fb=500;p.quality=1;for(auto &e:p.ext){e.delay_send=500;e.reverb_send=600;}
 MD_CPU2_CHECK(md_load(&p));MD_CPU2_CHECK(md_command(MD_PLAY,0,1));
}
static int16_t ring[600*8];static unsigned ring_pos=100;
static void render_blocks(unsigned blocks,unsigned n,float *lr){
 for(unsigned b=0;b<blocks;b++){
  if(b%11==0)for(int t=0;t<6;t++)md_midi(0x90|t,48+t*3,90,0);
  md_render_stems(lr,n,{ring+ring_pos*8,ring,600-ring_pos});for(unsigned k=0;k<2*n;k++)MD_CPU2_CHECK(std::isfinite(lr[k]));ring_pos=(ring_pos+n)%600;
  if(md_mix_worker_failed_device())return;
 }
}
static bool zero(const void *p,size_t n){const unsigned char *b=(const unsigned char*)p;for(size_t i=0;i<n;i++)if(b[i])return false;return true;}
int main(){
 // --- descriptor validation: overlap, size and range rules
 {static float buf[512];FxJob j={};j.magic=fx_magic;j.process_fx=true;j.n=32;j.eff_l=buf;j.eff_r=buf+64;j.delay_send=buf+128;j.room_send=buf+192;j.echo_feedback=.3f;j.room_decay_eff=.7f;j.room_damp=.3f;j.effect_return=.5f;j.room_hold_decay=.99f;j.room_decay=.7f;j.echo_target=5000.f;
  const auto ok=[&](FxJob x){x.check=fx_check(x);return fx_valid(x);};
  MD_CPU2_CHECK(ok(j));
  {FxJob x=j;x.room_send=x.delay_send;MD_CPU2_CHECK(ok(x));}              // read-only alias of the two inputs is allowed
  {FxJob x=j;x.eff_r=x.eff_l;MD_CPU2_CHECK(!ok(x));}
  {FxJob x=j;x.eff_r=x.eff_l+8;MD_CPU2_CHECK(!ok(x));}                    // partial overlap of the outputs
  {FxJob x=j;x.eff_r=x.eff_l-8;MD_CPU2_CHECK(!ok(x));}
  {FxJob x=j;x.delay_send=x.eff_l;MD_CPU2_CHECK(!ok(x));}                 // output aliases an input
  {FxJob x=j;x.room_send=x.eff_r+16;MD_CPU2_CHECK(!ok(x));}
  {FxJob x=j;x.room_send=x.delay_send+8;MD_CPU2_CHECK(!ok(x));}           // partial overlap of the inputs
  {FxJob x=j;x.n=31;MD_CPU2_CHECK(!ok(x));}{FxJob x=j;x.n=65;MD_CPU2_CHECK(!ok(x));}{FxJob x=j;x.n=64;MD_CPU2_CHECK(ok(x));}
  {FxJob x=j;x.echo_target=17000.f;MD_CPU2_CHECK(!ok(x));}{FxJob x=j;x.room_damp=NAN;MD_CPU2_CHECK(!ok(x));}{FxJob x=j;x.magic^=1;MD_CPU2_CHECK(!ok(x));}{FxJob x=j;x.process_fx=false;MD_CPU2_CHECK(!ok(x));}
  // buffer vs descriptor with separate lengths: a 256-byte buffer (n=64) starting 200 bytes before the descriptor reaches into it; descriptor start inside buffer too
  {static struct{float pre[96];FxJob d;float post[96];} L;static float other[256];
   const auto at=[&](const void *buf,bool input)->bool{   // 256-byte buffer (n=64) at 'buf' against the descriptor stored inside L
    L.d=j;L.d.n=64;L.d.eff_l=other;L.d.eff_r=other+64;L.d.delay_send=other+128;L.d.room_send=other+192;
    if(input)L.d.delay_send=L.d.room_send=(const float*)buf;else L.d.eff_l=(float*)buf;
    L.d.check=fx_check(L.d);return fx_valid(L.d);};
   char *d=(char*)&L.d;
   MD_CPU2_CHECK(!at(d-200,true));MD_CPU2_CHECK(!at(d-200,false));   // starts 200 bytes before the descriptor, reaches 56 bytes into it (the old sizeof-length test passed this)
   MD_CPU2_CHECK(!at(d-4,true));MD_CPU2_CHECK(!at(d+8,true));MD_CPU2_CHECK(!at(d+(sizeof L.d)-4,false));   // last word, inside, and last descriptor word
   MD_CPU2_CHECK(at(d-256,true));MD_CPU2_CHECK(at(d-256,false));MD_CPU2_CHECK(at(d+sizeof L.d,true));MD_CPU2_CHECK(at(d+sizeof L.d,false));   // exactly adjacent on both sides is fine
  }
  {FxJob x=j;x.check=fx_check(x)^1;MD_CPU2_CHECK(!fx_valid(x));}
 }
 // --- boot self test (host stand-in: CPU2 = worker thread, same descriptor checks)
 device_on=1;device_aborted=0;fx_fault_mode=0;MD_CPU2_CHECK(md_fx_device_selftest()==192);MD_CPU2_CHECK(device_on);
 // the matrix really is the independent cross product: every (wow target, hold target, Shimmer 2 mode, tile size) x (AIR off/on) is started, and so is every glide class
 {unsigned combo[2][2][3][4][2]={};unsigned wg_in=0,wg_out=0,hg_in=0,hg_out=0,s_in=0,s_out=0,s_change=0,total=fx_selftest_logged;MD_CPU2_CHECK(total==192);
  const unsigned sz[]={32,33,48,64};
  for(unsigned i=0;i<total;i++){const FxSelftestCase &c=fx_selftest_log[i];unsigned si=0;while(si<4&&sz[si]!=c.n)si++;MD_CPU2_CHECK(si<4);combo[c.wow_target][c.hold_target][c.mode][si][c.air]++;
   if(c.wow_depth&&c.wow_target)wg_in++;if(c.wow_depth&&!c.wow_target)wg_out++;if(c.hold_smooth&&c.hold_target)hg_in++;if(c.hold_smooth&&!c.hold_target)hg_out++;
   if(c.g2&&c.mode&&c.kind==c.mode)s_in++;if(c.g2&&!c.mode&&c.kind)s_out++;if(c.g2&&c.mode&&c.kind&&c.kind!=c.mode)s_change++;}
  unsigned min_combo=1000;for(unsigned a=0;a<2;a++)for(unsigned b=0;b<2;b++)for(unsigned m=0;m<3;m++)for(unsigned z=0;z<4;z++)for(unsigned x=0;x<2;x++)if(combo[a][b][m][z][x]<min_combo)min_combo=combo[a][b][m][z][x];
  std::fprintf(stderr,"boot matrix: %u cases; every (wow x hold x mode x size x AIR) combination at least %u times; glides: wow in %u / out %u, hold in %u / out %u, shimmer2 in %u / out %u / kind change %u\n",total,min_combo,wg_in,wg_out,hg_in,hg_out,s_in,s_out,s_change);
  MD_CPU2_CHECK(min_combo>=1&&wg_in&&wg_out&&hg_in&&hg_out&&s_in&&s_out&&s_change);}
 fx_fault_mode=1;MD_CPU2_CHECK(md_fx_device_selftest()==-1);MD_CPU2_CHECK(!device_on);   // worker fails -> self test fails and retires the worker
 device_on=1;device_aborted=0;fx_fault_mode=2;MD_CPU2_CHECK(md_fx_device_selftest()==-1);MD_CPU2_CHECK(!device_on);   // tampered descriptor rejected
 device_on=1;device_aborted=0;fx_fault_mode=0;
 std::fprintf(stderr,"selftest: 192 cases pass; worker failure and rejected descriptor both fail it and retire the worker\n");
 const unsigned sizes[]={32,33,63,64};
 for(unsigned mode=1;mode<=2;mode++)for(unsigned si=0;si<4;si++){
  const unsigned n=sizes[si];float lr[512];
  device_on=1;device_aborted=0;device_bad=0;device_injection=0;fx_fault_mode=0;fx_fault_seen=false;
  load_fx_patch(mode*10+si);render_blocks(60,64,lr);MD_CPU2_CHECK(!md_mix_worker_failed_device());
  uint32_t c0[5];md_fx_stats(c0);MD_CPU2_CHECK(c0[0]>20&&c0[0]==c0[1]);
  // --- arm: the NEXT FX job fails after it was accepted
  fx_fault_mode=mode;
  for(unsigned guard=0;guard<40&&!md_mix_worker_failed_device();guard++)render_blocks(1,n,lr);
  MD_CPU2_CHECK(md_mix_worker_failed_device());MD_CPU2_CHECK(fx_fault_seen);MD_CPU2_CHECK(!device_on);
  uint32_t c1[5];md_fx_stats(c1);MD_CPU2_CHECK(c1[0]==c1[1]+1);   // one accepted job never completed
  // The FX pass must have run exactly once (mode 1) or not at all (mode 2) - never twice: no serial replay of an accepted job.
  const unsigned expect=mode==1?((fx_fault_pre_head+fx_fault_job_n)&16383u):fx_fault_pre_head;
  MD_CPU2_CHECK(echo_head==expect);
  MD_CPU2_CHECK(md_status()->nonfinite==0);
  // --- fail-stop recovery as the device does it, then the engine plays on (serial, worker retired)
  md_mix_device_recover();
  MD_CPU2_CHECK(zero(echo,sizeof echo)&&zero(room,sizeof room)&&zero(shimmer_buf,sizeof shimmer_buf)&&zero(room_diffusion,sizeof room_diffusion));
  MD_CPU2_CHECK(fx_smooth==0&&echo_lp==0&&tape_valid==0&&writehead==0&&!fx_active);
  device_injection=0;fx_fault_mode=0;device_aborted=0;   // md_mix_block_begin() clears the abort flag on the device; the worker stays retired
  MD_CPU2_CHECK(md_command(MD_PLAY,0,1));
  float peak=0;for(unsigned b=0;b<60;b++){render_blocks(1,64,lr);for(unsigned k=0;k<128;k++)peak=fmaxf(peak,fabsf(lr[k]));}
  MD_CPU2_CHECK(peak>0.f&&!md_mix_worker_failed_device());
  uint32_t c2[5];md_fx_stats(c2);MD_CPU2_CHECK(c2[0]==c1[0]&&c2[3]>c1[3]);   // retired worker: no new job accepted, FX runs serially
  std::fprintf(stderr,"fault mode %u n=%u: accepted %u completed %u, echo_head pre=%u job_n=%u final=%u, serial after recover %u\n",mode,n,c1[0],c1[1],fx_fault_pre_head,fx_fault_job_n,echo_head,c2[3]-c1[3]);
 }
 std::fprintf(stderr,"PASS fault paths\n");
}
