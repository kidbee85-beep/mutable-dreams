// Actual WASM app readouts against the DSP's complete envelope-model predicate.
import fs from 'node:fs';import path from 'node:path';import vm from 'node:vm';import assert from 'node:assert/strict';import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const header=fs.readFileSync(path.join(root,'app/dsp/dreams.h'),'utf8');
const names=header.match(/enum \{ (MD_KICK[^}]+) \};/)[1].split(',').map(x=>x.trim());assert.equal(names.length,24);
const predicate=fs.readFileSync(path.join(root,'app/dsp/dreams.cpp'),'utf8').match(/int md_has_envelope\(int model\)\{return ([^;]+);\}/)[1];
const melodic=new Set([...predicate.matchAll(/model==(MD_\w+)/g)].map(x=>names.indexOf(x[1])));assert(!melodic.has(-1));
let Processor;const messages=[];globalThis.currentTime=0;globalThis.AudioWorkletProcessor=class{constructor(){this.port={postMessage:m=>messages.push(m)};}};globalThis.registerProcessor=(_n,p)=>Processor=p;
vm.runInThisContext(fs.readFileSync(path.join(root,'web/app_worklet.js'),'utf8'));vm.runInThisContext(fs.readFileSync(path.join(root,'web/worklet.js'),'utf8').replace('import "./app_worklet.js";',''));
const f=new Processor();await f.onMessage({type:'load',wasm:fs.readFileSync(path.join(process.env.MD_BUILD_ROOT||path.join(root,'app/build'),'wasm/dreams.wasm')),master:0,store:{}});const out=[[new Float32Array(128),new Float32Array(128)]];
function render(n=32){for(let i=0;i<n;i++){currentTime+=128/44100;f.process([],out);assert(out[0].every(c=>c.every(Number.isFinite)));}if(messages.length>500)messages.splice(0,300);}
async function command(c,v){await f.onMessage({type:'app',cmd:'command',c,t:0,v});render();}
render(1200);await f.onMessage({type:'app',cmd:'page',v:6});render();
const html=fs.readFileSync(path.join(root,'web/index.html'),'utf8');const context=vm.createContext({values:{models:[0],raw:[500,700]},active:0});vm.runInContext(html.slice(html.indexOf('function knobText('),html.indexOf('const controlDefs=')),context);
const mismatches=[];
for(let model=0;model<24;model++){
 await command(0,model);await command(28,500);await command(3,700);
 const state=messages.findLast(m=>m.type==='state');assert.equal(state.models[0],model);assert.equal(f.ex.dream_raw_knob(6,0,0),500);assert.equal(f.ex.dream_raw_knob(6,0,1),700);
 context.values={models:[model],raw:[500,700]};
 for(let k=0;k<2;k++){
  context.k=k;context.v=f.ex.dream_knob(6,0,k);
  const actual=vm.runInContext('knobText(6,k,v)',context),expected=melodic.has(model)?(k===0?2000:'7900 ms'):(k===0?'Melodic':'70 %');
  if(actual!==expected)mismatches.push({model,name:names[model],knob:k,actual,expected});
 }
}
if(mismatches.length)console.log(JSON.stringify(mismatches,null,2));assert.equal(mismatches.length,0,'Envelope labels must match the actual DSP for all24 models');console.log('PASS actual WASM Attack/Decay units on all24 models, including Felt/Silk/Copper/Vowel;48 readout checks; finite audio.');
