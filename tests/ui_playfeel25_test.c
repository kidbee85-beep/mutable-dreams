/* Real app input regressions, native only. No physical-feel claim. */
#define main platform_main
#include "../base/host/plat_host.c"
#undef main
#include <assert.h>
static md_patch original;
static void wait_input(void){plat_host_exact=1;run_ms(1);plat_host_exact=0;run_ms(50);}
static void turn(int e,int d){enc_acc[e]+=d;wait_input();}
static void down(int b){held_btn|=1u<<b;run_ms(50);}
static void up(int b){held_btn&=~(1u<<b);wait_input();}
static void reset(int page){held_btn=0;run_ms(60);md_command(MD_PANIC,0,0);run_ms(50);assert(md_load(&original));run_ms(50);dream_ui.page=page;dream_ui.live_view=LIVE_ATLAS;dream_ui.help=-1;dream_ui.track=0;dream_ui.held=0;dream_ui.btn=0;intro_active=0;bank_pending=-1;bank_armed=-1;memset(page_memory,0,sizeof page_memory);run_ms(40);}
static void vary(void){assert(md_command(MD_MUTATE,0,0));run_ms(50);assert(md_state()->seed!=original.seed);}
static void coalesced(int button,int enc,int delta){held_btn&=~(1u<<button);enc_acc[enc]+=delta;wait_input();}
int main(void){setvbuf(stdout,NULL,_IONBF,0);boot();run_ms(3400);original=*md_state();original.journey.mode=0;original.kit.enabled=0;original.track[0].mute=0;
 /* Undo stays a genuine short tap; all seven encoder roles consume held ENV. */
 reset(ENVELOPE);vary();down(B_ENV);up(B_ENV);assert(md_state()->seed==original.seed);
 for(int e=0;e<NE;e++){reset(ENVELOPE);vary();down(B_ENV);turn(e,1);md_patch edited=*md_state();up(B_ENV);assert(!memcmp(&edited,md_state(),sizeof edited));}
 reset(ENVELOPE);vary();uint32_t seed=md_state()->seed;down(B_ENV);coalesced(B_ENV,EN_K1,1);assert(md_state()->seed==seed);down(B_ENV);up(B_ENV);assert(md_state()->seed==original.seed);
 /* A held voice change never adds Mute. A fresh tap immediately afterwards still works. */
 for(int edge=0;edge<2;edge++){reset(SYSTEM);int model=md_state()->track[0].model;down(B_SEL);if(edge)coalesced(B_SEL,EN_ALGO,1);else {turn(EN_ALGO,1);up(B_SEL);}assert(md_state()->track[0].model==model+1&&dream_ui.page==SOUND&&!md_state()->track[0].mute);down(B_SEL);up(B_SEL);assert(md_state()->track[0].mute);}
 /* Ignored ALGO on kit track4 does not consume an ordinary SEL. */
 reset(SYSTEM);md_patch kit=original;kit.kit.enabled=1;assert(md_load(&kit));run_ms(50);dream_ui.track=3;down(B_SEL);turn(EN_ALGO,1);up(B_SEL);assert(md_state()->track[3].mute);
 /* SELECT can leave the kit pad before ALGO is applied in the same poll. */
 reset(SYSTEM);assert(md_load(&kit));run_ms(50);dream_ui.track=3;down(B_SEL);held_btn=0;enc_acc[EN_SELECT]=-1;enc_acc[EN_ALGO]=1;wait_input();assert(dream_ui.track==2&&!md_state()->track[3].mute&&!md_state()->track[2].mute);
 /* Fine tempo at both pages, including the release poll and next fresh tap. */
 for(int pg=0;pg<2;pg++)for(int edge=0;edge<2;edge++){reset(pg?SYSTEM:HARMONY);finish_tempo=5;assert(md_command(MD_TEMPO,0,100));run_ms(50);live_prefs.reserved[0]&=~1u;down(B_SEL);if(edge)coalesced(B_SEL,pg?EN_K1:EN_K4,3);else {turn(pg?EN_K1:EN_K4,3);up(B_SEL);}assert(md_state()->tempo==103&&!md_state()->track[0].mute&&!(live_prefs.reserved[0]&1)&&dream_ui.help<0);down(B_SEL);up(B_SEL);assert(pg?md_state()->track[0].mute:!!(live_prefs.reserved[0]&1));}
 /* Ordinary SEL + another knob retains KEEP SETTING. */
 reset(HARMONY);live_prefs.reserved[0]&=~1u;down(B_SEL);turn(EN_K3,1);up(B_SEL);assert(live_prefs.reserved[0]&1u);
 /* A menu release coalesced with SELECT changes the page, never the track or an extra page. */
 reset(ENVELOPE);down(B_EDIT);coalesced(B_EDIT,EN_SELECT,1);assert(dream_ui.page==MIX&&dream_ui.track==0);down(B_EDIT);up(B_EDIT);assert(dream_ui.page==MIXER);
 /* Long help remains help and has no short action on release. */
 for(int i=0;i<3;i++){int b=i==0?B_ENV:i==1?B_SEL:B_EDIT;reset(SYSTEM);down(b);run_ms(900);assert(dream_ui.help==b);int mute=md_state()->track[0].mute;uint32_t oldseed=md_state()->seed;turn(EN_K1,1);up(b);assert(dream_ui.help==b&&md_state()->track[0].mute==mute&&md_state()->seed==oldseed);down(b);up(b);assert(dream_ui.help<0);}
 /* A new discard prompt requires a fresh SEL press. Its ignored knobs do not consume that fresh confirmation. */
 reset(SYSTEM);assert(md_command(MD_LEVEL,0,610));run_ms(50);assert(md_unsaved());down(B_SEL);turn(EN_PRESET,1);int pending=md_pending_biome();assert(pending>=0);up(B_SEL);assert(md_pending_biome()==pending&&md_unsaved());down(B_SEL);turn(EN_K1,1);up(B_SEL);assert(md_pending_biome()<0&&md_state()->biome_id==pending);
 /* Also cover first observation of a pending scene together with SEL release. */
 reset(SYSTEM);assert(md_command(MD_LEVEL,0,610));run_ms(50);down(B_SEL);assert(md_command(MD_SCENE,0,1));{float audio[256];md_render(audio,128);}assert(md_pending_biome()==1);coalesced(B_SEL,EN_K1,1);assert(md_pending_biome()==1);down(B_SEL);up(B_SEL);assert(md_pending_biome()<0&&md_state()->biome_id==1);
 /* Journey end source really fills the numeric bar. */
 reset(JOURNEY);assert(md_command(MD_JOURNEY_BIOME,0,MD_V21_BIOMES-1));run_ms(50);journey_edit=0;dream_prefs.motion=0;timeline_update();cv_begin(240,DREAM_TILE_ROWS,MD_BG);cv_oy=-200;md_draw_all();assert(md_state()->journey.section[0].biome==MD_V21_BIOMES-1);assert(cv_px[18*240+108]==swap16(MD_INK));
 puts("PASS: plain taps/help; seven ENV encoders; release-coalesced ENV/SEL-ALGO/fine tempo/menu; fresh subsequent taps; ignored kit ALGO; retained KEEP SETTING; fresh discard confirmations; actual Journey end-bar pixels");return 0;}
