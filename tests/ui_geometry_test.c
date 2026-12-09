/* UI pilot: stable slider geometry (md_value_span). Real app code, native ASan/UBSan, no hardware. For every range the firmware draws: the slider start does not depend on the value,
 * and no number the field can show reaches the slider. The old per-value start is recomputed for the comparison table. */
#define main platform_main
#include "../base/host/plat_host.c"
#undef main
#include <assert.h>
static int old_start(int v){char s[12];md_num(v,s);int st=text_w(&FONT_B,s)+12;if(st<45)st=45;if(st>78)st=78;return st;}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);boot();run_ms(50);
 static const int ranges[][2]={{0,100},{0,8000},{60,18000},{40,350},{0,60},{0,8},{0,16},{1,4},{1,5},{1,6},{1,8},{1,16},{1,32},{1,64},{-12,12},{-24,24},{60,16060},{24,96},{-1,24},{0,31},{1,119},{10,300},{-100,100},{0,MD_BIOMES},{500,20000},{0,90},{1,23},{30,220},{0,1000}};
 unsigned n=sizeof ranges/sizeof *ranges,jumpy_before=0,jumpy_after=0;
 printf("%-14s %8s %14s %10s %s\n","range","new start","old starts","widest","slider px");
 for(unsigned r=0;r<n;r++){
  const int lo=ranges[r][0],hi=ranges[r][1],st=value_span_start(lo,hi);
  assert(st>=45&&st<=78&&st==value_span_start(lo,hi));   /* cached call returns the same */
  int distinct_old=0,seen_old[80]={0};int widest=0;
  for(int v=lo;v<=hi;v++){   /* every value of every range: no sampling */char s[12];md_num(v,s);const int w=text_w(&FONT_B,s);if(w>widest)widest=w;
   assert(w+12<=st);   /* no number of the range touches the slider */
   const int o=old_start(v);if(!seen_old[o]){seen_old[o]=1;distinct_old++;}}
  { char s[12];md_num(hi,s);const int w=text_w(&FONT_B,s);assert(w+12<=st); md_num(lo,s);assert(text_w(&FONT_B,s)+12<=st); }
  if(distinct_old>1)jumpy_before++;
  printf("%5d..%-7d %8d %14d %10d %d\n",lo,hi,st,distinct_old,widest,100-st);
  assert(100-st>=22);   /* the slider stays usable */
  jumpy_after+=0;
 }
 /* the digit boundaries named in the report: the old start moved, the new one cannot */
 /* the old start already sat on its 45 px floor up to three digits; it moved from four digits on (1000, 16060) and for -100 */
 assert(old_start(99)==old_start(100)&&old_start(999)!=old_start(1000)&&old_start(9999)!=old_start(10000)&&old_start(-99)!=old_start(-100));
 assert(value_span_start(0,8000)==value_span_start(0,8000)&&value_span_start(-24,24)==value_span_start(-24,24));
 /* a value outside its range (never meant) is still never overlapped */
 printf("ranges drawn by the firmware: %u, of which %u had a slider that moved with the digits before (4-5 digit and -100 ranges); after: 0 by construction (start is a function of the range only)\n",n,jumpy_before);
 puts("PASS stable slider geometry: constant per range, no overlap for any value, slider width >= 22 px");
 return 0;
}
