// Real WASM and worklet: 0.94 BPM must reach the published state, not just a label.
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import vm from 'node:vm';
import assert from 'node:assert/strict';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const build=process.env.MD_BUILD_ROOT||path.join(root,'app/build');
let Processor;const messages=[];globalThis.currentTime=0;
globalThis.AudioWorkletProcessor=class{constructor(){this.port={postMessage:m=>messages.push(m)};}};
globalThis.registerProcessor=(_name,p)=>Processor=p;
vm.runInThisContext(fs.readFileSync(path.join(root,'web/app_worklet.js'),'utf8'));
vm.runInThisContext(fs.readFileSync(path.join(root,'web/worklet.js'),'utf8').replace('import "./app_worklet.js";',''));
const f=new Processor();await f.onMessage({type:'load',wasm:fs.readFileSync(path.join(build,'wasm/dreams.wasm')),master:0,store:{}});
const out=[[new Float32Array(128),new Float32Array(128)]];
function render(n=20){for(let i=0;i<n;i++){currentTime+=128/44100;f.process([],out);}}
async function tap(b){await f.onMessage({type:'buttons',mask:1<<b});render(4);await f.onMessage({type:'buttons',mask:0});render(4);}
async function turn(role,n){await f.onMessage({type:'enc',role,n});render();}
render(1200);await f.onMessage({type:'app',cmd:'page',v:11});await tap(11);await tap(11);
await turn(5,5);assert.equal(f.ex.dream_value(211,0),5,'REC cycles LOOK, K3 selects /32');
let cases=0;
for(let shift=5;shift>=0;shift--){
 if(shift<5)await turn(5,-1);
 for(const base of [30,76,220]){
  await f.onMessage({type:'app',cmd:'command',c:15,t:0,v:base});render();
  const state=messages.findLast(x=>x.type==='state');
  assert.equal(state.tempo,base);assert.equal(state.tempoShift,shift);
  assert.equal(state.tempoHundredths,Math.round(base*100/(1<<shift)));
  cases++;
 }
}
for(const page of [44,45]){await f.onMessage({type:'app',cmd:'page',v:page});render();assert.equal(f.ex.dream_value(100,0),page);for(let k=0;k<4;k++)assert(Number.isFinite(f.ex.dream_raw_knob(page,0,k)));}
console.log(`PASS ${cases} effective tempo states through real LOOK controls and audio worklet; minimum 30/32=0.9375 BPM, published 94 hundredths; Itinera/Voice Detail pages reachable`);
