// Compare actual WASM factory recall against an independently frozen native reference.
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import assert from 'node:assert/strict';
import crypto from 'node:crypto';
import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const [wasmPath,referencePath,outPath]=process.argv.slice(2);
assert.ok(wasmPath&&referencePath&&outPath,'Provide WASM, frozen factory reference and report paths');
const digest=b=>crypto.createHash('sha256').update(b).digest('hex');
const reference=fs.readFileSync(referencePath),wasm=fs.readFileSync(wasmPath);
assert.equal(reference.length,312*2604);
assert.equal(digest(reference),'cd502b3d4751b07437ecbc8761abe39a572b4ad38856fca315bf419a7994759b');
const header=fs.readFileSync(path.join(root,'app/dsp/dreams.h'),'utf8');
const fields=header.match(/enum \{([^}]*MD_COMMAND_COUNT[^}]*)\}/s);assert.ok(fields);
const command={};let number=-1;
for(const item of fields[1].split(',')){
 const [name,value]=item.trim().split('=');if(!name)continue;
 number=value===undefined?number+1:Number(value.trim());assert.ok(Number.isInteger(number));command[name.trim()]=number;
}
let Processor;const messages=[];globalThis.currentTime=0;
globalThis.AudioWorkletProcessor=class{constructor(){this.port={postMessage:m=>messages.push(m)};}};
globalThis.registerProcessor=(_name,p)=>Processor=p;
vm.runInThisContext(fs.readFileSync(path.join(root,'web/app_worklet.js'),'utf8'));
vm.runInThisContext(fs.readFileSync(path.join(root,'web/worklet.js'),'utf8').replace('import "./app_worklet.js";',''));
const f=new Processor();await f.onMessage({type:'load',wasm,master:2400,store:{}});
assert.ok(messages.some(m=>m.type==='ready'));
const stereo=[[new Float32Array(128),new Float32Array(128)]];
function render(n=4){for(let i=0;i<n;i++){currentTime+=128/44100;f.process([],stereo);}if(messages.length>300)messages.splice(0,200);}
render(1200);assert.equal(f.ex.dream_patch_size(),2604);
f.ex.dream_command(command.MD_PLAY,0,0);render();
const rows=[];
for(const order of ['ascending','permuted131'])for(let i=0;i<312;i++){
 const id=order==='ascending'?i:(i*131)%312;
 f.ex.dream_command(command.MD_SCENE,0,id);render();
 if(f.ex.dream_value(117,0)>=0){assert.equal(f.ex.dream_value(117,0),id);f.ex.dream_command(command.MD_SCENE_CONFIRM,0,1);render();}
 assert.equal(f.ex.dream_value(command.MD_SCENE,0),id);
 const got=Buffer.from(new Uint8Array(f.mem.buffer,f.ex.dream_patch_data(),2604));
 const want=reference.subarray(id*2604,(id+1)*2604);
 assert.deepEqual(got,want,`Actual WASM factory bytes for ${order} Biome ${id}`);
 rows.push({order,biome:id,sha256:digest(got)});
}
const report={pass:true,recalls:rows.length,biomes:312,patch_bytes:2604,reference_sha256:digest(reference),wasm_sha256:digest(wasm),rows,scope:'Actual compiled WASM through existing audio worklet; all patch bytes exact in two orders. No FM-1 CPU, stack, timing or listening claim.'};
fs.writeFileSync(outPath,JSON.stringify(report,null,2)+'\n');
console.log('PASS 624 actual WASM factory recalls, all312 complete patches byte-exact in two orders');
