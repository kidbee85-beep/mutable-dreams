/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * Four bounded sample voices, no allocation or streaming in the audio callback.
 * Kit replaces slots 4-6 at runtime; their saved synth settings stay intact. */
/* 2.5: kit samples are 12-bit PCM (-2048..2047) packed losslessly in blocks of 32 samples (tools/kit_pcm_pack.py): each block holds its first sample
 * raw and the 31 deltas at the block's own width, so the decoded values are exactly the 2.4 samples (flash: 120000 -> 70356 bytes). A voice only ever moves forward
 * from sample 0: it keeps the decoded block it plays in (32 values) and the position of the block after it, decodes each block once and skips blocks by header. */
#include "lofi_samples.inc"
struct KitVoice { float pos,rate,gain,lp,cut,env,decay,last,carry; unsigned end,age; uint8_t sample,pad; const uint8_t *next; unsigned block; int16_t cache[32]; };
static inline int kit_first12(const uint8_t *p){return ((((p[0]&15)<<8)|p[1])^2048)-2048;}
static void kit_decode_block(KitVoice &v,unsigned want){
 const KitSample &s=kit_samples[v.sample];const uint8_t *p=v.next;unsigned blk=v.block+1;   /* v.block is 0xffffffff before the first block */
 for(;;){
  const unsigned n=s.size-blk*32u<32u?s.size-blk*32u:32u,w=p[0]>>4,bytes=((n-1)*w+7)>>3;
  if(blk==want){
   int cur=kit_first12(p);v.cache[0]=(int16_t)cur;
   if(!w){for(unsigned i=1;i<n;i++)v.cache[i]=(int16_t)cur;}
   else{
    const uint8_t *d=p+2;const unsigned mask=(1u<<w)-1u,sign=1u<<(w-1);unsigned bit=0;
    for(unsigned i=1;i<n;i++,bit+=w){const unsigned o=bit>>3;unsigned x=((unsigned)d[o]|((unsigned)d[o+1]<<8)|((unsigned)d[o+2]<<16))>>(bit&7);x&=mask;cur+=(x&sign)?(int)x-(int)(1u<<w):(int)x;v.cache[i]=(int16_t)cur;}
   }
   v.next=p+2+bytes;v.block=blk;return;
  }
  p+=2+bytes;blk++;
 }
}
/* samples at and at+1 (at+1 < size) */
static inline void kit_pair(KitVoice &v,unsigned at,int &a,int &b){
 const unsigned want=at>>5;
 if(v.block!=want){if(v.block!=0xffffffffu&&want<v.block){v.next=kit_samples[v.sample].data;v.block=0xffffffffu;}   /* positions only grow; a restart from the first block is the safe fallback */
  kit_decode_block(v,want);}
 a=v.cache[at&31u];b=(at&31u)==31u?kit_first12(v.next):v.cache[(at&31u)+1u];
}
static KitVoice kit_voices[4];static unsigned kit_age;static float kit_hiss_lp,kit_amp,kit_pan=.5f;
static void kit_reset(){memset(kit_voices,0,sizeof kit_voices);kit_age=0;kit_hiss_lp=kit_amp=0;kit_pan=.5f;}
static unsigned kit_note(int n){switch(n){case 36:return 0;case 38:return 1;case 42:return 2;case 45:return 3;case 37:return 4;case 46:return 5;case 39:return 6;case 51:return 7;default:return (unsigned)(n>=53?n-53:n>=48?n-48:n)%8;}}
static void kit_pattern(md_kit &k,int g){
 k.generator=g;memset(k.gates,0,sizeof k.gates);
 if(g==4){grids_generate(k,127,127,127,40,patch.seed);return;}   /* GRIDS: centre of the map, mid density, mild chaos */
 for(unsigned n=0;n<32;n++){
  if(g==0){if(n%8==0)k.gates[0]|=1u<<n;if(n%8==4)k.gates[1]|=1u<<n;if(n%4==2)k.gates[2]|=1u<<n;if(n%16==13)k.gates[6]|=1u<<n;}
  if(g==1){if(n%8==0||n%16==11)k.gates[0]|=1u<<n;if(n%8==4)k.gates[1]|=1u<<n;if(n%2==0)k.gates[2]|=1u<<n;if(n%16==7)k.gates[3]|=1u<<n;}
  if(g==2){if(n%16==0)k.gates[0]|=1u<<n;if(n%16==7)k.gates[3]|=1u<<n;if(n%16==12)k.gates[7]|=1u<<n;if(n%8==3)k.gates[6]|=1u<<n;}
  if(g==3){if(n%16==0)k.gates[5]|=1u<<n;if(n%8==5)k.gates[6]|=1u<<n;if(n%16==11)k.gates[7]|=1u<<n;}
 }
}
static void kit_fire(unsigned pad,float velocity){
 if(!patch.kit.enabled||pad>=8)return;link_hit(3,velocity);
 unsigned slot=0;for(unsigned j=0;j<4;j++){if(!kit_voices[j].end){slot=j;break;}if(kit_voices[j].age<kit_voices[slot].age)slot=j;}
 KitVoice &v=kit_voices[slot];float carry=v.last;const md_pad &p=patch.kit.pads[pad];
 memset(&v,0,sizeof v);v.carry=carry;v.pad=pad;v.sample=patch.kit.bank*8+pad;v.end=kit_samples[v.sample].size-1;v.next=kit_samples[v.sample].data;v.block=0xffffffffu;
 v.rate=(16000.f/MD_RATE)*stmlib::SemitonesToRatio((float)p.tune);v.gain=velocity*unit(p.level)*.25f;v.env=1;v.age=++kit_age;
 v.cut=.02f+.55f*unit(p.cutoff)*unit(p.cutoff);v.decay=1.f-1.f/(MD_RATE*(.008f+.9f*unit(p.decay)*unit(p.decay)));
}
static void kit_mix(float *lr,float *send,float *delay_send,float *room_send,unsigned n
#if defined(FM1B_UAC_CH) && FM1B_UAC_CH == 8
 ,const md_usb_stems &stems,unsigned offset
#endif
){
 md_track live_track;md_extension live_ext;bool moving=creative_active();
 if(moving){live_track=patch.track[3];live_ext=patch.ext[3];creative_track(3,live_track,live_ext);}
 const md_track &t=moving?live_track:patch.track[3];const md_extension &e=moving?live_ext:patch.ext[3];
 float ds=unit(e.delay_send),rs=unit(e.reverb_send),master_send=unit(t.send),target=t.mute?0:unit(t.level)*expression[3];
 for(unsigned k=0;k<n;k++){
  float sum=0,gs=0;
  for(unsigned j=0;j<4;j++){
   KitVoice &v=kit_voices[j];float x=0;
   if(v.end&&v.pos<v.end){unsigned at=(unsigned)v.pos;float f=v.pos-at;
    int a,b;kit_pair(v,at,a,b);x=(a+(b-a)*f)*(1.f/2048.f);v.lp+=(x-v.lp)*v.cut;
    float attack=fminf(1.f,v.pos/16.f);x=v.lp*v.gain*v.env*attack;v.pos+=v.rate;v.env*=v.decay;
   }else v.end=0;
   // Steals and sample endings release smoothly, including sparse MIDI hits.
   v.carry*=.96f;if(fabsf(v.carry)<1e-12f)v.carry=0;x+=v.carry;if(!v.end){v.last*=.94f;if(fabsf(v.last)<1e-12f)v.last=0;x+=v.last;}else v.last=x;
   sum+=x;gs+=x*unit(patch.kit.pads[v.pad].send);
  }
  if(playing&&patch.kit.hiss){kit_hiss_lp+=(noise()-kit_hiss_lp)*.13f;float h=kit_hiss_lp*patch.kit.hiss*.0006f;sum+=h;gs+=h;}
  kit_amp+=(target-kit_amp)*.003f;kit_pan+=(unit(t.pan)-kit_pan)*.003f;
  float amp=kit_amp;if(journey_prepared&&(journey_fade_mask&8))amp*=journey_gain(3,k,n);
  sum*=amp;gs*=amp;stats.track_peak[3]=fmaxf(stats.track_peak[3],fabsf(sum));
  // K-1: the dry kit leaves; its echo and room sends stay and carry the tail.
  float dry=sum;if(kit_scene_step!=0.f||kit_scene_gain!=1.f){kit_scene_gain+=kit_scene_step;dry*=kit_scene_gain;}
#if defined(FM1B_UAC_CH) && FM1B_UAC_CH == 8
  write_stem(stems,offset+k,3,dry);
#endif
  lr[k*2]+=dry*(1-kit_pan);lr[k*2+1]+=dry*kit_pan;send[k]+=gs*master_send;delay_send[k]+=sum*ds;room_send[k]+=sum*rs;
 }
}
