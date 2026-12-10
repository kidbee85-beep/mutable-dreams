/* Real decorative field: same elapsed time, different display cadence. */
#define main platform_main
#include "../base/host/plat_host.c"
#undef main
#include <assert.h>
static void clear_field(void){field_density=0;field_size=500;field_light=400;field_motion=200;field_time=0;field_last_ms=0;field_time_remainder=0;field_clock_valid=0;field_ease_remainder=0;now_ms=1000;md_field_update();}
int main(void){boot();run_ms(3400);md_patch p=*md_state();p.macro[0]=1000;p.macro[1]=200;p.macro[2]=400;p.macro[3]=0;p.journey.mode=0;assert(md_load(&p));dream_ui.page=LIVE;dream_ui.track=0;dream_prefs.motion=1;
 const unsigned rates[]={1,5,16,30,58,66,96,125,200};int expected=-1;
 for(unsigned i=0;i<sizeof rates/sizeof rates[0];i++){clear_field();unsigned elapsed=0;while(elapsed<960){unsigned dt=rates[i];if(dt>960-elapsed)dt=960-elapsed;int old=field_density;now_ms+=dt;md_field_update();assert(field_density>=old&&field_density<=1000);elapsed+=dt;}if(expected<0)expected=field_density;assert(field_density==expected);assert(field_time==364&&field_time_remainder==800);printf("cadence%ums: density%d phase%u remainder%u\n",rates[i],field_density,field_time,field_time_remainder);}
 clear_field();now_ms=0xfffffff0u;field_last_ms=now_ms;field_clock_valid=1;now_ms=0x10;md_field_update();assert(field_time==12&&field_time_remainder==160);assert(field_ease_remainder==0);
 clear_field();field_last_ms=0xfffffff0u;now_ms=0;md_field_update();assert(field_time==6&&field_time_remainder==80);now_ms=16;md_field_update();assert(field_time==12&&field_time_remainder==160);
 clear_field();now_ms+=5000;md_field_update();assert(field_time==76);assert(field_ease_remainder==8);int prior=field_density;md_field_update();assert(field_density==prior&&field_time==76);
 dream_prefs.motion=0;md_field_update();assert(field_density==1000&&field_size==500&&field_light==400&&field_motion==200&&field_time==76);dream_prefs.motion=1;now_ms+=100;md_field_update();assert(field_density==1000);
 p.macro[0]=0;assert(md_load(&p));for(int i=0;i<100;i++){int old=field_density;now_ms+=66;md_field_update();assert(field_density>=0&&field_density<=old);}assert(field_density==0);
 puts("PASS: cadence-independent decorative easing/phase, monotonic endpoints,0ms,clock rollover including timestamp0, bounded gaps, STILL immediate; actual parameter values unchanged");return 0;}
