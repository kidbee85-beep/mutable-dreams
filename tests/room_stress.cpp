// 2.5: the longer room and the shimmer under the real engine. Every Biome plays 80 s with CHORUS, VINTAGE 2 and WIDTH 3, the longest ROOM TAIL (850) and the highest
// FX return (1000) forced, once with AIR 0 and once with AIR 3. Checks: nothing non-finite, the output never far beyond full scale (the forced worst case, tail 850 and return 1000 in every Biome, can pass 1.0 in a few Biomes through WIDTH 3 and CHORUS: the output knee of the level patch is to catch that; the gate here is 1.5 and the value is printed), and the room's int16 lines hold
// no DC and no runaway with the shimmer on (checked every 5 s: the room rms stays below 12000 LSB, a latch sits near 31000; the output DC blocker hides it). Host only.
// Usage: room_stress [first last]
#include "dsp/dreams.cpp"
#include <cstdio>
#include <cstdlib>
static double room_rms(){double s=0;for(unsigned i=0;i<room_cells;i++)s+=(double)room[i]*room[i];return sqrtf((float)(s/room_cells));}
static void run(int id,int air,bool *finite,float *peak,double *rms,double *mean,double *ring,double *rmsmax=0){
 md_init();md_set_air(air);md_set_chorus(1);md_set_vintage(2);md_set_width(3);md_command(MD_SCENE,0,id);md_command(MD_PLAY,0,1);
 static float lr[256];*finite=true;*peak=0;
 bool forced=false;double mx=0,mean_max=0;unsigned next=44100u*5;
 for(unsigned f=0;f<44100u*80;f+=128){
  if(f>=next){next+=44100u*5;const double r=room_rms();if(r>mx)mx=r;double mm=0;for(unsigned i=0;i<room_cells;i++)mm+=room[i];mm=fabsf((float)(mm/room_cells));if(mm>mean_max)mean_max=mm;}
  if(!forced&&f>=44100u/2){forced=true;}
  if(forced){patch.reverb_time=850;patch.fx_level=1000;}   // the longest tail and the highest return, whatever the Biome set (kept every block: a Journey Biome loads its sections)
  md_render(lr,128);
  for(int i=0;i<256;i++){if(!isfinite(lr[i]))*finite=false;const float a=fabsf(lr[i]);if(a>*peak)*peak=a;}
 }
 double s=0,m=0;for(unsigned i=0;i<room_cells;i++){s+=(double)room[i]*room[i];m+=room[i];}*rms=sqrtf((float)(s/room_cells));*mean=m/room_cells;
 double q=0;for(unsigned i=0;i<shimmer_len;i++)q+=(double)shimmer_buf[i]*shimmer_buf[i];*ring=sqrtf((float)(q/shimmer_len));
 if(rmsmax)*rmsmax=mx;if(mean_max>*mean)*mean=mean_max;
}
int main(int argc,char**argv){
 const int first=argc>2?atoi(argv[1]):0,last=argc>2?atoi(argv[2]):MD_BIOMES-1;int fails=0;double worst_ratio=0,worst_mean=0;float worst_peak=0;int worst_id=-1;
 for(int id=first;id<=last&&id<MD_BIOMES;id++){
  bool f0,f3;float p0,p3;double r0,m0,q0,r3,m3,q3,rmax0=0,rmax3=0;run(id,0,&f0,&p0,&r0,&m0,&q0,&rmax0);run(id,3,&f3,&p3,&r3,&m3,&q3,&rmax3);
  const double ratio=rmax3/(rmax0+150.0);   /* information: the shimmer adds an octave copy, so the room holds more energy; a latch would sit near 31000 LSB */if(ratio>worst_ratio){worst_ratio=ratio;worst_id=id;}if(fabsf((float)m3)>worst_mean)worst_mean=fabsf((float)m3);if(p3>worst_peak)worst_peak=p3;
  if(!f0||!f3||p3>1.5f||rmax3>12000.0||fabsf((float)m3)>25.0){fails++;printf("Biome %d %s: finite %d/%d peak %.3f (AIR 0: %.3f) room rms %.0f (AIR 0: %.0f) mean %.1f ring %.0f\n",id,md_biome_name(id),(int)f0,(int)f3,p3,p0,r3,r0,m3,q3);}
 }
 printf("Biomes %d..%d: largest room energy with AIR 3 against AIR 0 (+150 LSB) %.2f (Biome %d), worst |mean| %.2f LSB, worst peak %.3f, failures %d\n",first,last,worst_ratio,worst_id,worst_mean,worst_peak,fails);
 puts(fails?"FAIL":"PASS the room stays finite and bounded with AIR 3 and the longest tail in every Biome");return fails?1:0;
}
