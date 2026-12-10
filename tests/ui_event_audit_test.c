/* Final event audit on the real app (native ASan/UBSan, no hardware): (A) why dream_cmd refuses a command, (B) held SEL + TEMPO encoder in Journey and Itinera, (C) a matrix of every held button x every encoder x short/long press on four pages:
 * what the encoder turn changes while the button is down and what the RELEASE does on top. The matrix is printed; only the asserted rows are gates. */
#define main platform_main
#include "../base/host/plat_host.c"
#undef main
#include <assert.h>
static int msg_is(const char *s){return !strcmp(dream_ui.msg,s);}
static void clear_msg(void){dream_ui.msg[0]=0;}
static unsigned fill_queue(void){unsigned n=0;while(md_command(MD_MACRO,0,500)&&n<200)n++;return n;}
static void turn(int role,int d){enc_acc[role]+=d;plat_host_exact=1;run_ms(1);plat_host_exact=0;}
static void hold(int b){held_btn|=1u<<b;}
static void release(int b){held_btn&=~(1u<<b);}
static uint32_t crc(const void *p,unsigned n){const uint8_t *q=p;uint32_t c=2166136261u;while(n--)c=(c^*q++)*16777619u;return c;}
typedef struct{int page,help,track,tempo,keep,muted,playing,pending,unsaved;uint32_t patch;char msg[32];}Sig;
static Sig sig(void){Sig s;s.page=dream_ui.page;s.help=dream_ui.help;s.track=dream_ui.track;s.tempo=md_state()->tempo;s.keep=(live_prefs.reserved[0]&1u);s.muted=0;for(int i=0;i<6;i++)s.muted|=md_state()->track[i].mute<<i;s.playing=md_playing();s.pending=md_pending_biome();s.unsaved=md_unsaved();s.patch=crc(md_state(),sizeof(md_patch));memcpy(s.msg,dream_ui.msg,32);return s;}
static int same(const Sig *a,const Sig *b){return a->page==b->page&&a->help==b->help&&a->track==b->track&&a->tempo==b->tempo&&a->keep==b->keep&&a->muted==b->muted&&a->playing==b->playing&&a->pending==b->pending&&a->patch==b->patch;}
static void diffs(const Sig *a,const Sig *b,char *o){o[0]=0;
 if(a->page!=b->page)strcat(o,"page ");if(a->help!=b->help)strcat(o,"help ");if(a->track!=b->track)strcat(o,"track ");if(a->tempo!=b->tempo)strcat(o,"tempo ");if(a->keep!=b->keep)strcat(o,"keep ");
 if(a->muted!=b->muted)strcat(o,"mute ");if(a->playing!=b->playing)strcat(o,"play ");if(a->pending!=b->pending)strcat(o,"pending ");if(a->patch!=b->patch&&a->tempo==b->tempo&&a->muted==b->muted)strcat(o,"patch ");}
