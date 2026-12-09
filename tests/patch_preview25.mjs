// Actual file helper + isolated firmware WASM + UI staging/commit contract.
// No MIDI ports or browser audio device are opened by this host test.
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import assert from 'node:assert/strict';
import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const build=process.env.MD_BUILD_ROOT||path.join(root,'app/build');
const wasm=fs.readFileSync(path.join(build,'wasm/dreams.wasm'));
const source=fs.readFileSync(path.join(root,'web/index.html'),'utf8');
let Processor;globalThis.currentTime=0;const messages=[];
globalThis.AudioWorkletProcessor=class{constructor(){this.port={postMessage:m=>messages.push(m)};}};
globalThis.registerProcessor=(_name,p)=>Processor=p;
vm.runInThisContext(fs.readFileSync(path.join(root,'web/app_worklet.js'),'utf8'));
vm.runInThisContext(fs.readFileSync(path.join(root,'web/worklet.js'),'utf8').replace('import "./app_worklet.js";',''));
const live=new Processor();await live.onMessage({type:'load',wasm,master:0,store:{}});
const out=[[new Float32Array(128),new Float32Array(128)]];
function render(n=2){for(let i=0;i<n;i++){currentTime+=128/44100;live.process([],out);}if(messages.length>300)messages.splice(0,200);}
function snapshot(){return Buffer.from(new Uint8Array(live.mem.buffer,live.ex.dream_patch_data(),2604));}
render(1200);
const original=snapshot();let imports=0,request=100,backendDelay=null,backendFailure=null;
let downloadedBlob,downloadClicks=0;
class Element{
 constructor(tag='div'){this.tag=tag;this.children=[];this.value='';this.textContent='';this.dataset={};this.hidden=false;this.disabled=false;this.open=false;this.events={};}
 replaceChildren(...children){this.children=children;}
 append(child){this.children.push(child);}
 addEventListener(type,fn){this.events[type]=fn;}
 click(){downloadClicks++;}
 close(){this.open=false;}
 showModal(){this.open=true;}
}
const fields=new Map();const $=id=>{if(!fields.has(id))fields.set(id,new Element());return fields.get(id);};
$('bank-name').value='KEEP MY CURRENT NAME';$('firmware').textContent=wasm.toString('base64');
const context=vm.createContext({console,WebAssembly,Uint8Array,DataView,Proxy,atob,Error,Blob,URL:{createObjectURL:blob=>{downloadedBlob=blob;return 'blob:test-download';},revokeObjectURL:()=>{}},setTimeout:()=>0,
 $,
 document:{createElement:tag=>new Element(tag)},
 ready:true,playing:0,hardwareDevice:null,hardwareBusy:false,values:{pending:-1,bankPending:-1},
 patchRequest:async(command,bytes)=>{
  assert.equal(command,'patch-import');imports++;
  if(backendDelay)await backendDelay;
  if(backendFailure)throw Error(backendFailure);
  const id=++request;
  await live.onMessage({type:'app',cmd:command,bytes,id});render();
  const reply=messages.find(m=>m.id===id);assert(reply,'Real firmware worklet reply');
  if(reply.error)throw Error(reply.error);return reply;
 }
});
vm.runInContext(fs.readFileSync(path.join(root,'web/patch-preview.js'),'utf8'),context);
const namesLine=source.split('\n').find(line=>line.startsWith('const names='));assert(namesLine);
vm.runInContext(namesLine,context);
const importStart=source.indexOf('async function importPatch(text,stillCurrent='),importEnd=source.indexOf("$('export-patch').onclick",importStart);
vm.runInContext(source.slice(importStart,importEnd),context);
const migrateStart=source.indexOf('let legacyPatchModule;'),migrateEnd=source.indexOf("let bankInfoKey=",migrateStart);
vm.runInContext(source.slice(migrateStart,migrateEnd),context);
const stageStart=source.indexOf('let patchPreview=null,'),stageEnd=source.indexOf('const typingCodes=',stageStart);
const extraCatalog=JSON.parse(fs.readFileSync(path.join(root,'presets/extra-biomes/catalog.json'),'utf8')).biomes;
const extraWorlds=extraCatalog.map(q=>({...q,text:fs.readFileSync(path.join(root,'presets/extra-biomes',q.file),'utf8')}));
vm.runInContext(source.slice(stageStart,stageEnd).replace('__EXTRA_BIOMES__',JSON.stringify(extraWorlds)),context);
const exec=code=>vm.runInContext(code,context);
const patch=(name,bytes=Array.from(original))=>JSON.stringify({format:'mutable-dreams-patch',version:1,name,patch:bytes});
const stage=async(text,name='test.json')=>{context.fileText=text;context.fileName=name;return exec('stagePatchFile(fileText,fileName)');};
const sameLive=()=>assert.deepEqual(snapshot(),original,'Inspection must not touch the live firmware patch');
const checks=[];function pass(label){checks.push(label);console.log('PASS',label);}
assert.equal(extraWorlds.filter(q=>q.kind==='composition').length,6);assert.equal(extraWorlds.filter(q=>q.kind==='variant').length,4);
for(let i=0;i<extraWorlds.length;i++){$('extra-biome').value=String(i);$('extra-biome').onchange();await $('preview-extra-biome').onclick();assert.equal($('patch-preview-title').textContent,extraWorlds[i].name);assert.equal(imports,0);sameLive();$('patch-preview-close').onclick();}pass('All six library compositions and four separate variants inspect without changing the live instrument');
for(let i=0;i<extraWorlds.length;i++){$('extra-biome').value=String(i);$('download-extra-biome').onclick();assert.equal(await downloadedBlob.text(),extraWorlds[i].text);assert.equal(imports,0);sameLive();}assert.equal(downloadClicks,10);pass('Each library download contains the exact source JSON and sends no instrument import');
for(const text of ['{','{}','[]',JSON.stringify({format:'mutable-dreams-patch',version:1,patch:Array(2604).fill(null)}),' '.repeat(65537)])await assert.rejects(()=>stage(text));
assert.equal(imports,0);sameLive();pass('Malformed files and invalid bytes rejected without touching live state');
const invalid=Array.from(original);invalid[56]=255;
await assert.rejects(()=>stage(patch('BAD MODEL',invalid)),/invalid|unsupported/);
assert.equal(imports,0);sameLive();pass('Actual isolated firmware validation rejects an invalid engine before showing a preview');
const valid=patch('  NEW WORLD  ');
await stage(valid);assert.equal($('patch-preview').open,true);assert.equal($('patch-preview-title').textContent,'NEW WORLD');
assert.equal($('patch-preview-tracks').children.length,6);assert.equal(imports,0);sameLive();assert.equal($('bank-name').value,'KEEP MY CURRENT NAME');
assert.equal($('patch-preview-load').disabled,false);pass('Valid file has six inspected tracks and no load or name change before confirmation');
$('patch-preview-cancel').onclick();assert.equal($('patch-preview').open,false);sameLive();assert.equal(imports,0);pass('Cancel keeps the current patch and name');
const frozen=Array.from(original);new DataView(Uint8Array.from(frozen).buffer);frozen[36]=1;frozen[37]=frozen[38]=frozen[39]=0;
await stage(patch('FROZEN WORLD',frozen));assert.equal($('patch-preview-freeze').hidden,false);sameLive();$('patch-preview-close').onclick();pass('Frozen files explain the empty tape without changing Freeze');
// Metadata must match the actual full firmware layout, including latent kit tracks.
const variants=[];
for(let model=0;model<24;model++){
 const p=Array.from(original),bytes=Uint8Array.from(p),d=new DataView(bytes.buffer);
 for(let t=0;t<6;t++){d.setInt32(56+t*88,model,true);d.setInt32(56+t*88+48,t%2,true);}
 context.inspected=Array.from(bytes);
 const normalized=await exec('migratePatchForFM1(inspected,12,true)');context.normalized=normalized;
 const summary=exec('DreamsPatchFile.describe(normalized,names)');
 assert.deepEqual(Array.from(summary.tracks,t=>t.model),Array(6).fill(model));assert.deepEqual(Array.from(summary.tracks,t=>t.muted),[false,true,false,true,false,true]);
 variants.push(model);
}
sameLive();pass('All24 engine IDs and mute offsets match actual validated firmware files');
const kit=Array.from(original);kit[2100]=1;await stage(patch('KIT WORLD',kit));
assert.match($('patch-preview-facts').textContent,/3 synth voices/);assert.match($('patch-preview-tracks').children[3].children[1].textContent,/Lo-Fi kit/);assert.match($('patch-preview-tracks').children[4].children[2].textContent,/stored/);$('patch-preview-close').onclick();pass('Kit preview distinguishes three live synths, kit and retained dormant voices');
context.hardwareDevice={schema:12,grainLfo:false,effectLfo:false};
for(const [target,pattern] of [[7,/Grain Size/],[9,/separate delay/]]){
 const p=Array.from(original);p[2238]=target;await stage(patch('NEW LFO',p));
 assert.equal($('patch-preview-load').disabled,true);assert.match($('patch-preview-compatibility').textContent,pattern);
 await $('patch-preview-load').onclick();assert.equal(imports,0);sameLive();$('patch-preview-close').onclick();
}
pass('Unsupported Grain/effect LFOs are inspected but cannot load into older mocked hardware');
context.hardwareDevice=null;await stage(valid);context.hardwareDevice={schema:12,grainLfo:true,effectLfo:true};exec('refreshPatchPreview()');
assert.equal($('patch-preview').open,false);await $('patch-preview-load').onclick();assert.equal(imports,0);sameLive();pass('Instrument change invalidates a prepared file');
context.hardwareDevice=null;await stage(valid);context.playing=1;exec('refreshPatchPreview()');assert.equal($('patch-preview-load').disabled,true);
await $('patch-preview-load').onclick();assert.equal(imports,0);sameLive();context.playing=0;exec('refreshPatchPreview()');
context.values={pending:3,bankPending:-1};exec('refreshPatchPreview()');assert.equal($('patch-preview-load').disabled,true);context.values={pending:-1,bankPending:-1};exec('refreshPatchPreview()');$('patch-preview-close').onclick();pass('Playback or pending instrument question prevents confirmation without stopping audio automatically');
// Last-file-wins while independent validation is still in flight.
let releaseValidation;context.pauseValidation=new Promise(resolve=>releaseValidation=resolve);
exec('const realMigration=migratePatchForFM1; migratePatchForFM1=async(...args)=>{await pauseValidation;return realMigration(...args);};');
const oldPreview=stage(patch('OLDER FILE'));
context.pauseValidation=Promise.resolve();await stage(patch('LATEST FILE'));
releaseValidation();assert.equal(await oldPreview,false);assert.equal($('patch-preview-title').textContent,'LATEST FILE');exec('migratePatchForFM1=realMigration');$('patch-preview-close').onclick();sameLive();pass('A slow older validation cannot overwrite the latest selected file');
// A failed real import is kept open without changing the user name.
await stage(valid);backendFailure='Simulated stopped-instrument rejection';
await $('patch-preview-load').onclick();assert.equal($('patch-preview').open,true);assert.match($('patch-preview-result').textContent,/rejection/);exec('refreshPatchPreview()');assert.match($('patch-preview-result').textContent,/rejection/);sameLive();assert.equal($('bank-name').value,'KEEP MY CURRENT NAME');backendFailure=null;$('patch-preview-close').onclick();pass('Rejected confirmation keeps preview and previous name');
// Once the explicit load begins, close/Escape cannot pretend to cancel it.
await stage(valid);let finishImport;backendDelay=new Promise(resolve=>finishImport=resolve);
const beforeImports=imports,load=$('patch-preview-load').onclick();await $('patch-preview-load').onclick();
assert.equal(imports,beforeImports+1,'Double click submits exactly once');assert.equal($('patch-preview-cancel').disabled,true);assert.equal($('patch-preview-close').disabled,true);
let prevented=false;$('patch-preview').events.cancel({preventDefault(){prevented=true;}});assert(prevented&&$('patch-preview').open);
finishImport();await load;backendDelay=null;assert.equal($('patch-preview').open,false);assert.equal($('bank-name').value,'NEW WORLD');assert.equal(imports,beforeImports+1);pass('Explicit confirmation imports once through the actual worklet; Escape cannot fake mid-upload cancellation');
// Hotplug can dismiss an in-flight load; completion must remain visible and keep the new name.
for(const failure of [null,'Simulated unplugged upload']){
 await stage(valid);let finish;backendDelay=new Promise(resolve=>finish=resolve);backendFailure=failure;
 const loading=$('patch-preview-load').onclick();exec('dismissPatchPreview()');$('bank-name').value='NEW INSTRUMENT';
 context.hardwareDevice={schema:12,grainLfo:true,effectLfo:true};finish();await loading;
 assert.equal($('bank-name').value,'NEW INSTRUMENT');assert.match($('patch-status').textContent,/previous instrument/);
 if(failure)assert.match($('patch-status').textContent,/unplugged upload/);
 backendDelay=null;backendFailure=null;context.hardwareDevice=null;
}
pass('Dismissed in-flight success and failure preserve the new instrument name and show the result');
context.values.edited=1;await stage(valid);assert.equal($('patch-preview-edited').hidden,false);context.values.edited=0;exec('refreshPatchPreview()');assert.equal($('patch-preview-edited').hidden,true);$('patch-preview-close').onclick();pass('Live unsaved-edit flag is visible without a patch read');
// A failed independent WASM compilation must be retryable without reloading the page.
exec('legacyPatchModule=undefined');const realCompile=WebAssembly.compile;let failedCompile=true;
WebAssembly.compile=(...args)=>{if(failedCompile){failedCompile=false;return Promise.reject(Error('Simulated compiler allocation failure'));}return realCompile(...args);};
try{await assert.rejects(()=>stage(valid),/allocation failure/);await stage(valid);}finally{WebAssembly.compile=realCompile;}
$('patch-preview-close').onclick();pass('A failed cached WASM compile resets and the next file can be inspected');
// Existing internal direct import still accepts old files and rejects corruption.
context.oldText=JSON.stringify({format:'mutable-dreams-patch',version:1,name:'LEGACY',patch:Array.from(original.subarray(0,2356),((v,i)=>i===4?10:v))});
await exec('importPatch(oldText)');assert.equal($('bank-name').value,'LEGACY');pass('Existing legacy internal import path still runs through the actual firmware');
const report={pass:true,checks,modelsInspected:variants.length,scope:'Actual isolated and live WASM firmware instances, actual JS import/staging code, lightweight DOM adapter and mocked hardware capabilities. No real FM-1 ports; browser layout/accessibility is a separate manual CUA check.'};
if(process.argv[2])fs.writeFileSync(process.argv[2],JSON.stringify(report,null,2)+'\n');
