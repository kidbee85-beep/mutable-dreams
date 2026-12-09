/* Real app, editor SysEx, command queue and preference store. No hardware claim. */
#define main platform_main
#include "../base/host/plat_host.c"
#undef main
#include <assert.h>
static int wire(int cmd,const uint8_t *data,unsigned n){uint8_t p[96]={0x7d,0x4d,0x44,cmd,1};assert(n<=sizeof p-5);if(n)memcpy(p+5,data,n);hsx_n=0;assert(app_sysex(p,n+5)&&hsx_n>=8);return hsx_out[6];}
static void runtime_command(int c,int v){uint16_t z=v+8192;uint8_t b[]={(uint8_t)(c&127),(uint8_t)(c>>7),0,(uint8_t)(z&127),(uint8_t)(z>>7)};int rc=c>=128?wire(16,b,sizeof b):wire(2,(uint8_t[]){(uint8_t)c,0,(uint8_t)(z&127),(uint8_t)(z>>7)},4);if(rc)fprintf(stderr,"command %d rejected %d\n",c,rc);assert(!rc);}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);
 _Static_assert(MD_ROOM_HOLD==164&&MD_SHIMMER2==165&&MD_COMMAND_COUNT==166,"Append-only commands");
 _Static_assert(DREAM_SPACE==47&&sizeof(md_patch)==2604,"Stable pages and patch format");
 boot();run_ms(100);dream_dismiss_intro();
 md_patch before=*md_state();unsigned writes=store_writes;
 runtime_command(MD_ROOM_HOLD,1);runtime_command(MD_SHIMMER2,2);
 assert(!md_room_hold()&&!md_shimmer2()); /* queued, no main-loop DSP mutation */
 run_ms(30);assert(md_room_hold()==1&&md_shimmer2()==2);
 assert(!memcmp(md_state(),&before,sizeof before)&&store_writes==writes&&!md_unsaved());
 dream_ui.page=DREAM_SPACE;md_tap(B_SEL);run_ms(30);
 assert(!md_room_hold()&&md_shimmer2()==2&&!md_state()->track[0].mute);
 assert(!memcmp(md_state(),&before,sizeof before));
 runtime_command(MD_ROOM_HOLD,1);run_ms(30);runtime_command(MD_PANIC,0);run_ms(30);
 assert(!md_room_hold()&&md_shimmer2()==2);
 runtime_command(MD_ROOM_HOLD,1);run_ms(30);assert(md_load(&before));
 assert(!md_room_hold()&&md_shimmer2()==2);
 assert(!md_command_valid(166));
 puts("PASS real extended SysEx -> audio queue; global targets do not edit Biome; SEL/Panic/reload release Hold");

 /* All low favorite bits plus adjacent monitor/polarity survive every type. */
 for(int mode=0;mode<3;mode++){
  for(unsigned i=0;i<sizeof performance_prefs.favorites;i++)performance_prefs.favorites[i]=(uint8_t)(i*37u+11u);
  performance_prefs.favorites[63]=(uint8_t)((performance_prefs.favorites[63]&15u)|0xc0u);
  uint8_t old[64];memcpy(old,performance_prefs.favorites,64);
  runtime_command(MD_SHIMMER2,mode);runtime_command(MD_ROOM_HOLD,1);run_ms(30);
  dream_ui.page=APPEARANCE;md_tap(B_SAVE);run_ms(30);
  assert(store_len[OBJ_PREFS]>=224);
  md_saved_preferences prefs;assert(plat_store_load(OBJ_PREFS,&prefs,sizeof prefs)==sizeof prefs);
  assert(!memcmp(old,prefs.performance.favorites,63));
  assert((prefs.performance.favorites[63]&0xcfu)==(old[63]&0xcfu));
  assert(((prefs.performance.favorites[63]>>4)&3)==mode);
  assert(!prefs.performance.reserved[0]&&!prefs.performance.reserved[1]);
  md_preferences legacy;assert(dream_prefs_decode(&legacy,&prefs,sizeof prefs));
  assert(app_backup_validate(OBJ_PREFS,store[OBJ_PREFS],store_len[OBJ_PREFS]));
  app_init();run_ms(30);dream_dismiss_intro();
  assert(md_shimmer2()==mode&&!md_room_hold());
  assert(!memcmp(performance_prefs.favorites,prefs.performance.favorites,64));
  /* Other LOOK changes must not reapply an older saved type. */
  runtime_command(MD_SHIMMER2,(mode+1)%3);run_ms(30);finish_apply();
  assert(md_shimmer2()==(mode+1)%3);
 }
 /* Reserved mode 3 falls back to Off, never rejects the whole preference record. */
 performance_prefs.favorites[63]|=0x30u;assert(!dream_save_preferences());
 app_init();run_ms(30);dream_dismiss_intro();assert(!md_shimmer2()&&!md_room_hold());
 puts("PASS all shimmer types saved globally; Hold not saved; all neighboring favorites/monitor/polarity kept; legacy layout/invalid type/LOOK isolation");

 /* Temporary performance controls remain live during both autonomous modes. */
 md_patch p=*md_state();p.journey.mode=1;assert(md_load(&p));
 runtime_command(MD_PLAY,1);run_ms(100);assert(md_journey_active());
 assert(md_command_allowed(MD_ROOM_HOLD)&&md_command_allowed(MD_SHIMMER2));
 runtime_command(MD_ROOM_HOLD,1);runtime_command(MD_SHIMMER2,1);run_ms(30);assert(md_room_hold()&&md_shimmer2()==1);
 runtime_command(MD_PLAY,0);run_ms(30);
 assert(md_command(MD_ITINERA_START,0,(int)md_itinera_defaults(0)));run_ms(100);
 md_itinera_view view;md_itinera_read(&view);assert(view.active);
 runtime_command(MD_ROOM_HOLD,1);runtime_command(MD_SHIMMER2,2);run_ms(30);assert(md_room_hold()&&md_shimmer2()==2);
 runtime_command(MD_PANIC,0);run_ms(30);assert(!md_room_hold());
 puts("PASS Hold and Shimmer 2 playable during Journey and Itinera; Panic releases Hold");
 return 0;
}
