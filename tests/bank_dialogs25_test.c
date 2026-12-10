/* Real serialized app input/store regressions; no device or private data. */
#ifdef NDEBUG
#error "Assertions are required"
#endif
#define main platform_main
#include "../base/host/plat_host.c"
#undef main
#include <assert.h>
static md_patch initial;
static unsigned pair_cases;
static void poll(unsigned buttons,unsigned ms){held_btn=buttons;now_ms+=ms;app_input_only();float out[256];md_render(out,128);}
static void tap_button(int b){poll(1u<<b,20);poll(0,20);}
static void setup(int kind,int empty){
 held_btn=0;dream_ui.btn=dream_ui.held=0;dream_ui.help=-1;bank_pending=-1;bank_armed=-1;
 md_command(MD_PANIC,0,0);md_command(MD_CLOCK_SOURCE,0,0);float out[256];md_render(out,128);assert(md_load(&initial));
 dream_ui.page=BANKS;dream_ui.track=0;dream_ui.live_view=LIVE_ATLAS;intro_active=0;bank_kind=kind;bank_slot=kind?35:3;bank_char=0;confirm_pending_seen=-1;confirm_bank_serial_seen=0;dream_store_hold=0;store_fail=0;ann.on=0;
 memset(page_memory,0,sizeof page_memory);memset(enc_acc,0,sizeof enc_acc);memset(bank_name,0,24);memcpy(bank_name,"OLD STORED NAME",15);
 if(empty){assert(!plat_store_save(bank_object(),0,0));}else assert(!bank_action(BANK_SAVE_REPLACE));
 memset(bank_name,0,24);memcpy(bank_name,"NEW NAME",8);assert(md_command(MD_TEMPO,0,initial.tempo+1));md_render(out,128);assert(md_unsaved());poll(0,20);
}
static void no_writes(unsigned writes){assert(store_writes==writes);}
static void unchanged(unsigned writes,const uint8_t *image,int len,int obj){no_writes(writes);assert(store_len[obj]==len);if(len>0)assert(!memcmp(store[obj],image,(unsigned)len));}
static void pair_matrix(void){
 for(int context=0;context<11;context++)for(int a=0;a<NB;a++)for(int b=a+1;b<NB;b++)for(int order=0;order<5;order++){
  setup(context>=7,context==1||context==9);
  if(context==2||context==7)tap_button(B_SAVE);
  if(context==3||context==8)tap_button(B_REC);
  if(context==4){assert(md_command(MD_SCENE,0,1));float out[256];md_render(out,128);assert(md_pending_biome()==1);}
  if(context==5)assert(bank_action(BANK_LOAD)==8&&bank_pending==3);
  if(context==6)dream_ui.help=B_SAVE;
  unsigned writes=store_writes;int biome=md_state()->biome_id;uint8_t image[PLAT_STORE_MAX];int obj=bank_object(),len=store_len[obj];if(len>0)memcpy(image,store[obj],(unsigned)len);
  const unsigned x=1u<<a,y=1u<<b;
  if(order>=3)poll(order==3?x:y,20);
  poll(x|y,20);poll(order==1||order==3?x:order==2||order==4?y:0,20);poll(0,20);
  unchanged(writes,image,len,obj);assert(md_state()->biome_id==biome&&!md_state()->track[0].mute&&!md_playing()&&md_state()->tempo==initial.tempo+1&&bank_armed<0);pair_cases++;
 }
 printf("PASS %u button-pair/release-order/context cases: exact stored bytes unchanged\n",pair_cases);
}
static void dialogs(void){
 for(int kind=0;kind<2;kind++)for(int clear=0;clear<2;clear++){
  setup(kind,0);unsigned writes=store_writes;tap_button(clear?B_REC:B_SAVE);assert(bank_armed>=0&&!strcmp(bank_ask_name,"OLD STORED NAME"));no_writes(writes);
  /* Already-held SEL when a question is created by an explicit API ask. */
  bank_armed=-1;poll(1u<<B_SEL,20);assert(bank_action(clear?BANK_CLEAR_ASK:BANK_SAVE_ASK)==5);poll(0,20);assert(bank_armed>=0);no_writes(writes);assert(!md_state()->track[0].mute);
  tap_button(B_SEL);assert(bank_armed==-1&&store_writes==writes+1);
  if(clear)assert(plat_store_size(bank_object())<0);else assert(md_unsaved()==kind);
  setup(kind,0);writes=store_writes;tap_button(B_SAVE);tap_button(B_SAVE);no_writes(writes);assert(bank_armed>=0);tap_button(B_SEL);assert(store_writes==writes+1);
 }
 setup(0,1);unsigned writes=store_writes;tap_button(B_SAVE);assert(store_writes==writes+1&&bank_armed<0);tap_button(B_SAVE);assert(bank_armed>=0&&store_writes==writes+1);
 /* Legacy low-level ASK twice and explicit editor/browser replace keep their contract. */
 setup(0,0);writes=store_writes;assert(bank_action(BANK_SAVE_ASK)==5);assert(!bank_action(BANK_SAVE_ASK));assert(store_writes==writes+1);
 puts("PASS fresh physical SEL, stored target names, empty save, repeated SAVE and explicit API contract");
}
static void invalidation(void){
 for(int clear=0;clear<2;clear++)for(int k=0;k<NE;k++){
  setup(0,0);tap_button(clear?B_REC:B_SAVE);unsigned writes=store_writes;poll(1u<<B_SEL,20);enc_acc[k]=1;poll(0,20);no_writes(writes);assert(bank_armed<0&&!md_state()->track[0].mute);
 }
 for(int why=0;why<7;why++){
  setup(0,0);tap_button(B_SAVE);unsigned writes=store_writes;poll(1u<<B_SEL,20);
  if(why==0){now_ms=bank_arm_start+BANK_CONFIRM_MS-5;poll(1u<<B_SEL,0);poll(0,10);}
  else {if(why==1)dream_ui.page=MIXER;if(why==2)md_command(MD_PLAY,0,1);if(why==3)md_command(MD_CLOCK_SOURCE,0,1);if(why==4)dream_store_hold=1;if(why==5)bank_name[0]='X';if(why==6){bank_armed=-1;bank_slot++;}
   float out[256];md_render(out,128);poll(0,20);}
  no_writes(writes);assert(bank_armed<0&&!md_state()->track[0].mute);dream_store_hold=0;
 }
 setup(1,0);tap_button(B_SAVE);unsigned writes=store_writes;dream_ui.track=1;tap_button(B_SEL);no_writes(writes);assert(bank_armed<0);
 /* Clock wrap, deadline included, expiration immediately beyond it. */
 for(int expire=0;expire<2;expire++){
  setup(0,0);now_ms=UINT32_MAX-100;tap_button(B_SAVE);writes=store_writes;
  now_ms=bank_arm_start+BANK_CONFIRM_MS-(expire?5:20);poll(1u<<B_SEL,0);poll(0,expire?10:20);
  assert(store_writes==writes+(expire?0:1));assert(bank_armed<0&&!md_state()->track[0].mute);
 }
 setup(0,0);tap_button(B_SAVE);writes=store_writes;store_fail=1;tap_button(B_SEL);assert(bank_armed<0&&md_unsaved());store_fail=0;tap_button(B_SEL);no_writes(writes);
 puts("PASS seven encoders, expiry/rollover, page/play/clock/backup/name/track invalidation and failed write without retry");
}
static void held_storage(void){
 for(int button=0;button<3;button++)for(int k=0;k<NE;k++){
  const int b=button==0?B_SAVE:button==1?B_REC:B_SEL;
  setup(0,1);unsigned writes=store_writes;poll(1u<<b,20);enc_acc[k]=1;poll(1u<<b,20);poll(0,20);
  no_writes(writes);assert(bank_armed<0&&!md_state()->track[0].mute);
 }
 for(int why=0;why<2;why++){
  setup(0,0);tap_button(B_SAVE);unsigned writes=store_writes;
  if(why){enc_acc[EN_K1]=1;poll(0,20);}else{now_ms=bank_arm_start+BANK_CONFIRM_MS+1;poll(0,0);}
  assert(bank_armed<0);int dirty=md_unsaved();tap_button(B_SEL);no_writes(writes);assert(!md_state()->track[0].mute&&md_unsaved()==dirty);
 }
 /* Normal saves and overlapping storage chords away from Banks. */
 for(int pg=0;pg<3;pg++)for(int other=0;other<NB;other++)if(other!=B_SAVE){
  for(int order=0;order<3;order++){
   setup(0,0);dream_ui.page=pg==0?MIXER:pg==1?USB_AUDIO:LIVE;dream_ui.live_view=LIVE_BROWSER;
   unsigned writes=store_writes;poll((1u<<B_SAVE)|(1u<<other),20);poll(order==0?0:1u<<(order==1?B_SAVE:other),20);poll(0,20);no_writes(writes);
  }
 }
 for(int pg=0;pg<3;pg++){
  setup(0,0);dream_ui.page=pg==0?MIXER:pg==1?USB_AUDIO:LIVE;dream_ui.live_view=LIVE_BROWSER;
  unsigned writes=store_writes;tap_button(B_SAVE);assert(store_writes>writes);
 }
 setup(0,0);bank_ask_serial=UINT32_MAX;tap_button(B_SAVE);assert(bank_ask_serial==1);unsigned writes=store_writes;
 poll((1u<<B_SAVE)|(1u<<B_SEL)|(1u<<B_OCTUP),20);poll(0,20);no_writes(writes);assert(bank_armed<0&&!md_state()->track[0].mute);
 puts("PASS held storage keys with all7 middle-poll encoders, fresh late SEL,117 non-Banks SAVE chords, ordinary project/preferences/favorite saves, serial wrap, triple chord");
}
static void packed_neighbors(void){
 setup(1,1);bank_slot=62;assert(!bank_action(BANK_SAVE_REPLACE));bank_slot=63;bank_name[0]='Z';assert(!bank_action(BANK_SAVE_REPLACE));
 ToneBank before,after;assert(plat_store_load(OBJ_TONES+3,&before,sizeof before)==sizeof before);bank_slot=62;bank_name[0]='R';tap_button(B_SAVE);tap_button(B_SEL);
 assert(plat_store_load(OBJ_TONES+3,&after,sizeof after)==sizeof after&&!memcmp(&before.tone[15],&after.tone[15],sizeof(UserTone)));
 tap_button(B_REC);tap_button(B_SEL);assert(plat_store_load(OBJ_TONES+3,&after,sizeof after)==sizeof after&&after.used==(1u<<15)&&!memcmp(&before.tone[15],&after.tone[15],sizeof(UserTone)));
 bank_slot=63;tap_button(B_REC);tap_button(B_SEL);assert(plat_store_size(OBJ_TONES+3)<0);tap_button(B_SAVE);assert(bank_armed<0&&plat_store_size(OBJ_TONES+3)==sizeof(ToneBank));
 puts("PASS packed Tone neighbors exact through replace, clear, last-clear and save again");
}
static void help_reader(void){
 for(int b=0;b<NB;b++){
  setup(0,0);tap_button(B_SAVE);unsigned writes=store_writes;poll(1u<<b,20);poll(1u<<b,850);assert(dream_ui.help==b);poll(0,20);assert(dream_ui.help==b);no_writes(writes);
 }
 for(int i=0;i<3;i++){
  setup(0,0);dream_ui.help=i==0?B_SAVE:i==1?B_REC:B_SEL;
  cv_begin(240,DREAM_TILE_ROWS,MD_BG);cv_oy=-80;md_draw_all();
  assert(reader_help_lines&&strstr(reader_help_lines[4],"HOME or knob cancels"));
 }
 setup(0,0);dream_ui.help=B_SAVE;unsigned writes=store_writes;poll((1u<<B_SEL)|(1u<<B_REC),20);poll(1u<<B_REC,20);assert(dream_ui.help<0);poll(0,20);assert(bank_armed<0);no_writes(writes);
 setup(0,0);said_print=0;ann.on=1;ann.heard=now_ms;tap_button(B_REC);reader_after();assert(strstr(said_last,"CLEAR BIOME 4?")&&strstr(said_last,"OLD STORED NAME")&&strstr(said_last,"fresh SEL")&&strstr(said_last,"HOME"));unsigned len=said_len;reader_after();assert(said_len==len);ann.where=1;reader_after();assert(said_len>len);len=said_len;reader_after();assert(said_len==len);
 ann.on=0;reader_after();ann.on=1;ann.heard=now_ms;reader_after();assert(said_len>len);
 tap_button(B_HOME);assert(bank_armed<0);ann.on=0;
 puts("PASS all14 long-help buttons, help-close trailing REC, modal reader/no-spam/WHERE/reconnect");
}
int main(void){setvbuf(stdout,0,_IONBF,0);boot();run_ms(3400);initial=*md_state();initial.journey.mode=0;initial.kit.enabled=0;initial.track[0].mute=0;
 dialogs();invalidation();held_storage();packed_neighbors();help_reader();pair_matrix();puts("ALL BANK DIALOGS PASS");return 0;}
