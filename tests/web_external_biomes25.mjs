// Real packaged-engine import, not a byte-array-only content check.
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import assert from 'node:assert/strict';
import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const directory=process.argv[2];if(!directory)throw Error('Provide the external Biome JSON directory.');
const build=process.env.MD_BUILD_ROOT||path.join(root,'app/build');
let Processor;const messages=[];globalThis.currentTime=0;
globalThis.AudioWorkletProcessor=class{constructor(){this.port={postMessage:m=>messages.push(m)};}};
globalThis.registerProcessor=(_name,p)=>Processor=p;
vm.runInThisContext(fs.readFileSync(path.join(root,'web/app_worklet.js'),'utf8'));
vm.runInThisContext(fs.readFileSync(path.join(root,'web/worklet.js'),'utf8').replace('import "./app_worklet.js";',''));
const f=new Processor();await f.onMessage({type:'load',wasm:fs.readFileSync(path.join(build,'wasm/dreams.wasm')),master:2400,store:{}});
const out=[[new Float32Array(128),new Float32Array(128)]];
function render(n=2){for(let i=0;i<n;i++){currentTime+=128/44100;f.process([],out);}if(messages.length>300)messages.splice(0,200);}
render(1200);
let request=1000;const nameField={value:'KEEP THIS NAME'};
const context=vm.createContext({hardwareDevice:null,$:id=>{assert.equal(id,'bank-name');return nameField;},patchRequest:async(cmd,bytes)=>{
 const id=++request;await f.onMessage({type:'app',cmd,bytes,id});render();
 const m=messages.find(x=>x.type==='patch-result'&&x.id===id);assert(m,'Actual worklet reply');if(m.error)throw Error(m.error);return m;
}});
const source=fs.readFileSync(path.join(root,'web/index.html'),'utf8');
vm.runInContext(source.slice(source.indexOf('async function importPatch(text,stillCurrent='),source.indexOf("$('export-patch').onclick")),context);
async function importFile(text){context.text=text;return vm.runInContext('importPatch(text)',context);}
function snapshot(){return Buffer.from(new Uint8Array(f.mem.buffer,f.ex.dream_patch_data(),2604));}
const rows=[];
for(const file of fs.readdirSync(directory).filter(n=>n.endsWith('.json')&&n!=='catalog.json').sort()){
 await f.onMessage({type:'app',cmd:'command',c:16,t:0,v:0});render();
 const text=fs.readFileSync(path.join(directory,file),'utf8'),p=JSON.parse(text),expected=Buffer.from(p.patch);
 assert.equal(expected.length,2604);assert.equal(expected.readUInt32LE(4),12);assert.equal(expected.readInt32LE(620),-1);
 const shift=f.ex.dream_value(211,0);assert((await importFile(text)).loaded);
 assert.deepEqual(snapshot(),expected,'Actual full 2604-byte import, including edited_mask');
 assert.equal(f.ex.dream_value(211,0),shift,'Import preserves global tempo range');
 assert.equal(nameField.value,p.name.replace(/[^ -~]/g,'').trim().slice(0,23));
 await f.onMessage({type:'app',cmd:'command',c:16,t:0,v:1});render();
 let energy=0,peak=0;const startEvents=Array.from({length:6},(_,i)=>f.ex.dream_value(110,i));
 for(let block=0;block<Math.ceil(44100*60/128);block++){
  render(1);for(const channel of out[0])for(const x of channel){assert(Number.isFinite(x));assert(Math.abs(x)<.999);peak=Math.max(peak,Math.abs(x));energy+=x*x;}
 }
 assert(energy>1e-8,'Audible activity in the actual worklet');
 const events=Array.from({length:6},(_,i)=>f.ex.dream_value(110,i)-startEvents[i]);const muted=Array.from({length:6},(_,i)=>expected.readInt32LE(56+i*88+48)!==0);assert(events.every((n,i)=>muted[i]?n===0:n>0),'Intended active and muted tracks participate correctly');
 await f.onMessage({type:'app',cmd:'command',c:16,t:0,v:0});render();
 // Rendering must not rewrite the musical patch; the actual export replies agree.
 const id=++request;await f.onMessage({type:'app',cmd:'patch-export',id});render();
 assert.deepEqual(Buffer.from(messages.find(x=>x.id===id).bytes),snapshot());
 rows.push({file,name:p.name,bytes:expected.length,seconds:60,peak,energy,events,exactImport:true,nameForUserSave:true});
 console.log('PASS',p.name,'60s real WASM, intended active and muted tracks verified, exact import, name retained');
}
const before=snapshot(),nameBefore=nameField.value;
for(const bad of ['{','{}',JSON.stringify({format:'mutable-dreams-patch',version:1,name:'DO NOT REPLACE',patch:Array(2604).fill(0)})]){
 await assert.rejects(()=>importFile(bad));assert.deepEqual(snapshot(),before);assert.equal(nameField.value,nameBefore,'Rejected imports retain the previous name');
}
if(process.argv[3])fs.writeFileSync(process.argv[3],JSON.stringify({pass:true,rows,invalidImportsPreserveStateAndName:true,scope:'Real current WASM/worklet plus actual JS import helper. Host-rendered, not a device performance or listening result.'},null,2)+'\n');
