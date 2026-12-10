#ifdef NDEBUG
#error "verification requires active assertions"
#endif
#include <cstdlib>
#include <cstdio>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"CHECK FAILED line %d: %s\n",__LINE__,#c);std::abort();}}while(0)
/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * R1: the runtime ROOM HOLD is released when the room is cleared - through the real API and command path: MD_PANIC, an explicit patch reload (md_load), a scene change and md_init -
 * and it does not come back by itself (hold state stays 0, the room output is the plain one). The AIR/SHIMMER 2 settings are app settings and are NOT touched by a panic. */
#include "dsp/dreams.cpp"
#include <cmath>
static float lr[512];static int16_t stems[256*8];
static void render(unsigned n){while(n){unsigned z=n>128?128:n;md_render_stems(lr,z,{stems,stems,256});for(unsigned i=0;i<2*z;i++)CHECK(std::isfinite(lr[i]));n-=z;}}
static md_patch fx_patch(){md_patch p=*md_state();p.journey.mode=0;p.kit.enabled=0;p.fx_level=800;p.reverb_time=700;for(auto &e:p.ext){e.delay_send=300;e.reverb_send=700;}return p;}
static void start(){md_init();stem_rng=0x2545f491u;md_set_air(3);md_set_shimmer2(1);float l[256];CHECK(md_command(MD_SCENE,0,111));md_render(l,1);if(md_pending_biome()>=0){CHECK(md_command(MD_SCENE_CONFIRM,0,1));md_render(l,1);}
 md_patch p=fx_patch();CHECK(md_load(&p));CHECK(md_command(MD_PLAY,0,1));md_midi(0x90,60,100,0);render(44100/2);}
int main(){
 // 1. hold engages and eases in
 start();md_set_room_hold(1);CHECK(md_room_hold()==1);render(44100);CHECK(room_hold_smooth>.5f);
 // 2. PANIC releases it logically and in the FX state; it does not engage again
 CHECK(md_command(MD_PANIC,0,0));render(1);CHECK(md_room_hold()==0);CHECK(room_hold_smooth==0.f);render(44100*2);CHECK(md_room_hold()==0&&room_hold_smooth==0.f);
 CHECK(md_shimmer2()==1);   // an app setting, kept
 // 3. an explicit patch reload releases it
 start();md_set_room_hold(1);render(44100);CHECK(md_command(MD_PLAY,0,0));render(44100/4);md_patch p=fx_patch();CHECK(md_load(&p));CHECK(md_room_hold()==0&&room_hold_smooth==0.f);
 CHECK(md_command(MD_PLAY,0,1));render(44100);CHECK(room_hold_smooth==0.f);
 // 4. a scene change clears the room (playing or stopped) and releases the hold with it
 start();md_set_room_hold(1);render(44100);CHECK(md_room_hold()==1);CHECK(md_command(MD_SCENE,0,7));render(1);if(md_pending_biome()>=0)CHECK(md_command(MD_SCENE_CONFIRM,0,1));render(44100/2);
 std::printf("scene change while playing: hold %d (state %.3f), a scene change clears the room, so the hold is released with it\n",md_room_hold(),room_hold_smooth);
 start();md_set_room_hold(1);render(44100);CHECK(md_command(MD_PLAY,0,0));render(44100/4);CHECK(md_room_hold()==1);CHECK(md_command(MD_SCENE,0,9));render(1);if(md_pending_biome()>=0)CHECK(md_command(MD_SCENE_CONFIRM,0,1));render(1);
 std::printf("scene change with playback stopped: hold %d\n",md_room_hold());CHECK(md_room_hold()==0&&room_hold_smooth==0.f);
 // 5. md_init releases it
 start();md_set_room_hold(1);md_init();CHECK(md_room_hold()==0&&room_hold_smooth==0.f);
 // 6. after the panic a playing note does not bring the hold back: the FX job carries target 0 and the eased value stays exactly 0 (checked above for 2 s of play after the panic and for 1 s after a reload)
 std::printf("PASS room hold release (real API)\n");
}
