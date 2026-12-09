/* Exact old/new md_text pixels, both help modes/fonts/footer anchoring. */
#define main platform_main
#include "../base/host/plat_host.c"
#undef main
#include <assert.h>
static uint16_t pixels[CV_MAX];
static void old_text(int x,int y,const char *s,uint16_t c){const felucca_font_t *font=md_label_font(x,y,s);if(y>=224&&font==&FONT_H)y=224;if(y+cv_oy>=cv_y1||y+cv_oy+(int)font->h+1<=cv_y0)return;if(y>=40&&y<155&&dream_ui.help<0)cv_text(x+1,y+1,font,s,MD_BG);cv_text(x,y,font,s,c);}
int main(void){boot();run_ms(100);unsigned long n=0;const char *labels[]={"K1 ATTACK ms","0","-100","A LONG LABEL WITH SPACES AND SHADOW",""};const int xs[]={-5,6,14,98,112,130,236};
 for(int page=0;page<DREAM_PAGE_COUNT;page++)for(int help=0;help<2;help++){dream_ui.page=page;dream_ui.help=help?B_ENV:-1;for(int y=-20;y<270;y++)for(unsigned sample=0;sample<5;sample++)for(int tile=0;tile<DISPLAY_TILES;tile++){int x=xs[(unsigned)y%7];cv_begin(240,DREAM_TILE_ROWS,MD_CARD);cv_oy=-tile*DREAM_TILE_ROWS;old_text(x,y,labels[sample],MD_INK);memcpy(pixels,cv_px,cv_w*cv_h*2);cv_begin(240,DREAM_TILE_ROWS,MD_CARD);cv_oy=-tile*DREAM_TILE_ROWS;md_text(x,y,labels[sample],MD_INK);assert(!memcmp(pixels,cv_px,cv_w*cv_h*2));n++;}}
 printf("PASS%lu old/new text-tile pixel comparisons,48pages,help/nonhelp,y-20..269,5strings,alltiles\n",n);return 0;}
