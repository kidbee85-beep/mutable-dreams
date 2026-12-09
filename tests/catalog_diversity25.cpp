// Read-only audit of factory patches after the real generator and loader.
#include "dsp/dreams.h"
#include <cassert>
#include <cstdio>
int main(){
 float audio[256];
 for(int id=0;id<MD_BIOMES;id++){
  md_init();assert(md_command(MD_SCENE,0,id));md_render(audio,128);
  const md_patch &p=*md_state();assert(p.biome_id==id);assert(md_validate(&p));
  std::printf("{\"id\":%d,\"tempo\":%d,\"room_time\":%d,\"fx_level\":%d,\"grain_space\":%d,\"kit_enabled\":%u,\"kit_gates\":%u,\"tracks\":[",id,p.tempo,p.reverb_time,p.fx_level,p.macro[3],p.kit.enabled,
   (unsigned)(__builtin_popcount(p.kit.gates[0])+__builtin_popcount(p.kit.gates[1])+__builtin_popcount(p.kit.gates[2])+__builtin_popcount(p.kit.gates[3])+__builtin_popcount(p.kit.gates[4])+__builtin_popcount(p.kit.gates[5])+__builtin_popcount(p.kit.gates[6])+__builtin_popcount(p.kit.gates[7])));
  for(int t=0;t<6;t++){
   const auto &v=p.track[t];const auto &s=p.sequence[t];unsigned count=0;
   for(unsigned k=0;k<s.length&&k<MD_STEPS;k++)if(s.steps[k].note&&s.steps[k].velocity&&md_step_chance(&s.steps[k]))count++;
   std::printf("%s{\"tone_id\":%d,\"model\":%d,\"mute\":%d,\"level\":%d,\"hits\":%d,\"length\":%d,\"speed\":%d,\"sequence\":%u,\"programmed_steps\":%u,\"room_send\":%d}",t?",":"",p.tone_preset[t],v.model,v.mute,v.level,v.hits,v.length,v.speed,s.enabled,count,p.ext[t].reverb_send);
  }
  std::puts("]}");
 }
}
