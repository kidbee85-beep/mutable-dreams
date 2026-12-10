// Actual WASM application values + old-device pre-transmission guards.
import fs from 'node:fs';import path from 'node:path';import vm from 'node:vm';import assert from 'node:assert/strict';import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..'),build=process.env.MD_BUILD_ROOT||path.join(root,'app/build');
let Processor;const messages=[];globalThis.currentTime=0;globalThis.AudioWorkletProcessor=class{constructor(){this.port={postMessage:m=>messages.push(m)};}};globalThis.registerProcessor=(_n,p)=>Processor=p;
vm.runInThisContext(fs.readFileSync(path.join(root,'web/app_worklet.js'),'utf8'));vm.runInThisContext(fs.readFileSync(path.join(root,'web/worklet.js'),'utf8').replace('import "./app_worklet.js";',''));
const f=new Processor();await f.onMessage({type:'load',wasm:fs.readFileSync(path.join(build,'wasm/dreams.wasm')),master:0,store:{}});const out=[[new Float32Array(128),new Float32Array(128)]];
function render(n=30){for(let i=0;i<n;i++){currentTime+=128/44100;f.process([],out);for(const a of out[0])for(const v of a)assert(Number.isFinite(v));}if(messages.length>500)messages.splice(0,300);}
async function cmd(c,v){await f.onMessage({type:'app',cmd:'command',c,t:0,v});render();}
render(1200);await f.onMessage({type:'app',cmd:'page',v:47});render();
const patch=()=>Buffer.from(new Uint8Array(f.mem.buffer,f.ex.dream_patch_data(),2604));const initial=patch();
for(const mode of [0,1,2,0]){
 await cmd(165,mode);await cmd(164,1);render(200);
 const state=messages.findLast(x=>x.type==='state');assert.equal(state.page,47);assert.deepEqual(Array.from(state.raw).slice(0,2),[1,mode]);assert.deepEqual(Array.from(state.knobs).slice(0,2),[1,mode]);assert.deepEqual(patch(),initial,'No hidden Biome edit');
 await cmd(164,0);assert.equal(f.ex.dream_value(164,0),0);
}
await cmd(50,850);await cmd(51,1000);render(200);assert.deepEqual(Array.from(messages.findLast(x=>x.type==='state').raw),[0,0,850,1000]);
const html=fs.readFileSync(path.join(root,'web/index.html'),'utf8');
const at=html.indexOf('class Device{'),start=html.lastIndexOf('(()=>{',at),end=html.indexOf('})();',html.indexOf('globalThis.DreamsDevice='))+5;
for(const [name,source] of [['module',fs.readFileSync(path.join(root,'web/device-editor.js'),'utf8')],['page',html.slice(start,end)]]){
 const c=vm.createContext({setTimeout,clearTimeout});vm.runInContext(fs.readFileSync(path.join(root,'web/device-backup.js'),'utf8'),c);vm.runInContext(source,c);
 const {Device}=c.DreamsDevice;
 const PB=c.DreamsBackup.PB,original={call:Device.prototype.call,remote:Device.prototype.remote,find:PB.find};
 const le=n=>[n&255,n>>>8&255,n>>>16&255,n>>>24&255];
 try{
  Device.prototype.call=async function(cmd){if(cmd===7)return Uint8Array.from([1,12,2604,48,16,64,664,312].flatMap(le));if(cmd===21){if(this.link.features===undefined){const e=Error('Unsupported');e.status=1;throw e;}return Uint8Array.from(le(this.link.features));}throw Error('Unexpected request');};Device.prototype.remote=async()=>{};
  for(const features of [undefined,0,127,128,255,256,511]){const link={features,close(){}};PB.find=async()=>({link,id:'FM-1_710020500'});const d=await Device.connect({});assert.equal(d.creativeSpace,!!(features&128));assert.equal(d.echoWow,!!(features&64));assert.equal(d.bankDialogs,!!(features&256));}
 }finally{Device.prototype.call=original.call;Device.prototype.remote=original.remote;PB.find=original.find;}
 for(const supported of [false,true]){
  const d=new Device({lost:false},'FM-1');Object.assign(d,{schema:12,phraseExpression:true,creativeSpace:supported});const sent=[];d._call=async(cmd,p)=>{sent.push([cmd,Array.from(p)]);return [];};
  for(const [cmd,val] of [[164,1],[165,2]])if(supported){await d.command(cmd,0,val);assert.deepEqual(sent.at(-1),[16,[cmd&127,1,0,val,64]]);}else assert.throws(()=>d.command(cmd,0,val),/does not support Room Hold/);
  if(!supported)assert.deepEqual(sent,[]);
 }
 console.log('PASS',name,'new commands guarded before transmission');
}
const context=vm.createContext({CATALOG:{biomes:Array(312)},values:{},active:0});
vm.runInContext(html.slice(html.indexOf('const defs='),html.indexOf("let fieldKey=''")),context);vm.runInContext(html.slice(html.indexOf('const controlDefs='),html.indexOf('let learnCursor=')),context);
assert.equal(vm.runInContext('defs.length',context),48);assert.equal(vm.runInContext('controlDefs.length',context),48);assert.deepEqual(Array.from(vm.runInContext('controlDefs[47]',context),x=>Array.from(x)),[[164,0,1],[165,0,2],[50,0,850],[51,0,1000]]);
console.log('PASS actual WASM page47, global no-edit state, four controls, finite output and browser tables');
