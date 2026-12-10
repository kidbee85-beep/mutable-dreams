/* UI follow-up A1/A4 on the real app (native, ASan/UBSan, no hardware): page 47 palette, and ROOM HOLD RELEASED only for an accepted command. */
#define main platform_main
#include "../base/host/plat_host.c"
#undef main
#include <assert.h>
_Static_assert(sizeof dream_page_palette==DREAM_PAGE_COUNT,"One palette entry per page");
_Static_assert(DREAM_SPACE==47&&ECHO_PAGE==46&&DREAM_PAGE_COUNT==48,"Pages as shipped");
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);
 boot();run_ms(100);dream_dismiss_intro();
 /* A1: the Dream / Space page carries the FX colour of its neighbours, not the implicit zero of LIVE */
 assert(dream_page_palette[DREAM_SPACE]==2&&dream_page_palette[DREAM_SPACE]==dream_page_palette[SPACE]&&dream_page_palette[DREAM_SPACE]==dream_page_palette[ECHO_PAGE]&&dream_page_palette[LIVE]!=2);
 for(int p=0;p<DREAM_PAGE_COUNT;p++)assert(dream_page_palette[p]<=10);   /* all values are valid palette indices */
 puts("PASS A1: page 47 uses the FX palette; one entry per page by compile-time check");
 /* A4, accepted: SEL on DREAM / SPACE releases the hold and says so */
 assert(md_command(MD_ROOM_HOLD,0,1));run_ms(30);assert(md_room_hold()==1);
 dream_ui.page=DREAM_SPACE;dream_ui.msg[0]=0;md_tap(B_SEL);
 assert(!strcmp(dream_ui.msg,"ROOM HOLD RELEASED"));run_ms(30);assert(md_room_hold()==0);
 /* A4, rejected: with the command queue full the release is dropped, so nothing is announced and the hold stays */
 assert(md_command(MD_ROOM_HOLD,0,1));run_ms(30);assert(md_room_hold()==1);
 unsigned n=0;while(md_command(MD_MACRO,0,500)&&n<200)n++;
 assert(n==64&&md_command_space()==0);
 const unsigned dropped=md_status()->dropped_commands;
 dream_ui.page=DREAM_SPACE;dream_ui.msg[0]=0;md_tap(B_SEL);
 assert(md_status()->dropped_commands==dropped+1);   /* the dropped release was counted */
 assert(!dream_ui.msg[0]);                           /* no false "RELEASED" */
 assert(md_room_hold()==1);                          /* nothing ran: the full queue is still undrained */
 run_ms(30);assert(md_command_space()==64&&md_room_hold()==1);   /* drained: the dropped release did not come back, the hold is still on */
 /* pressing SEL again with room in the queue works and is announced */
 dream_ui.msg[0]=0;md_tap(B_SEL);assert(!strcmp(dream_ui.msg,"ROOM HOLD RELEASED"));run_ms(30);assert(md_room_hold()==0);
 /* SEL on another page keeps its normal job: it mutes the track and never announces a hold release */
 assert(md_command(MD_ROOM_HOLD,0,1));run_ms(30);dream_ui.page=SPACE;dream_ui.msg[0]=0;const int muted=md_state()->track[dream_ui.track].mute;md_tap(B_SEL);run_ms(30);
 assert(md_state()->track[dream_ui.track].mute==!muted&&md_room_hold()==1&&strcmp(dream_ui.msg,"ROOM HOLD RELEASED"));
 puts("PASS A4: release announced only after an accepted command; a full queue drops and announces nothing; SEL elsewhere unchanged");
 return 0;
}
