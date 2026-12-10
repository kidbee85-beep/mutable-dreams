/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * Actual DSP evidence for separate effect sends; host timing is not FM-1 timing. */
#ifdef NDEBUG
#error "Space LFO verification requires checks"
#endif
#ifdef MD_REFERENCE_SOURCE
#include MD_REFERENCE_SOURCE
#else
#include "dsp/dreams.cpp"
#endif
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <algorithm>
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static float lr[128];static int16_t stems[64*8];
static void render(unsigned n=64){
 md_render_stems(lr,n,{stems,nullptr,n});
 for(unsigned k=0;k<n*2;k++)CHECK(std::isfinite(lr[k])&&fabsf(lr[k])<1);
 CHECK(!md_status()->nonfinite&&!md_status()->dropped_commands);
}
static void put(const void*p,size_t n){CHECK(std::fwrite(p,1,n,stdout)==n);}
static md_patch setup(unsigned a=0,unsigned b=0,unsigned da=0,unsigned db=0,unsigned wave=0){
 md_init();md_set_air(0);md_set_chorus(0);md_set_width(0);md_set_vintage(0);
 md_patch p=*md_state();p.kit.enabled=0;p.journey.mode=0;p.drift.mode=0;
 for(auto &l:p.links)l.depth=0;
 p.biome_id=-1;p.seed=0x9ab73f11u;p.quality=1;p.freeze=0;p.feedback=0;p.fx_level=600;p.delay_ms=80;p.delay_fb=300;p.reverb_time=600;
 p.macro[0]=500;p.macro[1]=0;p.macro[2]=500;p.macro[3]=0;p.grain_noise=0;p.duck_amount=0;
 for(unsigned i=0;i<6;i++){
  auto&t=p.track[i];t.model=MD_MELLOW;t.mute=i!=0;t.level=420;t.send=0;t.attack=0;t.decay=800;t.note=60;t.filter=1;t.cutoff=750;t.breathe=0;
  p.tone_preset[i]=-1;p.sequence[i].enabled=0;
  auto&e=p.ext[i];e.delay_send=700;e.reverb_send=600;e.warps=e.marbles=e.tides=0;e.tides_rate=500;
  p.motion.target[i]=p.motion.target2[i]=p.motion.wave[i]=p.motion.wave2[i]=0;p.motion.depth2[i]=0;p.motion.rate2[i]=500;
 }
 p.motion.target[0]=a;p.motion.target2[0]=b;p.ext[0].tides=da;p.motion.depth2[0]=db;p.motion.wave[0]=p.motion.wave2[0]=wave;
 CHECK(md_validate(&p));CHECK(md_load(&p));
 auto&v=voices[0];v.active=1;v.trigger=0;v.env=1;v.amp=.5f;v.fade=1;v.attacking=0;v.note=v.target_note=60;v.velocity=1;v.lpg=1;v.tide_phase=.173f;v.tide2_phase=.613f;
 return *md_project_state();
}
struct Result{float delay,room;std::vector<float> audio;};
static Result sample(unsigned a,unsigned b,unsigned da,unsigned db,unsigned wave=0){
 const auto saved=setup(a,b,da,db,wave);Result r;
 for(unsigned q=0;q<128;q++){render();r.audio.insert(r.audio.end(),lr,lr+128);}
 r.delay=voices[0].delay_send_smooth;r.room=voices[0].reverb_send_smooth;
 CHECK(!std::memcmp(md_project_state(),&saved,sizeof saved));CHECK(r.delay>=0&&r.delay<=.70001f&&r.room>=0&&r.room<=.60001f);
 return r;
}
static void legacy(){
 for(unsigned id=0;id<MD_BIOMES;id++){
  md_init();CHECK(md_command(MD_SCENE,0,id));render(1);
  if(md_pending_biome()>=0){CHECK(md_command(MD_SCENE_CONFIRM,0,1));render(1);}
  CHECK(md_state()->biome_id==(int)id);put(md_state(),sizeof(md_patch));
  CHECK(md_command(MD_PLAY,0,1));
  for(unsigned q=0;q<128;q++){render();put(lr,sizeof lr);put(stems,sizeof stems);}
 }
 for(unsigned target=0;target<9;target++)for(unsigned wave=0;wave<4;wave++)for(unsigned which=0;which<2;which++){
  setup(which?0:target,which?target:0,which?0:800,which?800:0,wave);
  for(unsigned q=0;q<128;q++){render();put(lr,sizeof lr);put(stems,sizeof stems);}
 }
 std::fprintf(stderr,"PASS legacy trace:312 complete patch loads+8192 frames each;72 existing target/curve/LFO cases; stereo+all8 USB stems\n");
}
#ifndef MD_SPACE_LFO_LEGACY_ONLY
static void routes(){
 static_assert(sizeof(md_patch)==2604,"Patch layout unchanged");
 static_assert(offsetof(md_patch,motion)+offsetof(md_motion,target)==2238,"Editor route A byte offset");
 static_assert(offsetof(md_patch,motion)+offsetof(md_motion,target2)==2252,"Editor route B byte offset");
 CHECK(MD_LFO_TARGET_DELAY_SEND==9&&MD_LFO_TARGET_REVERB_SEND==10&&MD_LFO_TARGET_COUNT==11);
 CHECK(!std::strcmp(md_lfo_target_name(9),"DELAY SEND")&&!std::strcmp(md_lfo_target_name(10),"REVERB SEND"));
 const auto neutral=sample(0,0,0,0);
 for(unsigned wave=0;wave<4;wave++)for(unsigned which=0;which<2;which++){
  for(unsigned target:{9u,10u}){
   auto zero=sample(which?0:target,which?target:0,0,0,wave);CHECK(zero.audio==neutral.audio);
   for(unsigned depth:{300u,1000u}){
    auto r=sample(which?0:target,which?target:0,which?0:depth,which?depth:0,wave);
    if(target==9){CHECK(r.delay<neutral.delay);CHECK(r.room==neutral.room);}
    else{CHECK(r.delay==neutral.delay);CHECK(r.room<neutral.room);}
    CHECK(r.audio!=neutral.audio);
   }
  }
  auto both=sample(9,10,700,800,wave),delay=sample(9,0,700,0,wave),room=sample(0,10,0,800,wave);
  CHECK(both.delay==delay.delay&&both.room==room.room);
  auto joint=sample(4,4,700,800,wave),same=sample(9,9,700,800,wave);
  CHECK(same.delay==joint.delay&&same.room==neutral.room);
 }
 auto saved=setup(9,10,700,800);CHECK(md_import(&saved,sizeof saved));CHECK(!std::memcmp(md_project_state(),&saved,sizeof saved));
 auto invalid=saved;invalid.motion.target[0]=11;CHECK(!md_validate(&invalid));invalid=saved;invalid.motion.target2[0]=255;CHECK(!md_validate(&invalid));
 setup(9,10,1000,1000);patch.ext[0].delay_send=patch.ext[0].reverb_send=0;for(unsigned q=0;q<32;q++)render();CHECK(voices[0].delay_send_smooth==0&&voices[0].reverb_send_smooth==0);
 std::fprintf(stderr,"PASS separate sends: both LFOs/all4 curves/zero+two active depths, no cross-send leakage/boost, dual routes, no-base-send silence, persistent patch unchanged, import/validation\n");
}
static void newtrace(){
 for(unsigned a:{4u,9u,10u})for(unsigned b:{4u,9u,10u}){
  setup(a,b,700,800);
  // Mix and source jobs coexist with the new control-rate sends.
  patch.track[1].model=MD_SATIN;patch.track[1].mute=0;reset_voice(1);voices[1].active=1;voices[1].env=1;voices[1].amp=.3f;voices[1].fade=1;voices[1].attacking=0;
  patch.track[2].model=MD_SPECTRAL;patch.track[2].mute=0;reset_voice(2);voices[2].active=1;voices[2].env=1;voices[2].amp=.3f;voices[2].fade=1;voices[2].attacking=0;
  for(unsigned q=0;q<192;q++){render();put(lr,sizeof lr);put(stems,sizeof stems);for(unsigned i=0;i<3;i++){const float x[]={voices[i].delay_send_smooth,voices[i].reverb_send_smooth,voices[i].amp,voices[i].tide_phase,voices[i].tide2_phase};put(x,sizeof x);}}
 }
 std::fprintf(stderr,"PASS new-route trace:9 dual combinations with Satin/Spectral neighbors, stereo+all8stems+send/phase/envelope state\n");
}
#endif
int main(int argc,char**argv){
 if(argc==2&&!std::strcmp(argv[1],"legacy")){legacy();return 0;}
#ifndef MD_SPACE_LFO_LEGACY_ONLY
 if(argc==2&&!std::strcmp(argv[1],"newtrace")){newtrace();return 0;}
 routes();std::printf("PASS %u checks, DSP memory %u bytes\n",checks,md_memory_bytes());return 0;
#else
 return 2;
#endif
}
