/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * 2.5 ECHO-MOTION (host): every factory Biome loads with echo_wow 0 (the byte was reserved and required 0 before), the stored range
 * is 0..100, the command clamps, and the byte survives a save/load round trip. Audio parity is in tests/run_cpu2_fx.py (section W). */
#include "dsp/dreams.h"
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
extern "C" void md_echo_wow_state(float *depth,uint32_t *phase);

int main(){
 static_assert(offsetof(md_patch,motion)+offsetof(md_motion,echo_wow)==2251,"echo_wow is the former motion.reserved byte");
 float lr[512];
 md_init();
 unsigned checked=0;
 for(int id=0;id<MD_BIOMES;id++){
  if(!md_command(MD_SCENE,0,id))continue;
  md_render(lr,1);
  if(md_pending_biome()>=0){assert(md_command(MD_SCENE_CONFIRM,0,1));md_render(lr,1);}
  assert(md_state()->motion.echo_wow==0);++checked;
 }
 assert(checked>=300);
 md_patch p=*md_state();
 for(int v=0;v<=255;v++){p.motion.echo_wow=(uint8_t)v;assert(!!md_validate(&p)==(v<=100));}
 p.motion.echo_wow=0;assert(md_load(&p));
 assert(md_command(MD_ECHO_WOW,0,-5));md_render(lr,1);assert(md_state()->motion.echo_wow==0);
 assert(md_command(MD_ECHO_WOW,0,300));md_render(lr,1);assert(md_state()->motion.echo_wow==100);
 assert(md_command(MD_ECHO_WOW,0,37));md_render(lr,1);assert(md_state()->motion.echo_wow==37);
 md_patch q=*md_state();md_init();assert(md_load(&q));md_render(lr,1);assert(md_state()->motion.echo_wow==37);
 /* Off from the start: with FX, echo and feedback running, both wow states stay exactly 0 (the echo path never enters the wow branch). */
 {md_init();assert(md_command(MD_SCENE,0,111));md_render(lr,1);if(md_pending_biome()>=0){assert(md_command(MD_SCENE_CONFIRM,0,1));md_render(lr,1);}
  md_patch o=*md_state();o.fx_level=900;o.delay_fb=600;o.motion.echo_wow=0;for(auto &e:o.ext)e.delay_send=800;assert(md_load(&o));assert(md_command(MD_PLAY,0,1));
  float d=1;uint32_t ph=1;for(int b=0;b<2000;b++){md_render(lr,256);md_echo_wow_state(&d,&ph);assert(d==0.f&&ph==0u);}
  /* on, then off again: the depth glides back and snaps to exactly 0, after which the phase stops */
  assert(md_command(MD_ECHO_WOW,0,80));for(int b=0;b<200;b++)md_render(lr,256);md_echo_wow_state(&d,&ph);assert(d>0.f&&ph!=0u);
  assert(md_command(MD_ECHO_WOW,0,0));for(int b=0;b<400;b++)md_render(lr,256);md_echo_wow_state(&d,&ph);assert(d==0.f);
  const uint32_t frozen=ph;for(int b=0;b<50;b++)md_render(lr,256);md_echo_wow_state(&d,&ph);assert(d==0.f&&ph==frozen);}
 std::printf("PASS echo wow: %u factory Biomes at 0, range 0..100 validated, command clamps, byte survives load; off keeps both states at 0, off after on snaps to 0 and stops the phase\n",checked);
 return 0;
}
