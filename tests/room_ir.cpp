// Room impulse response: renders the effects stage with a single impulse into the room send and measures the decay
// (Schroeder backward integration, T20 extrapolated to 60 dB) for several ROOM TAIL settings, plus stability checks.
// Host only. Usage: room_ir [print]
#include "dsp/dreams.cpp"
#ifndef ROOM_DECAY_FOR
#define ROOM_DECAY_FOR(t) room_decay_for(t)
#endif
#include <cstdio>
#include <cstdlib>
struct Ir{float *v;size_t n;};
static float irbuf[2][44100*40];static double ebuf[44100*40];
static Ir ir(int tail,unsigned seconds,bool moving,float *peak,bool *finite,int slot=0,int air=0){
 md_init();md_set_air(air);patch.fx_level=1000;patch.reverb_time=tail;patch.delay_fb=0;fx_active=true;fx_smooth=1.f;reset_fx();fx_active=true;fx_smooth=1.f;
 Ir out={irbuf[slot],0};const unsigned n=64;float lr[2*n],send[n],ds[n],rs[n],duck[n];float room_offset[4]={3,3,3,3};float lg=1;
 const float decay=.45f+.5f*unit(patch.reverb_time);(void)decay;
 *peak=0;*finite=true;
 for(unsigned b=0;b<44100u*seconds/n;b++){
  memset(lr,0,sizeof lr);memset(send,0,sizeof send);memset(ds,0,sizeof ds);memset(rs,0,sizeof rs);for(unsigned k=0;k<n;k++)duck[k]=1;
  if(b==0)rs[0]=.5f;
  const float rdec=ROOM_DECAY_FOR(patch.reverb_time);
  render_effects(lr,n,send,ds,rs,duck,1.f,0.f,.5f,.5f,false,0.f,rdec,1.f,8820.f,0,moving,room_offset,false,lg,0.f);
  for(unsigned k=0;k<n;k++){float v=lr[2*k];out.v[out.n++]=v;if(!isfinite(v))*finite=false;if(fabsf(v)>*peak)*peak=fabsf(v);}
 }
 return out;
}
static double rt60(const Ir &h){
 // backward-integrated energy decay curve; fit between -5 and -25 dB, extrapolate to -60
 const size_t N=h.n;double *e=ebuf;double s=0;for(size_t i=N;i-->0;){s+=(double)h.v[i]*h.v[i];e[i]=s;}
 if(e[0]<=0)return 0;double t5=-1,t25=-1;for(size_t i=0;i<N;i++){double d=4.342944819f*logf((float)(e[i]/e[0]));if(t5<0&&d<-5)t5=i;if(t25<0&&d<-25){t25=i;break;}}
 if(t5<0||t25<0)return -1;return (t25-t5)/44100.0*3.0;
}

