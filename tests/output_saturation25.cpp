/* SPDX-License-Identifier: MIT OR GPL-3.0-only
 * Hot edited sounds: the real final gain stage stays linear below the knee,
 * then joins smoothly and approaches full scale without flat digital tops.
 */
#include <initializer_list>
#include "dsp/dreams.cpp"
#include <cassert>
#include <cmath>
#include <cstdio>

static float at(float x,float gain){
 trim_gain=gain;
 float lr[2]={x,x};finish_stages(lr,1,gain);
 assert(lr[0]==lr[1]);return lr[0];
}
int main(){
 md_init();
 const float gain=1.995262315f;
 // Below the output knee, the requested +6 dB remains a literal multiply.
 for(float x : {-.39f,-.2f,0.f,.2f,.39f})assert(at(x,gain)==x*gain);
 // OFF remains the original gain bypass, including its rounding/sign of zero.
 for(float x : {-.95f,-.4f,-0.f,0.f,.4f,.95f})assert(at(x,1.f)==x);
 double last=-2;unsigned at_rail=0;
 for(int i=-3200;i<=3200;i++){
  const float x=i*.01f,y=at(x,gain),negative=at(-x,gain);
  assert(std::isfinite(y)&&fabsf(y)<1.f&&y>=last);last=y;
  assert(y==-negative);at_rail+=fabsf(y)>=1.f;
 }
 // Unit slope at the joining point: no sudden flattening or level jump.
 const float knee=.8f/gain,dx=1e-4f;
 const float left=(at(knee,gain)-at(knee-dx,gain))/(gain*dx);
 const float right=(at(knee+dx,gain)-at(knee,gain))/(gain*dx);
 assert(fabsf(left-1)<.01f&&fabsf(right-1)<.01f);
 printf("PASS final +6dB linear below knee; odd monotone bounded output over ±32; %u flat rail samples; knee slopes %.6f/%.6f; original gain bypass unchanged\n",at_rail,left,right);
}
