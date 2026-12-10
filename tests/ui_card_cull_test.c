/* Host-only exact pixel/reader parity against the qualified D4 card routines. */
#define main platform_main
#include "../base/host/plat_host.c"
#undef main
#include <assert.h>
#include <time.h>
static void baseline_value_span(int x,int y,const char *label,int value,int lo,int hi,uint16_t c) {
 char s[12];c=md_control_ink(x,y,c);md_glass_leaf(x,y,c);md_text(x+6,y+2,label,MD_DIM);md_num(value,s);reader_card(label,s);
 cv_text(x+7,y+17,&FONT_B,s,MD_BG);cv_text(x+6,y+16,&FONT_B,s,MD_INK);
 int start=value_span_start(lo,hi),own=text_w(&FONT_B,s)+12;   /* a value outside its range (never meant) still never overlaps the slider */
 if(own>start)start=own>78?78:own;
 md_leaf_slider(x+start,y+24,100-start,value,lo,hi,c);
}
static void baseline_named(int x,int y,const char *label,const char *value,uint16_t c){reader_card(label,value);c=md_control_ink(x,y,c);md_glass_leaf(x,y,c);md_text(x+6,y+2,label,MD_DIM);const felucca_font_t *font=text_w(&FONT_B,value)>96?&FONT_XS:&FONT_B;cv_text(x+7,y+17,font,value,MD_BG);cv_text(x+6,y+16,font,value,md_tint(c,MD_INK,6));}
static uint16_t expected[CV_MAX];
static char expected_cards[sizeof reader_cards];
static unsigned long cases;
static void parity(int named,int x,int y,const char *label,int value,int lo,int hi,const char *name,int oy){
 cv_begin(240,DREAM_TILE_ROWS,MD_BG);cv_oy=oy;memset(reader_cards,0,sizeof reader_cards);
 if(named)baseline_named(x,y,label,name,md_palette()[0]);else baseline_value_span(x,y,label,value,lo,hi,md_palette()[0]);
 memcpy(expected,cv_px,cv_w*cv_h*2);memcpy(expected_cards,reader_cards,sizeof reader_cards);
 cv_begin(240,DREAM_TILE_ROWS,MD_BG);cv_oy=oy;memset(reader_cards,0,sizeof reader_cards);
 if(named)md_named(x,y,label,name,md_palette()[0]);else md_value_span(x,y,label,value,lo,hi,md_palette()[0]);
 if(memcmp(expected,cv_px,cv_w*cv_h*2)){for(unsigned i=0;i<cv_w*cv_h;i++)if(expected[i]!=cv_px[i]){printf("MISMATCH page%d named%d x%d y%d oy%d value%d range%d..%d pixel%u,%u old%04x new%04x visible%d hB%u hH%u hXS%u\n",dream_ui.page,named,x,y,oy,value,lo,hi,i%cv_w,i/cv_w,expected[i],cv_px[i],md_card_tile_visible(y),FONT_B.h,FONT_H.h,FONT_XS.h);break;}abort();}assert(!memcmp(expected_cards,reader_cards,sizeof reader_cards));cases++;
}
int main(void){
 setvbuf(stdout,NULL,_IONBF,0);boot();run_ms(100);dream_ui.help=-1;ann.on=1;
 const char *labels[]={"K1 ATTACK ms","K2 DECAY ms","K3 TRANSPOSE st","K4 RETURN"};
 const char *names[]={"OFF","ON","3 SYNTH + KIT","OCTAVE DOWN","FIRST CYCLE","K2 CH / 0 ANY","-10000"};
 const int spans[][2]={{0,100},{0,8000},{60,16060},{-100,100},{-24,24},{500,20000},{0,1000}};
 for(int page=0;page<DREAM_PAGE_COUNT;page++){
  dream_ui.page=page;
  for(int field=0;field<4;field++){
   const int x=field&1?124:8,y=field<2?158:194;
   for(int tile=0;tile<DISPLAY_TILES;tile++)for(int sample=0;sample<7;sample++){
    const int lo=spans[sample][0],hi=spans[sample][1];
    parity(0,x,y,labels[field],sample&1?hi:lo,lo,hi,0,-tile*DREAM_TILE_ROWS);
    parity(1,x,y,labels[field],0,0,100,names[sample],-tile*DREAM_TILE_ROWS);
   }
  }
 }
 // Every vertical boundary including partly clipped cards and text shadows.
 for(int y=-50;y<270;y++)for(int tile=0;tile<DISPLAY_TILES;tile++)for(int named=0;named<2;named++)parity(named,8,y,"K1 BOUNDARY",16060,60,16060,"3 SYNTH + KIT",-tile*DREAM_TILE_ROWS);
 assert(reader_cards[0][0]=='K');
 printf("PASS %lu exact pixel+reader card comparisons: 48page contexts at4card positions,7numeric/name cases,all%utiles; separate320vertical positions onpage47; reader active\n",cases,DISPLAY_TILES);
 // Bounded operation count: pure metadata calls remain, off-canvas paint is skipped.
 unsigned old=0,paint=0;for(int f=0;f<4;f++)for(int tile=0;tile<DISPLAY_TILES;tile++){cv_oy=-tile*DREAM_TILE_ROWS;old++;paint+=md_card_tile_visible(f<2?158:194);}
 printf("card paint bodies per frame %u -> %u (reader unchanged); native timing is not a FM-1 performance claim\n",old,paint);
 return 0;
}