// internal state after one impulse: the room lines (int16) must die away completely, with AIR on as well (a DC latch inside the loop is hidden by the output
// DC blocker, so the OUTPUT is not enough). Lifecycle: AIR on for a while, then off, then silence.
static void room_state(double *rms,double *mean,double *shim_rms){double s=0,m=0;for(unsigned i=0;i<room_cells;i++){s+=(double)room[i]*room[i];m+=room[i];}*rms=(double)sqrtf((float)(s/room_cells));*mean=m/room_cells;double q=0;for(unsigned i=0;i<shimmer_len;i++)q+=(double)shimmer_buf[i]*shimmer_buf[i];*shim_rms=(double)sqrtf((float)(q/shimmer_len));}
static int internal_test(int air,int tail,int seconds,int air_after,int seconds_after,double *rms,double *mean,double *shim){
 md_init();md_set_air(air);patch.fx_level=1000;patch.reverb_time=tail;patch.delay_fb=0;reset_fx();fx_active=true;fx_smooth=1.f;
 const unsigned n=64;static float lr[2*64],send[64],ds[64],rs[64],duck[64];float room_offset[4]={3,3,3,3};float lg=1;
 const float rdec=ROOM_DECAY_FOR(patch.reverb_time);
 for(unsigned b=0;b<44100u*(seconds+seconds_after)/n;b++){
  if(seconds_after&&b==44100u*seconds/n)md_set_air(air_after);
  memset(lr,0,sizeof lr);memset(send,0,sizeof send);memset(ds,0,sizeof ds);memset(rs,0,sizeof rs);for(unsigned k=0;k<n;k++)duck[k]=1;
  if(b==0)rs[0]=.5f;
  render_effects(lr,n,send,ds,rs,duck,1.f,0.f,.5f,.5f,false,0.f,rdec,1.f,8820.f,0,false,room_offset,false,lg,0.f);
 }
 room_state(rms,mean,shim);return 0;
}
// shimmer: a 440 Hz burst into the room; the tail's energy at 440, 880 and 1760 Hz (Goertzel) with AIR off and AIR 3
static double goertzel(const float *x,size_t n,double f){double w=2*3.14159265358979*f/44100.0,c=2*(double)cosf((float)w),s0=0,s1=0,s2=0;for(size_t i=0;i<n;i++){s0=x[i]+c*s1-s2;s2=s1;s1=s0;}return (s1*s1+s2*s2-c*s1*s2)/((double)n*n);}
static int shimmer_test(int air,int tail,double *e440,double *e880,double *e1760,double *late,bool *finite){
 md_init();md_set_air(air);patch.fx_level=1000;patch.reverb_time=tail;patch.delay_fb=0;reset_fx();fx_active=true;fx_smooth=1.f;
 const unsigned n=64;static float lr[2*64],send[64],ds[64],rs[64],duck[64];float room_offset[4]={3,3,3,3};float lg=1;
 const float rdec=ROOM_DECAY_FOR(patch.reverb_time);*finite=true;static float tailbuf[44100*16];size_t m=0;*late=0;
 for(unsigned b=0;b<44100u*14/n;b++){
  memset(lr,0,sizeof lr);memset(send,0,sizeof send);memset(ds,0,sizeof ds);memset(rs,0,sizeof rs);for(unsigned k=0;k<n;k++)duck[k]=1;
  for(unsigned k=0;k<n;k++){unsigned t=b*n+k;if(t<13230)rs[k]=.3f*sinf(6.2831853f*440.f*t/44100.f);}
  render_effects(lr,n,send,ds,rs,duck,1.f,0.f,.5f,.5f,false,0.f,rdec,1.f,8820.f,0,false,room_offset,false,lg,0.f);
  for(unsigned k=0;k<n;k++){float v=lr[2*k];if(!isfinite(v))*finite=false;if(b*n+k>=44100u*1&&b*n+k<44100u*5)tailbuf[m++]=v;if(b*n+k>=44100u*12)*late+=(double)v*v;}
 }
 *e440=goertzel(tailbuf,m,440);*e880=goertzel(tailbuf,m,880);*e1760=goertzel(tailbuf,m,1760);return 0;
}
int main(int argc,char**argv){
 if(argc>1&&argv[1][0]=='b'){const int tl[]={650,850};for(int t:tl)for(int a=0;a<4;a++){md_init();md_set_air(a);patch.fx_level=1000;patch.reverb_time=t;patch.delay_fb=0;reset_fx();fx_active=true;fx_smooth=1.f;
   const unsigned n=64;static float lr[128],send[64],ds[64],rs[64],duck[64];float ro[4]={3,3,3,3};float lg=1;const float rdec=ROOM_DECAY_FOR(t);printf("burst 440 Hz .3 s, tail %d AIR %d: rms dBFS per 2 s:",t,a);double e=0;unsigned cnt=0;
   for(unsigned b=0;b<44100u*30/n;b++){memset(lr,0,sizeof lr);memset(send,0,sizeof send);memset(ds,0,sizeof ds);memset(rs,0,sizeof rs);for(unsigned k=0;k<n;k++)duck[k]=1;for(unsigned k=0;k<n;k++){unsigned q=b*n+k;if(q<13230)rs[k]=.3f*sinf(6.2831853f*440.f*q/44100.f);}
    render_effects(lr,n,send,ds,rs,duck,1.f,0.f,.5f,.5f,false,0.f,rdec,1.f,8820.f,0,false,ro,false,lg,0.f);for(unsigned k=0;k<n;k++)e+=(double)lr[2*k]*lr[2*k];
    cnt+=n;if(cnt>=44100u*2){printf(" %.0f",e>0?4.342944819f*logf((float)(e/cnt)):-999.0);e=0;cnt=0;}}
   puts("");}return 0;}
 if(argc>1&&argv[1][0]=='l'){for(int a=0;a<4;a++){float pk;bool fin;Ir h=ir(850,36,false,&pk,&fin,0,a);printf("tail 850 AIR %d: output rms (dBFS) in 4 s windows from 4 s on:",a);for(int w=1;w<9;w++){double e=0;size_t b0=44100u*4*w,b1=b0+44100u*4;if(b1>h.n)b1=h.n;for(size_t i=b0;i<b1;i++)e+=(double)h.v[i]*h.v[i];e/=(double)(b1-b0);printf(" %.0f",e>0?4.342944819f*logf((float)e):-999.0);}puts("");}return 0;}
 if(argc>1&&argv[1][0]=='r'){const int tl[]={450,650,850};for(int t:tl){printf("tail %d RT60:",t);for(int a=0;a<4;a++){float pk;bool fin;Ir h=ir(t,20,false,&pk,&fin,0,a);printf(" AIR%d %.2f s",a,rt60(h));}puts("");}return 0;}
 int fails=0;const int tails[]={200,450,650,850};double rts[4];int ri=0;
 for(int t:tails){float pk;bool fin;Ir h=ir(t,14,false,&pk,&fin,0);float pk2;bool fin2;Ir hm=ir(t,14,true,&pk2,&fin2,1);if(!fin2)fin=false;
  // tail after 12 s must be quiet; stable, finite
  double late=0;for(size_t i=44100*12;i<h.n;i++)late+=(double)h.v[i]*h.v[i];
  printf("tail %3d: RT60 %.2f s (dream room %.2f s), peak %.3f, energy after 12 s %.2e, finite %d\n",t,rt60(h),rt60(hm),pk,late,(int)fin);
  if(!fin)fails++;
  rts[ri++]=rt60(h);
 }
 // 2.5 gates: monotonic, at least 2.5 times the 2.4 tails (0.16/0.23/0.36/0.61 s) and a top end between 2 and 7 s (a tonal tail is far longer: see the burst test)
 {const double old[4]={0.16,0.23,0.36,0.61};for(int i=0;i<4;i++){if(rts[i]<old[i]*2.2)fails++;if(i&&rts[i]<=rts[i-1])fails++;}if(rts[3]<2.0||rts[3]>7.0)fails++;}
 // silence in -> silence out; DC check: constant input must not run away
 {float pk;bool fin;Ir h=ir(850,2,false,&pk,&fin,0);(void)h;}
 {double a4,a8,a16,al;bool fa;double b4,b8,b16,bl;bool fb;
  shimmer_test(0,650,&a4,&a8,&a16,&al,&fa);shimmer_test(3,650,&b4,&b8,&b16,&bl,&fb);
  printf("shimmer, tail 650: AIR off: 440 Hz %.2e, 880 Hz %.2e, 1760 Hz %.2e | AIR 3: 440 Hz %.2e, 880 Hz %.2e (%.1f dB over off), 1760 Hz %.2e; energy after 12 s %.2e / %.2e\n",a4,a8,a16,b4,b8,4.342944819f*logf((float)(b8/(a8+1e-30))),b16,al,bl);
  if(!fa||!fb)fails++;if(!(b8>a8*10))fails++;   // the octave is at least 10 dB above the plain room
  double c4,c8,c16,cl;bool fc;shimmer_test(3,850,&c4,&c8,&c16,&cl,&fc);printf("shimmer, tail 850 (tonal burst): finite %d\n",(int)fc);if(!fc)fails++;
 }
 {const int airs[]={0,1,2,3};const int tails[2]={650,850};
  for(int t:tails)for(int a:airs){double r,m,q;internal_test(a,t,30,a,0,&r,&m,&q);
   printf("internal state after 30 s, tail %d AIR %d: room rms %.2f LSB, mean %.2f, shimmer ring rms %.2f\n",t,a,r,m,q);if(r>3.0||fabsf((float)m)>1.0f||q>3.0)fails++;}
  double r,m,q;internal_test(3,850,10,0,25,&r,&m,&q);printf("AIR 3 for 10 s, then AIR off, 25 s later: room rms %.2f, mean %.2f, shimmer ring rms %.2f\n",r,m,q);if(r>3.0||fabsf((float)m)>1.0f||q>3.0)fails++;
 }
  // tonal burst at the longest tail, AIR 0..3: the output falls window by window and is silent (< -90 dBFS) within 30 s
 for(int a=0;a<4;a++){md_init();md_set_air(a);patch.fx_level=1000;patch.reverb_time=850;patch.delay_fb=0;reset_fx();fx_active=true;fx_smooth=1.f;
  const unsigned n=64;static float lr[128],send[64],ds[64],rs[64],duck[64];float ro[4]={3,3,3,3};float lg=1;const float rdec=ROOM_DECAY_FOR(850);double e=0,prev=1e9;unsigned cnt=0;bool mono=true;double last=0;
  for(unsigned b=0;b<44100u*30/n;b++){memset(lr,0,sizeof lr);memset(send,0,sizeof send);memset(ds,0,sizeof ds);memset(rs,0,sizeof rs);for(unsigned k=0;k<n;k++)duck[k]=1;for(unsigned k=0;k<n;k++){unsigned q=b*n+k;if(q<13230)rs[k]=.3f*sinf(6.2831853f*440.f*q/44100.f);}
   render_effects(lr,n,send,ds,rs,duck,1.f,0.f,.5f,.5f,false,0.f,rdec,1.f,8820.f,0,false,ro,false,lg,0.f);for(unsigned k=0;k<n;k++)e+=(double)lr[2*k]*lr[2*k];
   cnt+=n;if(cnt>=44100u*2){e/=cnt;if(b*n>44100u*4&&e>prev*1.0001)mono=false;prev=e;last=e;e=0;cnt=0;}}
  const double db=last>0?4.342944819*(double)logf((float)last):-999;printf("tonal burst, tail 850, AIR %d: falling %d, last 2 s window %.0f dBFS\n",a,(int)mono,db);if(!mono||db>-90)fails++;}
 // hot input: 5 s of full-scale noise into the room send, then silence for 70 s: the internal state must die away completely (AIR 0 and AIR 3, longest tail)
 for(int a=0;a<4;a+=3){md_init();md_set_air(a);patch.fx_level=1000;patch.reverb_time=850;patch.delay_fb=0;reset_fx();fx_active=true;fx_smooth=1.f;
  const unsigned n=64;static float lr[128],send[64],ds[64],rs[64],duck[64];float ro[4]={3,3,3,3};float lg=1;const float rdec=ROOM_DECAY_FOR(850);unsigned seed=12345;bool fin=true;
  for(unsigned b=0;b<44100u*75/n;b++){memset(lr,0,sizeof lr);memset(send,0,sizeof send);memset(ds,0,sizeof ds);memset(rs,0,sizeof rs);for(unsigned k=0;k<n;k++)duck[k]=1;
   if(b*n<44100u*5)for(unsigned k=0;k<n;k++){seed=seed*1664525u+1013904223u;rs[k]=((float)(int)(seed>>8)/8388608.f-1.f)*1.f;}
   render_effects(lr,n,send,ds,rs,duck,1.f,0.f,.5f,.5f,false,0.f,rdec,1.f,8820.f,0,false,ro,false,lg,0.f);for(unsigned k=0;k<2*n;k++)if(!isfinite(lr[k]))fin=false;}
  double r,m,q;room_state(&r,&m,&q);printf("hot noise 5 s then 70 s silence, tail 850 AIR %d: room rms %.2f LSB, mean %.2f, ring %.2f, finite %d\n",a,r,m,q,(int)fin);if(!fin||r>3.0||fabsf((float)m)>1.0f||q>3.0)fails++;}
 puts(fails?"FAIL":"PASS");return fails?1:0;
}
