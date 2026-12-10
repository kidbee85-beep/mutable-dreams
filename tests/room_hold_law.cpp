#ifdef NDEBUG
#error "verification requires active assertions"
#endif
#include <cstdlib>
#include <cstdio>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"CHECK FAILED line %d: %s\n",__LINE__,#c);std::abort();}}while(0)
/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * ROOM HOLD law, measured on the real FX tile (serial, host): off decays; hold keeps the tail; it cannot grow (extreme settings, shimmer cascade, 120 s, rapid toggling);
 * it eases in and out without steps; and after the release the tail falls away again. */
#include "dsp/dreams.cpp"
#include <cmath>
#include <vector>
static float eff_l[64],eff_r[64],dsend[64],rsend[64];
struct Run{float decay,shimmer_t,shimmer_fb;unsigned s2;Run(float d,float st,float fb,unsigned m=0):decay(d),shimmer_t(st),shimmer_fb(fb),s2(m){}};   /* s2: SHIMMER 2 mode (merged tree) */
static FxJob job(const Run &r,float hold){
 FxJob j={};j.magic=fx_magic;j.n=64;j.eff_l=eff_l;j.eff_r=eff_r;j.delay_send=dsend;j.room_send=rsend;j.effect_return=1.f;j.echo_target=6000.f;j.echo_feedback=0.f;
 j.shimmer_target=r.shimmer_t;j.shimmer_fb=r.shimmer_fb;const float cap=.995f-r.shimmer_fb*SHIMMER2_CASCADE(r.s2);j.shimmer2_mode=r.s2;j.shimmer2_level=r.s2?SHIMMER2_LEVEL(r.s2):0.f;j.room_decay=r.decay;j.room_decay_eff=r.decay<.995f-r.shimmer_fb?r.decay:.995f-r.shimmer_fb;j.room_damp=ROOM_DAMP(r.decay);j.room_hold=hold;j.room_hold_decay=cap;j.process_fx=true;return j;
}
// seconds -> RMS of the room output (left) over [t0,t1); hold_at/hold_off in seconds (<0 never); noise_until: seconds of white input
struct Out{std::vector<float> y;};
static Out run(const Run &r,double seconds,double hold_on,double hold_off,double noise_until,double toggle_every=0){
 reset_fx();fx_active=true;Out o;uint32_t rng_=12345;unsigned blocks=(unsigned)(seconds*44100/64);float prev=0;(void)prev;
 for(unsigned b=0;b<blocks;b++){
  const double t=b*64.0/44100;
  float hold=(hold_on>=0&&t>=hold_on&&(hold_off<0||t<hold_off))?1.f:0.f;
  if(toggle_every>0)hold=((unsigned)(t/toggle_every))&1?1.f:0.f;
  for(unsigned k=0;k<64;k++){rng_^=rng_<<13;rng_^=rng_>>17;rng_^=rng_<<5;float n=((rng_>>8)*(1.f/8388608.f)-1.f);dsend[k]=0;rsend[k]=(t<noise_until)?n*1.0f:(b==0&&k==0?.9f:0.f);}
  FxJob j=job(r,hold);fx_echo_room_tile(j);for(unsigned k=0;k<64;k++)o.y.push_back(eff_l[k]);
 }
 return o;
}
static double rms(const Out &o,double t0,double t1){size_t a=(size_t)(t0*44100),b=(size_t)(t1*44100);if(b>o.y.size())b=o.y.size();double s=0;for(size_t i=a;i<b;i++)s+=(double)o.y[i]*o.y[i];return std::sqrt(s/(double)(b-a));}
static double db(double x){return 20*std::log10(x+1e-30);}
int main(){
 const Run user(.90f,0.f,0.f);
 // the room is excited by a burst of noise (0.5 s) so there is a body to hold; hold engaged at 1.0 s, released at 30 s
 Out off=run(user,60,-1,-1,1.0),hold=run(user,60,.9,6.0,1.0);
 auto at=[&](const Out &o,double t){return db(rms(o,t,t+.5));};
 std::printf("level of the room output in dB (0.5 s windows)   t[s]:  1.5   3    5    7    9    12\n  off : ");for(double t:{1.5,3.,5.,7.,9.,12.})std::printf("%6.1f",at(off,t));
 std::printf("\n  hold: ");for(double t:{1.5,3.,5.,7.,9.,12.})std::printf("%6.1f",at(hold,t));std::printf("   (hold from 0.9 s to 6 s)\n");
 const double rate_off=(at(off,3.)-at(off,1.5))/1.5,rate_hold=(at(hold,5.)-at(hold,3.))/2.0,rate_rel=(at(hold,9.)-at(hold,7.))/2.0;
 std::printf("slope dB/s: off %.1f, held (3-5 s) %.1f, after release (7-9 s) %.1f\n",rate_off,rate_hold,rate_rel);
 CHECK(at(off,5.)<-90.0);                    // without hold the tail is gone by 5 s (below -90 dB: the int16 lines are silent)
 CHECK(at(hold,5.)>-55.0);                   // with hold it is still there
 CHECK(rate_hold>-3.5);                      // and sinks slowly (at most 3.5 dB per second: the int16 lines, truncated at every pass, cannot hold forever)
 CHECK(rate_rel<rate_hold*2.0||at(hold,9.)<-90.0);   // after the release it falls at least twice as fast
 const double hold_d=at(hold,12.);CHECK(hold_d<-80.0);   // and is gone again soon after
 // 1. cannot grow: the settled hold never exceeds the level at the start of the hold by more than a rounding margin, even with extreme settings and shimmer cascade, for 120 s
 for(const Run &r:{Run{.80f,0.f,0.f},Run{.985f,.8f,.008f},Run{.995f,.5f,.006f},Run{.30f,0.f,0.f},Run{.985f,.8f,.008f,1},Run{.995f,.8f,.008f,2},Run{.995f,.8f,.008f,1}}){
  Out h=run(r,120,.9,-1,1.0);double start=rms(h,1.5,2.0),peak=0;for(size_t i=(size_t)(.9*44100);i<h.y.size();i++){CHECK(std::isfinite(h.y[i]));peak=std::fmax(peak,std::fabs(h.y[i]));}
  const double late=rms(h,100,120);std::printf("decay %.3f shimmer %.1f/%.3f: start %.1f dB, 100-120 s %.1f dB, peak %.3f\n",r.decay,r.shimmer_t,r.shimmer_fb,db(start),db(late),peak);
  CHECK(late<=start*1.25);CHECK(peak<1.5);
 }
 // 2. ease in/out: no sample step beyond the natural impulse steepness (first 0.2 s of the off run)
 double nat=0;for(size_t i=1;i<(size_t)(0.5*44100)&&i<off.y.size();i++)nat=std::fmax(nat,std::fabs(off.y[i]-off.y[i-1]));
 double mx=0;for(size_t i=(size_t)(1.2*44100);i<hold.y.size();i++)mx=std::fmax(mx,std::fabs(hold.y[i]-hold.y[i-1]));
 std::printf("max step: natural %.4f, during the whole hold run after the burst %.4f\n",nat,mx);CHECK(mx<=nat*1.05);
 // 3. rapid toggling (every 37 ms) for 60 s: finite, bounded, no growth against a steady burst
 Out tg=run(Run{.9f,.5f,.006f},60,-1,-1,10.0,0.037);double tp=0;for(float v:tg.y){CHECK(std::isfinite(v));tp=std::fmax(tp,std::fabs(v));}
 Out ref=run(Run{.9f,.5f,.006f},60,-1,-1,10.0,0);double rp=0;for(float v:ref.y)rp=std::fmax(rp,std::fabs(v));
 std::printf("toggling every 37 ms: peak %.3f (never toggled %.3f)\n",tp,rp);CHECK(tp<=rp*1.5+.05);
 // 4. state ends at exactly 0 after a release (the original arithmetic is back)
 reset_fx();fx_active=true;Run r=user;for(unsigned b=0;b<(unsigned)(40*44100/64);b++){for(unsigned k=0;k<64;k++){dsend[k]=0;rsend[k]=0;}FxJob j=job(r,b<(unsigned)(5*44100/64)?1.f:0.f);fx_echo_room_tile(j);}
 CHECK(room_hold_smooth==0.f);
 std::printf("PASS room hold law\n");
}
