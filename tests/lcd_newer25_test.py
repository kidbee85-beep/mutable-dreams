"""Actual LCD initialisation/table control flow with synthetic JEDEC IDs; no hardware-colour claim."""
from pathlib import Path
import os,subprocess,tempfile,json
R=Path(__file__).resolve().parents[1]
s=(R/'base/device/lcd.c').read_text()
a=s.index('static const uint8_t LCD_SEQ[]');b=s.index('};',a)+2
seq=s[a:b];a=s.index('static void lcd_init(void)');init=s[a:]
# lcd_init is the final definition in this platform file.
assert init.rstrip().endswith('}') and (R/'app/fm1.toml').read_text().count('lcd_panel = true')==1
h=r"""#include <stdint.h>
#include <assert.h>
#include <stdio.h>
static uint8_t lcd_small[64];static uint32_t ident,baud,clock_reads,cmds,bytes,fill_count,hardware_init,busy;
static uint32_t fl_jedec(void){clock_reads++;return ident;}
static void fm1_lcd_hw_init(void){hardware_init++;baud=4;}
static void lcd_spin(uint32_t n){(void)n;}
static void lcd_cmd(uint32_t n){busy=0;assert(n<256);cmds++;}
static void lcd_data(const void *p,uint32_t n){assert(p==lcd_small&&n<=sizeof lcd_small);bytes+=n;busy=1;}
static void lcd_sync(void){busy=0;}
static void fm1_lcd_baud(uint32_t n){assert(!busy);baud=n;}
static void lcd_fill(uint32_t x,uint32_t y,uint32_t w,uint32_t h,uint16_t px){assert(!x&&!y&&w==240&&h==240&&!px);fill_count++;}
"""
main=r"""
int main(void){uint32_t ids[]={0x856014u,0xB36014u,0u,0xef4014u};for(unsigned i=0;i<4;i++){
 ident=ids[i];baud=clock_reads=cmds=bytes=fill_count=hardware_init=0;lcd_init();
 assert(hardware_init==1&&fill_count==1&&cmds>6&&bytes>0);
#if FM1B_LCD_PANEL
 assert(clock_reads==1&&baud==(ident==0xB36014u?4u:LCD_BAUD));
#else
 assert(clock_reads==0&&baud==LCD_BAUD);
#endif
}puts("PASS actual LCD init:4IDs, stock panel table and configured/fallback clocks");return 0;}
"""
out=Path(os.environ['MD_BUILD_ROOT'])/'lcd-newer25';out.mkdir(parents=True,exist_ok=True)
for panel in (0,1):
 for baud in (0,2,4):
  stem=out/f'panel{panel}-baud{baud}';stem.with_suffix('.c').write_text(h+seq+'\n'+init+main)
  subprocess.run(['clang','-std=c99','-O1','-g','-fsanitize=address,undefined',f'-DFM1B_LCD_PANEL={panel}',f'-DLCD_BAUD={baud}',str(stem.with_suffix('.c')),'-o',str(stem)],check=True)
  subprocess.run([str(stem)],check=True)
print('PASS24 JEDEC/configuration combinations; no target-device or panel colour claim')
