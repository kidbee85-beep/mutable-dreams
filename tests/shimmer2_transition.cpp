#ifdef NDEBUG
#error "verification requires active assertions"
#endif
#include <cstdlib>
#include <cstdio>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"CHECK FAILED line %d: %s\n",__LINE__,#c);std::abort();}}while(0)
/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * R2/R3 of the Room Hold + Shimmer 2 review, through the real fx_stage (job construction, worker/serial tile, final sum):
 *  - the loop must not regenerate while a Shimmer 2 kind fades out (2->0, 1->0, 2->1, 1->2, 0->1, 0->2) at AIR 3 / maximum room, with and without Room Hold, after a long settling with loud input;
 *    measured as the energy of the room lines themselves (not the clipped, DC-blocked output);
 *  - shimmer2_g never rests between 0 and 1e-5: it ends at exactly 0 with kind 0 and phase 0, also after AIR off, and a reactivation after silence is bit-identical to a fresh start. */
#define MD_FX_PROBE 1
#include "dsp/dreams.cpp"
#include <cmath>
#include <vector>
#include <cstring>
static float lr_[128],send_[64],ds_[64],rs_[64],duck_[64],el_[64],er_[64],wl_[64],wr_[64],roff_[4]={0,0,0,0};
static uint32_t rg=4242;
static float rnd(){rg^=rg<<13;rg^=rg>>17;rg^=rg<<5;return (rg>>8)*(1.f/8388608.f)-1.f;}
static double energy(){double e=0;for(unsigned i=0;i<room_cells;i++)e+=(double)room[i]*room[i];return e/room_cells;}
static double mean(){double e=0;for(unsigned i=0;i<room_cells;i++)e+=room[i];return e/room_cells;}
static void setup(){
 md_init();patch.fx_level=1000;fx_active=true;reset_fx();md_set_air(3);for(unsigned k=0;k<64;k++)duck_[k]=1.f;
}
// one block of 64 frames through the real fx stage; room_decay .985 is the MAXIMUM of room_decay_for(850)
static void block(float noise_amp,float tone_amp,double &tphase,unsigned mode,int hold){
 md_set_shimmer2((int)mode);md_set_room_hold(hold);
 for(unsigned k=0;k<64;k++){const float x=noise_amp*rnd()+tone_amp*(float)std::sin(tphase);tphase+=2*M_PI*441.0/44100.0;rs_[k]=x;ds_[k]=0;send_[k]=0;lr_[2*k]=lr_[2*k+1]=0;}
 float lg=1.f;bool ok=true;fx_stage(lr_,64,send_,ds_,rs_,duck_,el_,er_,wl_,wr_,1.f,0.f,.5f,.5f,false,.3f,.985f,1.f,6000.f,4,false,roff_,false,lg,0.f,ok);CHECK(ok);
 for(unsigned k=0;k<128;k++)CHECK(std::isfinite(lr_[k]));
}
int main(){
 const unsigned from_to[][2]={{2,0},{1,0},{2,1},{1,2},{0,1},{0,2},{1,1},{2,2}};
 unsigned worst_i=0;double worst=0;
 for(int hold=0;hold<=1;hold++)for(const auto &ft:from_to){
  setup();double tp=0;
  // long settling: 30 s of loud input with the first mode (hold only afterwards: the loop is driven hardest without hold; with hold the input fades out)
  const unsigned settle=(unsigned)(30*44100/64);
  for(unsigned b=0;b<settle;b++)block(.9f,.3f,tp,ft[0],0);
  // the transition: input stops, mode changes and the hold (if any) engages at the same moment
  const double e0=energy();double peak=e0;std::vector<double> e;
  for(unsigned b=0;b<(unsigned)(90*44100/64);b++){block(0.f,0.f,tp,ft[1],hold);const double v=energy();peak=std::fmax(peak,v);if(b%172==0)e.push_back(v);}
  const double growth=peak/e0;if(growth>worst){worst=growth;worst_i=(unsigned)(ft[0]*10+ft[1])+(hold?100u:0u);}
  const double after=e.back()/e0;
  std::printf("hold %d  %u->%u: energy at the switch %.1f, peak after it x%.4f, 90 s later x%.2e, DC %.2f\n",hold,ft[0],ft[1],e0,growth,after,mean());
  CHECK(growth<=1.02);          // the room lines never gain energy once the input has stopped
  CHECK(after<1e-2);            // and the tail falls away (the int16 lines are truncated at every pass)
 }
 std::printf("worst growth after the switch: x%.4f (case %u)\n",worst,worst_i);
 // a tiny start state (about 16 LSB in every room cell) with no input at all: a loop gain above 1 would grow it to the clip limit (the loud settle above is clip-limited and hides that)
 for(unsigned mode:{0u,1u,2u})for(int hold=0;hold<=1;hold++)for(unsigned air:{0u,3u}){
  setup();md_set_air((int)air);double tp=0;for(unsigned i=0;i<room_cells;i++)room[i]=(int16_t)(((int)(rnd()*16.f)));
  // let the shimmer ring carry signal too: a short low burst
  for(unsigned b=0;b<64;b++)block(.002f,0.f,tp,mode,hold);
  const double e0=energy();double peak=e0;
  for(unsigned b=0;b<(unsigned)(60*44100/64);b++){block(0.f,0.f,tp,mode,hold);peak=std::fmax(peak,energy());}
  std::printf("tiny start, AIR %u, mode %u, hold %d: energy %.2f -> peak x%.3f, after 60 s %.2e\n",air,mode,hold,e0,peak/e0,energy());
  CHECK(peak<=e0*1.5+1.0);CHECK(energy()<=e0);
 }
 // R2 directly: while an old kind is still audible the decay cap keeps ITS (stronger) cascade share; only when it has really gone does the cap follow the target
 {const float fb=.008f,base=.995f-fb;
  struct Case{unsigned old_kind,target;float expect_factor;};
  for(const Case &c:{Case{2,0,1.7f},Case{1,0,1.55f},Case{2,1,1.7f},Case{1,2,1.7f},Case{0,1,1.55f},Case{0,2,1.7f}}){
   setup();double tp=0;fx_probe_cap=0.f;shimmer2_kind=(uint8_t)c.old_kind;shimmer2_g=c.old_kind?.3f:0.f;room_hold_smooth=1.f;
   block(0.f,0.f,tp,c.target,1);   // first block: the old kind is audible (g about .3)
   const float first=fx_probe_cap;const float want=.995f-fb*c.expect_factor;
   unsigned blocks=0;bool dropped=false;float last=first;
   for(unsigned b=0;b<(unsigned)(3*44100/64);b++){block(0.f,0.f,tp,c.target,1);blocks++;last=fx_probe_cap;if(!c.target&&shimmer2_g==0.f)dropped=true;}
   std::printf("old kind %u -> target %u: cap %.5f (design %.5f) while fading; after 3 s %.5f, g %.2e kind %u\n",c.old_kind,c.target,first,want,last,shimmer2_g,shimmer2_kind);
   CHECK(std::fabs(first-want)<1e-6f);
   if(!c.target)CHECK(dropped&&shimmer2_g==0.f&&shimmer2_kind==0);
   (void)base;
  }
 }
 // R3: shimmer2_g ends at exactly 0, kind 0, phase 0 whatever the path
 for(unsigned mode:{1u,2u}){
  setup();double tp=0;for(unsigned b=0;b<(unsigned)(5*44100/64);b++)block(.5f,.3f,tp,mode,0);CHECK(shimmer2_g>0.f);
  for(unsigned b=0;b<(unsigned)(10*44100/64);b++)block(0.f,0.f,tp,0,0);   // mode off, input off, AIR still on: fades out
  CHECK(shimmer2_g==0.f&&shimmer2_kind==0&&shimmer2_d==0);
  // AIR off while Shimmer 2 sounds: everything clears and the states are exactly zero
  setup();tp=0;for(unsigned b=0;b<(unsigned)(5*44100/64);b++)block(.5f,.3f,tp,mode,0);
  md_set_air(0);for(unsigned b=0;b<(unsigned)(10*44100/64);b++)block(0.f,0.f,tp,mode,0);
  CHECK(shimmer2_g==0.f&&shimmer2_kind==0&&shimmer2_d==0&&shimmer_g==0.f&&!shimmer_dirty);
  for(unsigned i=0;i<shimmer_len;i++)CHECK(shimmer_buf[i]==0);
 }
 // a reactivation after silence equals a fresh start, bit for bit (mode 2, then 1)
 for(unsigned mode:{2u,1u}){
  std::vector<float> a,b;
  for(int pass=0;pass<2;pass++){
   setup();rg=999;double tp=0;
   if(pass==1){   // history: sound, AIR off, long silence (room dead), AIR on again
    for(unsigned k=0;k<(unsigned)(6*44100/64);k++)block(.5f,.3f,tp,mode,0);
    md_set_air(0);for(unsigned k=0;k<(unsigned)(40*44100/64);k++)block(0.f,0.f,tp,mode,0);
    md_set_air(3);CHECK(energy()==0.0);
    {   // everything except the shimmer lifecycle starts fresh (effect return smoothing, echo, highpass, heads): keep only the shimmer states of the history
     static int16_t keep[shimmer_len];std::memcpy(keep,shimmer_buf,sizeof keep);const unsigned kw=shimmer_w,kd=shimmer_d,kd2=shimmer2_d;const float klp=shimmer_lp,kdc=shimmer_dc,kg=shimmer_g,kg2=shimmer2_g;const bool kdirty=shimmer_dirty;const uint8_t kk=shimmer2_kind;
     reset_fx();fx_active=true;std::memcpy(shimmer_buf,keep,sizeof keep);shimmer_w=kw;shimmer_d=kd;shimmer2_d=kd2;shimmer_lp=klp;shimmer_dc=kdc;shimmer_g=kg;shimmer2_g=kg2;shimmer_dirty=kdirty;shimmer2_kind=kk;
    }
    // the fresh run has rng/phase restarted: restart them too
    rg=999;tp=0;
   }
   std::vector<float> &out=pass?b:a;
   for(unsigned k=0;k<(unsigned)(3*44100/64);k++){block(.5f,.3f,tp,mode,0);for(unsigned i=0;i<128;i++)out.push_back(lr_[i]);}
  }
  CHECK(a.size()==b.size());size_t diff=0;for(size_t i=0;i<a.size();i++)if(a[i]!=b[i])diff++;
  std::printf("mode %u: reactivation after silence vs fresh start: %zu of %zu samples differ\n",mode,diff,a.size());CHECK(diff==0);
 }
 std::printf("PASS shimmer 2 transitions and lifecycle\n");
}
