/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * Host-only 2.5 K2 regression: every path that changes or ends a voice's model, with Cedar, Bowed and Aero (cedar_state.rng) tracks.
 * Same file on the frozen K1 baseline (global cedar_line) and on the K2 variant (line inside the engine union): stdout streams must be identical.
 * No device, no ports, no target build. */
#ifdef NDEBUG
#error "needs assertions"
#endif
#define MD_ENGINE_STATE_NO_MAIN
#include "engine_union_probe.cpp"
static unsigned scenarios;
static unsigned blockno;
static void rb(unsigned n){for(unsigned i=0;i<n;i++)render(blockno++);}
static void cmd(int c,int t,int v){assert(md_command(c,t,v));}
static void fill(md_patch &p,unsigned model,unsigned quality){
 p=*md_state();p.seed=0xabcdef01u;p.quality=quality;p.journey.mode=0;p.kit.enabled=0;p.fx_level=0;p.macro[1]=p.macro[3]=0;
 for(unsigned i=0;i<6;i++){auto &t=p.track[i];t.model=model;t.mute=0;t.level=400+i*30;t.note=48+i;t.attack=70;t.decay=830+i;t.filter=i%4;t.cutoff=730;t.resonance=410;t.send=0;
  t.tone=300+i*90;t.harm=250+i*80;t.shape=200+i*100;p.ext[i].delay_send=p.ext[i].reverb_send=0;p.ext[i].warps=110;}
}
enum {E_TO_CEDAR,E_TO_BOWED,E_TO_AERO,E_TO_FM,E_PRESET_CEDAR,E_PRESET_BOWED,E_PRESET_AERO,E_PRESET_FM,E_PRESET_RINGS,E_PANIC,E_RETURN,E_CC120,E_PROGRAM,E_LOAD_OTHER,E_KIT,E_QUALITY,E_ECO,E_SOFT,E_TONE_EDIT,E_NOTE_OFF_THEN_MODEL,E_COUNT};
int main(){
 const int cedar_tone=380,bowed_tone=420,aero_tone=428,fm_tone=48,rings_tone=80;
 for(unsigned quality=0;quality<2;quality++)for(unsigned before:{(unsigned)MD_CEDAR,(unsigned)MD_BOWED,(unsigned)MD_AERO})for(unsigned ev=0;ev<E_COUNT;ev++){
  md_init();pos=509;stem_rng=0x2545f491u;blockno=0;
  md_patch p;fill(p,before,quality);if(ev==E_SOFT)p.tempo=220;assert(md_load(&p));
  for(unsigned i=0;i<6;i++)assert(md_command(MD_TRIGGER,i,48+i));
  rb(14);
  switch(ev){
  case E_TO_CEDAR:for(unsigned i=0;i<6;i++)cmd(MD_MODEL,i,MD_CEDAR);break;
  case E_TO_BOWED:for(unsigned i=0;i<6;i++)cmd(MD_MODEL,i,MD_BOWED);break;
  case E_TO_AERO:for(unsigned i=0;i<6;i++)cmd(MD_MODEL,i,MD_AERO);break;
  case E_TO_FM:for(unsigned i=0;i<6;i++)cmd(MD_MODEL,i,MD_FM);break;
  case E_PRESET_CEDAR:for(unsigned i=0;i<6;i++)cmd(MD_TONE_PRESET,i,cedar_tone+i%3);break;
  case E_PRESET_BOWED:for(unsigned i=0;i<6;i++)cmd(MD_TONE_PRESET,i,bowed_tone+i%2);break;
  case E_PRESET_AERO:for(unsigned i=0;i<6;i++)cmd(MD_TONE_PRESET,i,aero_tone+i%3);break;
  case E_PRESET_FM:for(unsigned i=0;i<6;i++)cmd(MD_TONE_PRESET,i,fm_tone+i%3);break;
  case E_PRESET_RINGS:for(unsigned i=0;i<6;i++)cmd(MD_TONE_PRESET,i,rings_tone+i%3);break;
  case E_PANIC:cmd(MD_PANIC,0,0);break;
  case E_RETURN:for(unsigned i=0;i<6;i+=2)cmd(MD_MODEL,i,MD_RINGS);rb(2);cmd(MD_RETURN,0,0);break;
  case E_CC120:for(unsigned i=0;i<6;i++)md_midi(0xB0|i,120,0,0);break;
  case E_PROGRAM:for(unsigned i=0;i<6;i++)md_midi(0xC0|i,(unsigned)(fm_tone+i)&127u,0,0);break;
  case E_LOAD_OTHER:{md_patch q;fill(q,MD_FM,quality);cmd(MD_PLAY,0,0);rb(1);assert(md_load(&q));break;}
  case E_KIT:cmd(MD_KIT_MODE,0,1);break;
  case E_QUALITY:cmd(MD_QUALITY,0,quality?0:1);break;
  case E_ECO:runtime_eco=true;eco_settle();rb(3);runtime_eco=false;eco_settle();break;
  case E_SOFT:{
   md_set_biome_change(2);cmd(MD_PLAY,0,1);rb(2);cmd(MD_SCENE,0,64+(int)ev);rb(1);
   if(md_pending_biome()>=0){cmd(MD_SCENE_CONFIRM,0,1);rb(1);}
   assert(md_biome_arriving()==64+(int)ev);
   // Twenty tiny fragments never reached the old probe's first bar boundary.
   // Drive the real transport until every staged handover has actually reset its voices.
   for(unsigned guard=0;guard<16384&&md_biome_arriving()>=0;guard++)rb(1);
   assert(md_biome_arriving()<0&&md_state()->biome_id==64+(int)ev);md_set_biome_change(0);break;
  }
  case E_TONE_EDIT:for(unsigned i=0;i<6;i++){cmd(MD_TONE,i,123+i*50);cmd(MD_DECAY,i,500);}break;
  case E_NOTE_OFF_THEN_MODEL:for(unsigned i=0;i<6;i++)md_midi(0x80|i,48+i,0,0);rb(3);for(unsigned i=0;i<6;i++)cmd(MD_MODEL,i,(before==MD_CEDAR?MD_BOWED:MD_CEDAR));break;
  }
  rb(3);
  for(unsigned i=0;i<6;i++){
   const auto &q=*md_state();
   if(ev==E_TO_CEDAR)assert(q.track[i].model==MD_CEDAR);
   if(ev==E_TO_BOWED)assert(q.track[i].model==MD_BOWED);
   if(ev==E_TO_AERO)assert(q.track[i].model==MD_AERO);
   if(ev==E_TO_FM||ev==E_LOAD_OTHER)assert(q.track[i].model==MD_FM);
   if(ev==E_PRESET_CEDAR)assert(q.tone_preset[i]==cedar_tone+(int)i%3&&q.track[i].model==MD_CEDAR);
   if(ev==E_PRESET_BOWED)assert(q.tone_preset[i]==bowed_tone+(int)i%2&&q.track[i].model==MD_BOWED);
   if(ev==E_PRESET_AERO)assert(q.tone_preset[i]==aero_tone+(int)i%3&&q.track[i].model==MD_AERO);
   if(ev==E_PRESET_FM)assert(q.tone_preset[i]==fm_tone+(int)i%3&&q.track[i].model==MD_FM);
   if(ev==E_PRESET_RINGS)assert(q.tone_preset[i]==rings_tone+(int)i%3&&q.track[i].model==MD_RINGS);
   if(ev==E_PROGRAM)assert(q.tone_preset[i]==fm_tone+(int)i&&q.track[i].model==MD_FM);
   if(ev==E_PANIC||ev==E_CC120)assert(!voices[i].active);
   if(ev==E_RETURN)assert(q.track[i].model==(int)before); // RETURN restores the md_load snapshot; ordinary model edits do not replace previous.
   if(ev==E_TONE_EDIT)assert(q.track[i].tone==123+(int)i*50&&q.track[i].decay==500);
   if(ev==E_NOTE_OFF_THEN_MODEL)assert(q.track[i].model==(before==MD_CEDAR?MD_BOWED:MD_CEDAR));
  }
  if(ev==E_KIT)assert(md_state()->kit.enabled);
  if(ev==E_QUALITY)assert(md_state()->quality==(quality?0:1));
  if(ev==E_ECO)assert(!runtime_eco);
  for(unsigned i=0;i<6;i++)cmd(MD_TRIGGER,i,60+i);
  rb(20);scenarios++;
 }
 std::fprintf(stderr,"PASS %u Cedar/Bowed/Aero path scenarios (model/preset/panic/return/CC120/program/load/kit/quality/forced-ECO/soft handover/tone edit/note-off then model)\n",scenarios);
 std::fprintf(stderr,"MEM %u\n",md_memory_bytes());
}
