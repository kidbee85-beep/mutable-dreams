// Actual WASM/app/worklet ECHO page, values and patch storage; no real device.
import fs from 'node:fs';import path from 'node:path';import vm from 'node:vm';import assert from 'node:assert/strict';import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..'),build=process.env.MD_BUILD_ROOT||path.join(root,'app/build');
let Processor;const messages=[];globalThis.currentTime=0;globalThis.AudioWorkletProcessor=class{constructor(){this.port={postMessage:m=>messages.push(m)};}};globalThis.registerProcessor=(_n,p)=>Processor=p;
vm.runInThisContext(fs.readFileSync(path.join(root,'web/app_worklet.js'),'utf8'));vm.runInThisContext(fs.readFileSync(path.join(root,'web/worklet.js'),'utf8').replace('import "./app_worklet.js";',''));
const f=new Processor();await f.onMessage({type:'load',wasm:fs.readFileSync(path.join(build,'wasm/dreams.wasm')),master:0,store:{}});const out=[[new Float32Array(128),new Float32Array(128)]];
function render(n=20){for(let i=0;i<n;i++){currentTime+=128/44100;f.process([],out);for(const a of out[0])for(const v of a)assert(Number.isFinite(v));}if(messages.length>500)messages.splice(0,300);}
async function command(c,v){await f.onMessage({type:'app',cmd:'command',c,t:0,v});render();}
render(1200);await f.onMessage({type:'app',cmd:'page',v:46});render();assert.equal(f.ex.dream_value(100,0),46);
await command(48,170);await command(49,550);await command(51,880);
for(const amount of [0,25,50,100]){
 await command(163,amount);render(200);const state=messages.findLast(x=>x.type==='state');assert.equal(state.page,46);assert.deepEqual(Array.from(state.raw),[amount,170,550,880]);assert.deepEqual(Array.from(state.knobs),[amount,170,550,880]);
 const patch=new Uint8Array(f.mem.buffer,f.ex.dream_patch_data(),2604);assert.equal(patch[2251],amount,'actual serialized echo wow byte');
}
const page=fs.readFileSync(path.join(root,'web/index.html'),'utf8');
const defsCode=page.slice(page.indexOf('const defs='),page.indexOf("let fieldKey=''"));const controlsCode=page.slice(page.indexOf('const controlDefs='),page.indexOf('let learnCursor='));
const context=vm.createContext({CATALOG:{biomes:Array(312)},values:{},active:0});vm.runInContext(defsCode,context);vm.runInContext(controlsCode,context);
assert.equal(vm.runInContext('defs.length',context),48);assert.equal(vm.runInContext('controlDefs.length',context),48);assert.deepEqual(Array.from(vm.runInContext('controlDefs[46]',context),x=>Array.from(x)),[[163,0,100],[48,40,350],[49,0,800],[51,0,1000]]);
console.log('PASS actual WASM ECHO page, four controls, four depths, serialized byte, finite output and browser control tables');
