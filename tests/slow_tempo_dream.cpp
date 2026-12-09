// 2.5: a dream (Murmur Arenae, code 37, 16 sections) at every TEMPO RANGE: do the sections follow the clock, does it end on time,
// does it keep making notes, is the sound finite? Host render, 30 minutes of audio per case. Exit 1 on a failed check.
#include "dsp/dreams.cpp"
#include <cstdio>
#include <cstdlib>
int main(){
 int fails=0;const int shifts[]={0,3,4,5};
 for(int s:shifts){
  md_init();md_set_tempo_shift(s);md_command(MD_ITINERA_START,8,36*37+32);   // settings 32 = 16 sections, VARIED
  static float lr[256];unsigned frames=0,notes0=0;unsigned last_section=0,changes=0;bool ended=false;double energy=0;unsigned nonfinite=0;
  md_itinera_view v;
  while(frames<44100u*60*32){
   md_render(lr,128);frames+=128;
   for(int i=0;i<256;i++){if(!isfinite(lr[i]))nonfinite++;energy+=lr[i]*lr[i];}
   md_itinera_read(&v);
   if(v.active&&v.section!=last_section){last_section=v.section;changes++;}
   if(!v.active&&frames>44100u*10){ended=true;break;}
  }
  const md_stats *st=md_status();unsigned ev=0;for(int j=0;j<6;j++)ev+=st->events[j];
  printf("range %d (%.2f BPM): %u section changes, ended %d after %.1f min, %u note events, nonfinite %u, rms %.4f\n",s,md_tempo_hundredths()/100.0,changes,(int)ended,frames/44100.0/60,ev,nonfinite,(double)sqrtf((float)(energy/(frames*2.0))));
  if(!ended||nonfinite||changes<14||ev<20)fails++;
 }
 puts(fails?"FAIL":"PASS slow-tempo dreams");return fails?1:0;
}
