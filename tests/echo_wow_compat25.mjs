// Exercise the actual Device class and file descriptor before any upload packet.
// Transport is mocked; this is not a hardware test.
import fs from 'node:fs';import path from 'node:path';import vm from 'node:vm';import assert from 'node:assert/strict';import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const html=fs.readFileSync(process.argv[2]||path.join(root,'web/index.html'),'utf8');
const at=html.indexOf('class Device{'),start=html.lastIndexOf('(()=>{',at),end=html.indexOf('})();',html.indexOf('globalThis.DreamsDevice='))+5;assert(start>=0&&end>at);
const sources=[['module',fs.readFileSync(path.join(root,'web/device-editor.js'),'utf8')],['page',html.slice(start,end)]];
const neutral=JSON.parse(fs.readFileSync(path.join(root,'presets/extra-biomes/Pearl-Glass-Lattice.json'),'utf8')).patch;
assert.equal(neutral.length,2604);assert.equal(neutral[2251],0);
let cases=0;
for(const [name,source] of sources){
 const c=vm.createContext({setTimeout,clearTimeout});vm.runInContext(fs.readFileSync(path.join(root,'web/device-backup.js'),'utf8'),c);vm.runInContext(source,c);vm.runInContext(fs.readFileSync(path.join(root,'web/patch-preview.js'),'utf8'),c);
 const {Device}=c.DreamsDevice;const PB=c.DreamsBackup.PB;const le=n=>[n&255,n>>>8&255,n>>>16&255,n>>>24&255];
 const saved={call:Device.prototype.call,remote:Device.prototype.remote,find:PB.find};
 try{
  Device.prototype.call=async function(cmd){this.link.calls.push(cmd);if(cmd===7)return Uint8Array.from([1,12,2604,45,16,64,664,312].flatMap(le));if(cmd===21){if(this.link.features===undefined){const e=Error('Unsupported feature query');e.status=1;throw e;}return Uint8Array.from(le(this.link.features));}throw Error('Unexpected request');};
  Device.prototype.remote=async()=>{};
  for(const features of [undefined,0,31,63,64,127]){
   const link={features,calls:[],close(){this.closed=true;}};PB.find=async()=>({link,id:'FM-1_710020500'});
   const d=await Device.connect({});assert.equal(d.echoWow,!!(features&64));assert.deepEqual(link.calls,[7,21]);cases++;
  }
 }finally{Device.prototype.call=saved.call;Device.prototype.remote=saved.remote;PB.find=saved.find;}
 for(const echo of [false,true])for(const amount of [0,1,25,100,101,255]){
  const d=new Device({lost:false},'FM-1_710020500');Object.assign(d,{schema:12,grainLfo:true,effectLfo:true,echoWow:echo});
  const sent=[];d._call=async(cmd)=>{sent.push(cmd);return cmd===11?[7]:[];};const bytes=neutral.slice();bytes[2251]=amount;const before=JSON.stringify(bytes);
  if(amount>100||(!echo&&amount)){await assert.rejects(()=>d.upload(bytes),/Echo Wow/);assert.deepEqual(sent,[],'No begin/upload/commit/abort request for incompatible file');}
  else{await d.upload(bytes);assert.equal(sent[0],11);assert.equal(sent.at(-1),13);assert.equal(sent.filter(x=>x===13).length,1);}
  assert.equal(JSON.stringify(bytes),before,'Never silently strip an effect for older hardware');cases++;
 }
 for(const echo of [false,true]){
  const d=new Device({lost:false},'FM-1_710020500');Object.assign(d,{schema:12,echoWow:echo,phraseExpression:true});const sent=[];d._call=async(cmd,p)=>{sent.push([cmd,p]);return [];};
  if(echo){await d.command(163,0,100);assert.equal(sent[0][0],16);assert.deepEqual(Array.from(sent[0][1]),[35,1,0,100,64]);}
  else{assert.throws(()=>d.command(163,0,100),/does not support Echo Wow/);assert.deepEqual(sent,[]);}cases++;
 }
 for(const amount of [0,25,100]){
  const bytes=neutral.slice();bytes[2251]=amount;const s=c.DreamsPatchFile.describe(bytes,[]);assert.equal(s.echoWow,amount);
  for(const device of [null,{schema:12,grainLfo:true,effectLfo:true,echoWow:false},{schema:12,grainLfo:true,effectLfo:true,echoWow:true}]){
   const res=c.DreamsPatchFile.compatibility(s,12,device);assert.equal(res.ok,!amount||!device||!!device.echoWow);if(!res.ok)assert.match(res.note,/Echo Wow/);cases++;
  }
 }
 console.log('PASS',name,'capability discovery, old device guard, boundaries, control and file preview');
}
console.log('PASS',cases,'Echo Wow compatibility cases; no real ports');
