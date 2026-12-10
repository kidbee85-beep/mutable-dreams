#ifdef NDEBUG
#error "verification requires active assertions"
#endif
#include <cstdlib>
#include <cstdio>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"CHECK FAILED line %d: %s\n",__LINE__,#c);std::abort();}}while(0)
/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * SHIMMER 2 law, measured on the real FX tile (serial, host): the second head sounds at exactly x1.5 (fifth up) or x0.5 (octave down) of the input, the other bins do not
 * grow, the loop stays bounded and decays at the extreme settings, a change of kind or an on/off toggle does not click, and mode 0 leaves no state. */
#include "dsp/dreams.cpp"
#include <cmath>
#include <vector>
static float eff_l[64],eff_r[64],dsend[64],rsend[64];
static FxJob job(unsigned mode,float decay,float st,float fb){
 FxJob j={};j.magic=fx_magic;j.n=64;j.eff_l=eff_l;j.eff_r=eff_r;j.delay_send=dsend;j.room_send=rsend;j.effect_return=1.f;j.echo_target=6000.f;
 j.shimmer_target=st;j.shimmer_fb=fb;j.shimmer2_mode=mode;j.shimmer2_level=mode?SHIMMER2_LEVEL(mode):0.f;
 const float cap=.995f-fb*SHIMMER2_CASCADE(mode);j.room_decay=decay;j.room_decay_eff=decay<.995f-fb?decay:.995f-fb;j.room_damp=ROOM_DAMP(decay);j.process_fx=true;return j;
}
// input: sine at hz for sine_until seconds, white noise (amp noise) until noise_until; mode as function of time via schedule(t)
template<class F> static std::vector<float> run(double seconds,double hz,double sine_until,double noise_until,double noise_amp,float decay,float st,float fb,F mode_at){
 reset_fx();fx_active=true;std::vector<float> y;uint32_t g=777;unsigned blocks=(unsigned)(seconds*44100/64),t0=0;
 for(unsigned b=0;b<blocks;b++){
  const double t=b*64.0/44100;
  for(unsigned k=0;k<64;k++){g^=g<<13;g^=g>>17;g^=g<<5;const float n=((g>>8)*(1.f/8388608.f)-1.f);
   float x=0;if(t<sine_until)x+=.5f*(float)std::sin(2*M_PI*hz*(double)(t0+k)/44100.0);if(t<noise_until)x+=noise_amp*n;rsend[k]=x;dsend[k]=0;}
  FxJob j=job(mode_at(t),decay,st,fb);fx_echo_room_tile(j);for(unsigned k=0;k<64;k++)y.push_back(eff_l[k]);t0+=64;
 }
 return y;
}
static double goertzel(const std::vector<float> &y,size_t a,size_t b,double hz){double w=2*M_PI*hz/44100.0,c=2*std::cos(w),s1=0,s2=0;for(size_t i=a;i<b;i++){double s=y[i]-0*0+c*s1-s2;(void)s;s=y[i]+c*s1-s2;s2=s1;s1=s;}return (s1*s1+s2*s2-c*s1*s2)/((double)(b-a)*(b-a));}
static double db(double p){return 10*std::log10(p+1e-30);}
static double peak_hz(const std::vector<float> &y,size_t a,size_t b,double lo,double hi){double best=0,bh=lo;for(double h=lo;h<=hi;h+=.25){double p=goertzel(y,a,b,h);if(p>best){best=p;bh=h;}}return bh;}
int main(){
 const double F0=441.0;const size_t A=(size_t)(1.0*44100),B=(size_t)(3.0*44100);
 // a tone for 3 s into the room, AIR on (shimmer .5), small cascade
 auto off=run(3.5,F0,10,0,0,.5f,.5f,.004f,[](double){return 0u;});
 auto m1=run(3.5,F0,10,0,0,.5f,.5f,.004f,[](double){return 1u;});
 auto m2=run(3.5,F0,10,0,0,.5f,.5f,.004f,[](double){return 2u;});
 const double fifth=F0*1.5,down=F0*.5,oct=F0*2;
 double o_f=db(goertzel(off,A,B,fifth)),o_d=db(goertzel(off,A,B,down)),o_o=db(goertzel(off,A,B,oct)),a_f=db(goertzel(m1,A,B,fifth)),a_d=db(goertzel(m2,A,B,down)),a_o1=db(goertzel(m1,A,B,oct)),a_o2=db(goertzel(m2,A,B,oct)),x_d=db(goertzel(m1,A,B,down)),x_f=db(goertzel(m2,A,B,fifth));
 std::printf("power at 661.5 Hz (fifth): off %.1f dB, mode 1 %.1f dB (+%.1f)\npower at 220.5 Hz (octave down): off %.1f dB, mode 2 %.1f dB (+%.1f)\noctave (882 Hz) unchanged: off %.1f, mode 1 %.1f, mode 2 %.1f\nwrong bins: 220.5 Hz in mode 1 %.1f (off %.1f), 661.5 Hz in mode 2 %.1f (off %.1f)\n",o_f,a_f,a_f-o_f,o_d,a_d,a_d-o_d,o_o,a_o1,a_o2,x_d,o_d,x_f,o_f);
 CHECK(a_f-o_f>20.0);CHECK(a_d-o_d>20.0);                       // the new interval is clearly there
 CHECK(std::fabs(a_o1-o_o)<1.0&&std::fabs(a_o2-o_o)<1.0);       // the octave head is unchanged
 CHECK(x_d<o_d+6.0&&x_f<o_f+6.0);                                // and nothing grows at the other interval
 const double p1=peak_hz(m1,A,B,fifth-30,fifth+30),p2=peak_hz(m2,A,B,down-30,down+30),po=peak_hz(off,A,B,oct-30,oct+30);
 std::printf("spectral peak (the head's amplitude windows spread each line into sidebands 21.5 Hz apart): octave head %.2f Hz (x%.4f), fifth %.2f Hz (x%.4f, design 1.5000), octave down %.2f Hz (x%.4f, design 0.5000)\n",po,po/F0,p1,p1/F0,p2,p2/F0);
 CHECK(std::fabs(p1-fifth)<=8.0&&std::fabs(p2-down)<=8.0&&std::fabs(po-oct)<=12.0);   // ratio right to about 1 %; it is exact by construction (read age step of 1 or 2047 half samples per sample)
 // bounded and decaying at the extreme settings (AIR 3 = shimmer .8 / cascade .008), 60 s of loud noise then 60 s of silence
 for(unsigned mode:{0u,1u,2u}){
  auto y=run(120,F0,0,60,.9,.985f,.8f,.008f,[mode](double){return mode;});double pk=0,late=0,mid=0;for(size_t i=0;i<y.size();i++){CHECK(std::isfinite(y[i]));pk=std::fmax(pk,std::fabs(y[i]));}
  for(size_t i=(size_t)(50*44100);i<(size_t)(60*44100);i++)mid+=(double)y[i]*y[i];for(size_t i=(size_t)(110*44100);i<y.size();i++)late+=(double)y[i]*y[i];
  const double drop=10*std::log10(late/mid+1e-30);std::printf("mode %u extreme: peak %.3f, level 110-120 s vs 50-60 s: %.1f dB\n",mode,pk,drop);CHECK(pk<1.5);CHECK(drop<-40.0);
 }
 // no clicks: kind change 1 -> 2 while sounding, and on/off toggling every 50 ms; compared with the steepest step of the steady mode-1 signal
 auto steady=run(6,F0,10,0,0,.7f,.8f,.006f,[](double){return 1u;});auto sw=run(6,F0,10,0,0,.7f,.8f,.006f,[](double t){return t<3.0?1u:2u;});auto tg=run(6,F0,10,0,0,.7f,.8f,.006f,[](double t){return ((unsigned)(t/.05))&1?1u:0u;});
 auto stp=[](const std::vector<float> &y){double m=0;for(size_t i=(size_t)(1.5*44100)+1;i<y.size();i++)m=std::fmax(m,std::fabs(y[i]-y[i-1]));return m;};
 const double ss=stp(steady),ws=stp(sw),ts=stp(tg);std::printf("max step: steady mode 1 %.4f, kind change %.4f, toggling every 50 ms %.4f\n",ss,ws,ts);
 CHECK(ws<=ss*1.6);CHECK(ts<=ss*1.6);
 // mode 0 leaves no state
 reset_fx();fx_active=true;for(unsigned b=0;b<2000;b++){for(unsigned k=0;k<64;k++){rsend[k]=.4f*(float)std::sin(2*M_PI*F0*(b*64.0+k)/44100.0);dsend[k]=0;}FxJob j=job(0,.5f,.5f,.004f);fx_echo_room_tile(j);}
 CHECK(shimmer2_d==0&&shimmer2_g==0.f&&shimmer2_kind==0);
 std::printf("PASS shimmer 2 law\n");
}
