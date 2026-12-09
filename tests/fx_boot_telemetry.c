/* Boot-only diagnostics: actual adapter, deterministic platform and selftest stubs. */
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#define MD_MIX_DEVICE
#define MD_CPU2_FX
static uint32_t ticks;static int on,enable,mix_result,fx_result,fx_calls,retired;
static uint32_t plat_ticks24(void){return ticks;}
static int plat_cpu2_set(int x){on=x&&enable;return enable?0:-1;}
static int plat_cpu2_on(void){return on;}
static void plat_cpu2_sync(void){}
static void plat_cpu2_retire(int x){(void)x;on=0;retired++;}
static int plat_cpu2_run(void (*fn)(uint32_t),uint32_t v){(void)fn;(void)v;return 0;}
static int plat_cpu2_wait_budget(uint32_t a,uint32_t b){(void)a;(void)b;return 0;}
static unsigned plat_cpu2_gave_up(void){return 0;}
static unsigned plat_cpu2_bad(void){return 0;}
static unsigned plat_cpu2_stack(void){return 2816;}
static int16_t *plat_usb_ch(unsigned o,unsigned *n){(void)o;*n=0;return 0;}
void md_mix_device_job(uint32_t x){(void)x;}
void md_fx_device_job(uint32_t x){(void)x;}
int md_mix_device_selftest(void){return mix_result;}
int md_fx_device_selftest(void){fx_calls++;ticks+=2400123;return fx_result;}
void md_mix_device_recover(void){}
#include "../app/cpu2_mix.c"
static void setup(int e,int m,int f){ticks=0xffff0000u;on=0;enable=e;mix_result=m;fx_result=f;fx_calls=retired=0;mix2_init();}
int main(void){
 setup(1,288,192);assert(on&&mix2.parity==288&&!mix2.parity_failed&&mix2_fx_boot_cases==192&&mix2_fx_boot_ticks==2400123&&fx_calls==1&&!retired);
 setup(1,288,-1);assert(!on&&!mix2.parity&&mix2.parity_failed==1&&!mix2_fx_boot_cases&&mix2_fx_boot_ticks==2400123&&fx_calls==1&&retired==1);
 setup(1,-1,192);assert(!on&&mix2.parity_failed==1&&!mix2_fx_boot_cases&&!mix2_fx_boot_ticks&&!fx_calls&&retired==1);
 setup(0,288,192);assert(!on&&!mix2_fx_boot_cases&&!mix2_fx_boot_ticks&&!fx_calls&&!retired);
 puts("PASS FX boot measurement: successful192 cases, failure/unavailable zero, exact timer wrap subtraction; no callback changes");
}