static md_patch base;
static void reset(int page){
 held_btn=0;run_ms(60);
 if(md_playing()){md_command(MD_PLAY,0,0);run_ms(60);}
 md_command(MD_PANIC,0,0);run_ms(60);md_load(&base);run_ms(40);
 live_prefs.reserved[0]&=~1u;md_set_keep_setting(0);dream_ui.page=page;dream_ui.help=-1;dream_ui.track=0;dream_ui.live_view=LIVE_ATLAS;dream_ui.msg[0]=0;bank_armed=-1;page_wheel=-1;memset(page_memory,0,sizeof page_memory);
 run_ms(60);
}
static const char *BN[NB]={"FX","SEL","ENV","LFO","EDIT","GLO","HOME","SAVE","ARP","SEQ","PLAY","REC","OCTDN","OCTUP"};
static const char *EN[NE]={"SELECT","ALGO","PRESET","K1","K2","K3","K4"};
static void drain(void){run_ms(80);}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);boot();run_ms(100);dream_dismiss_intro();base=*md_state();base.journey.mode=0;base.kit.enabled=0;assert(md_load(&base));run_ms(40);
 const int base_tempo=md_state()->tempo;
 /* ------- A. why a command is refused */
 unsigned d0,n;
 n=fill_queue();assert(n==64);clear_msg();d0=md_status()->dropped_commands;                  /* A1: no journey, full queue, allowed command */
 assert(dream_cmd(MD_TEMPO,0,100)==0&&!dream_ui.msg[0]&&md_status()->dropped_commands==d0+1);
 drain();assert(md_state()->tempo==base_tempo);   /* the dropped turn is not replayed later */
 md_patch jp=base;jp.journey.mode=1;assert(md_load(&jp));assert(md_command(MD_PLAY,0,1));run_ms(100);assert(md_journey_active());
 n=fill_queue();assert(n==64);clear_msg();d0=md_status()->dropped_commands;                  /* A2: journey, full queue, command the journey allows */
 assert(md_command_allowed(MD_LEVEL)&&dream_cmd(MD_LEVEL,0,500)==0&&!dream_ui.msg[0]&&md_status()->dropped_commands==d0+1);drain();
 clear_msg();d0=md_status()->dropped_commands;                                               /* A3: journey, room in the queue, command the journey blocks */
 assert(!md_command_allowed(MD_TEMPO)&&dream_cmd(MD_TEMPO,0,100)==0&&msg_is("STOP JOURNEY TO EDIT")&&md_status()->dropped_commands==d0);
 n=fill_queue();assert(n==64);clear_msg();d0=md_status()->dropped_commands;                  /* A4: journey, full queue, blocked command: still the journey is the reason, not counted as a queue drop */
 assert(dream_cmd(MD_TEMPO,0,100)==0&&msg_is("STOP JOURNEY TO EDIT")&&md_status()->dropped_commands==d0);drain();
 clear_msg();assert(dream_cmd(MD_LEVEL,0,500)==1&&!dream_ui.msg[0]);drain();               /* A5: allowed and accepted */
 clear_msg();assert(dream_cmd(999,0,0)==0&&!dream_ui.msg[0]);                                /* A6: an invalid command says nothing */
 assert(md_state()->tempo==jp.tempo);
 assert(md_command(MD_PLAY,0,0));run_ms(100);
 assert(md_load(&base));assert(md_command(MD_ITINERA_START,0,(int)md_itinera_defaults(0)));run_ms(100);{md_itinera_view v;md_itinera_read(&v);assert(v.active);}
 clear_msg();assert(dream_cmd(MD_TEMPO,0,100)==0&&!dream_ui.msg[0]);                         /* A7: Dream: a blocked command is not a journey refusal */
 n=fill_queue();assert(n==64);clear_msg();assert(dream_cmd(MD_MACRO,0,500)==0&&!dream_ui.msg[0]);drain();   /* A8: Dream, full queue, allowed command */
 puts("PASS A: STOP JOURNEY TO EDIT only for a command the journey really blocks; a full queue (allowed command), a Dream and an invalid command say nothing; nothing is replayed");
 /* ------- B. SEL held + TEMPO encoder in the Dream and in a Journey */
 {md_itinera_view v;md_itinera_read(&v);assert(v.active);
  const int t0=md_state()->tempo,pg=dream_ui.page;
  hold(B_SEL);run_ms(100);turn(EN_K4,1);turn(EN_K4,-1);turn(EN_K4,3);run_ms(60);
  assert(md_state()->tempo==t0);                                  /* the Dream's K4 shapes the dream, never the tempo */
  release(B_SEL);run_ms(120);
  md_itinera_read(&v);
  printf("Dream: SEL held + K4 turned, SEL released: Dream still active %d, page %d (was %d)\n",v.active,dream_ui.page,pg);
  assert(v.active);                                               /* releasing a SEL that served as modifier must not keep the Biome (and end the Dream) */
  /* the plain SEL tap keeps its meaning */
  hold(B_SEL);run_ms(40);release(B_SEL);run_ms(200);md_itinera_read(&v);
  printf("Dream: plain SEL tap: Dream still active %d\n",v.active);
  if(v.active){assert(md_command(MD_PANIC,0,0));run_ms(100);}
  md_command(MD_PLAY,0,0);run_ms(60);}
 reset(HARMONY);assert(md_load(&jp));assert(md_command(MD_PLAY,0,1));run_ms(100);assert(md_journey_active());
 dream_ui.page=HARMONY;clear_msg();{const int t0=md_state()->tempo,m0=md_state()->track[0].mute;const int k0=live_prefs.reserved[0]&1;
  hold(B_SEL);run_ms(100);turn(EN_K4,1);run_ms(60);
  assert(md_state()->tempo==t0&&msg_is("STOP JOURNEY TO EDIT"));  /* refused for the real reason */
  release(B_SEL);run_ms(120);
  assert(md_state()->tempo==t0&&md_state()->track[0].mute==m0&&(live_prefs.reserved[0]&1)==k0&&dream_ui.help<0);}   /* SEL consumed: no mute, no KEEP SETTING, no help */
 assert(md_command(MD_PLAY,0,0));run_ms(100);
 puts("PASS B: Dream and Journey with SEL held + TEMPO encoder: no tempo change, SEL not applied after the release (Journey names its real reason)");
 /* ------- C. matrix: every held button x every encoder x short/long press on four pages */
 const int pages[]={LIVE,HARMONY,SYSTEM,MIX};unsigned rows=0,anomalies=0,turn_effects=0;
 printf("page      button  hold   encoder  during the turn            release adds (differs from the same press without a turn)\n");
 for(unsigned pi=0;pi<4;pi++)for(int b=0;b<NB;b++)for(int lng=0;lng<2;lng++){
  /* baseline: the same press without any turn */
  reset(pages[pi]);hold(b);run_ms(lng?1000:100);const Sig base_down=sig();release(b);run_ms(120);const Sig base_after=sig();char bd[64];diffs(&base_down,&base_after,bd);   /* what the RELEASE does on its own */
  for(int e=0;e<NE;e++){
   reset(pages[pi]);const Sig s0=sig();hold(b);run_ms(lng?1000:100);turn(e,1);run_ms(40);const Sig s1=sig();release(b);run_ms(120);const Sig s2=sig();rows++;
   char d1[64],d2[64],dt[64];diffs(&s0,&s1,d1);diffs(&s0,&s2,d2);diffs(&s1,&s2,dt);
   if(d1[0])turn_effects++;
   const int differs=strcmp(dt,bd)!=0;                       /* the release does something other than what it does on its own */
   if(differs){anomalies++;printf("%-9s %-7s %-6s %-8s %-26s release adds: %-18s (release alone: %s)\n",pages[pi]==LIVE?"LIVE":pages[pi]==HARMONY?"HARMONY":pages[pi]==SYSTEM?"SYSTEM":"MIX",BN[b],lng?"long":"short",EN[e],d1[0]?d1:"-",dt,bd[0]?bd:"-");}
  }}
 printf("matrix: %u cases (4 pages x 14 buttons x 7 encoders x short/long), turns that changed state while the button was down: %u, cases where the release adds an action the press alone would not: %u\n",rows,turn_effects,anomalies);
 /* gates taken from the matrix: the fine-tempo SEL is consumed on both pages (release adds nothing), a menu button used as page wheel is consumed too, and SEL as a plain button keeps its job with other encoders */
 {const int two[2]={HARMONY,SYSTEM};for(int ti=0;ti<2;ti++){const int pg=two[ti];reset(pg);const Sig s0=sig();hold(B_SEL);run_ms(100);turn(pg==HARMONY?EN_K4:EN_K1,1);run_ms(40);const Sig s1=sig();release(B_SEL);run_ms(120);const Sig s2=sig();assert(s1.tempo!=s0.tempo&&same(&s1,&s2));}}
 {const int menu[4]={B_FX,B_EDIT,B_GLO,B_SEQ};for(int mi=0;mi<4;mi++){const int mb=menu[mi];reset(HARMONY);hold(mb);run_ms(100);turn(EN_SELECT,1);run_ms(40);const Sig s1=sig();release(mb);run_ms(120);const Sig s2=sig();assert(s1.page!=HARMONY&&s2.page==s1.page);}}
 {reset(HARMONY);hold(B_SEL);run_ms(100);turn(EN_K3,1);run_ms(40);release(B_SEL);run_ms(120);assert((live_prefs.reserved[0]&1)==1);}   /* SEL + another knob: not a gesture, the release is a normal SEL tap (KEEP SETTING) */
 puts("PASS C: matrix run completed (rows above are findings for review)");
 return 0;
}
