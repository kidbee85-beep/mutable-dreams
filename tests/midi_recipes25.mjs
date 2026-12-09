// Drive each published recipe through the actual WASM app and its MIDI Learn/pickup path.
import fs from 'node:fs';import path from 'node:path';import vm from 'node:vm';import assert from 'node:assert/strict';import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..'),build=process.env.MD_BUILD_ROOT||path.join(root,'app/build');
const guide=fs.readFileSync(path.join(root,'web/guides/MIDI-Performance.html'),'utf8');
const recipes=JSON.parse(guide.match(/<script type="application\/json" id="recipes-data">([\s\S]*?)<\/script>/)[1]);
assert.equal(recipes.length,4);assert.deepEqual(recipes.map(r=>r.rows.length),[4,4,4,6]);
const h=fs.readFileSync(path.join(root,'app/dsp/dreams.h'),'utf8'),body=h.match(/enum \{([^}]*MD_COMMAND_COUNT[^}]*)\}/s)[1];let val=-1;const commands={};
for(const x of body.split(',')){const [key,n]=x.trim().split('=');val=n===undefined?val+1:Number(n);commands[key]=val;}
let Processor;globalThis.currentTime=0;globalThis.AudioWorkletProcessor=class{constructor(){this.port={postMessage:()=>{}};}};globalThis.registerProcessor=(_n,p)=>Processor=p;
vm.runInThisContext(fs.readFileSync(path.join(root,'web/app_worklet.js'),'utf8'));vm.runInThisContext(fs.readFileSync(path.join(root,'web/worklet.js'),'utf8').replace('import "./app_worklet.js";',''));
const wasm=fs.readFileSync(path.join(build,'wasm/dreams.wasm'));let assignments=0;
for(const recipe of recipes){
 const f=new Processor();await f.onMessage({type:'load',wasm,master:0,store:{}});const e=f.ex,out=[[new Float32Array(128),new Float32Array(128)]];
 function render(n=4){for(let i=0;i<n;i++){currentTime+=128/44100;f.process([],out);for(const a of out[0])for(const v of a)assert(Number.isFinite(v));}}
 render(1200);
 function command(name,t,v){e.dream_command(commands[name],t,v);render();}
 function midi(cc,value){e.web_midi_in(0,(0xb0<<8)|(cc<<16)|(value<<24));render();}
 function patch(){return Array.from(new Uint8Array(f.mem.buffer,e.dream_patch_data(),2604));}
 function value(target,t){if(target<4)return e.dream_value(commands.MD_MACRO,target);const b=Uint8Array.from(patch()),d=new DataView(b.buffer);if(target===10||target===11)return d.getUint16(2388+(target===11?4:0),true);const off={4:56+88*t+16,5:56+88*t+72,6:56+88*t+44,7:56+88*t+20,8:652+104*t,9:656+104*t}[target];assert(off!==undefined);return d.getInt32(off,true);}
 for(let slot=0;slot<16;slot++)command('MD_LEARN_CLEAR',slot,0);
 for(const [slot,row] of recipe.rows.entries()){
  const track=row.track??2,cc=70+slot;assert(row.target>=0&&row.target<12);assert(cc>=70&&cc<=75);
  command('MD_LEARN_TARGET',slot,row.target);command('MD_LEARN_TRACK',slot,track);command('MD_LEARN_ARM',slot,1);assert.equal(e.dream_value(202,0),slot);
  const before=patch();midi(cc,23);assert.equal(e.dream_value(202,0),-1);assert.deepEqual(patch(),before,'capturing the first CC must not change a sound');
  e.dream_command(110,0,slot);render();assert.deepEqual(Array.from({length:4},(_,i)=>e.dream_raw_knob(35,0,i)),[0,1,cc,1]);assert.equal(e.dream_raw_knob(34,0,1),row.target);assert.equal(e.dream_raw_knob(34,0,2),track);
  midi(cc,0);midi(cc,127);assert.equal(e.dream_value(203,slot),1,'crossing current value picks up the parameter');assert.equal(value(row.target,track),1000,recipe.name+' full range');
  midi(cc,0);assert.equal(value(row.target,track),0);assignments++;
 }
 // A direct instrument edit rearms pickup, so the next off-position gesture cannot jump.
 const row=recipe.rows[0],track=row.track??2,cmd=['MD_MACRO','MD_MACRO','MD_MACRO','MD_MACRO','MD_LEVEL','MD_CUTOFF','MD_PAN','MD_SEND','MD_DELAY_SEND','MD_REVERB_SEND','MD_DRIFT_POSITION','MD_DRIFT_DEPTH'][row.target];
 command(cmd,row.target<4?row.target:track,500);assert.equal(e.dream_value(203,0),0);midi(70,0);assert.equal(value(row.target,track),500,'off-position CC waits for pickup after direct edit');midi(70,127);assert.equal(value(row.target,track),1000);
}
assert.equal(assignments,18);console.log('PASS four published MIDI recipes,18 actual learned assignments, first-capture isolation, full ranges, pickup and direct-edit rearming, finite WASM output');
