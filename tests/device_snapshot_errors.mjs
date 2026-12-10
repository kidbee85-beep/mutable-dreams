import fs from 'node:fs';
import vm from 'node:vm';
import path from 'node:path';
import assert from 'node:assert/strict';
const root=path.resolve(path.dirname(new URL(import.meta.url).pathname),'..');
const source=fs.readFileSync(root+'/web/device-editor.js','utf8');
function editor(text){
 const start=text.lastIndexOf('(()=>{',text.indexOf('class Device{'));
 const end=text.indexOf('})();',text.indexOf('globalThis.DreamsDevice='))+5;
 assert(start>=0&&end>start,'Actual Device implementation must be present');
 return text.slice(start,end);
}
const template=fs.readFileSync(root+'/web/index.html','utf8');
const versions=[['module',source],['template',editor(template)]];
if(process.argv[2])versions.push(['packaged HTML',editor(fs.readFileSync(process.argv[2],'utf8'))]);
// The only allowed historical difference is the older capability error wording.
// Compare the entire actual class so capability/upload guards cannot drift silently.
const normalize=text=>editor(text).replace('This FM-1 needs the matching private Mutable Dreams 2.0 firmware.','This FM-1 needs a compatible Mutable Dreams firmware.');
for(const [label,text] of versions)assert.equal(normalize(text),normalize(source),'Complete Device class differs: '+label);

// Check the method itself without hiding unrelated pre-existing template differences.
const callMethod=text=>text.slice(text.indexOf(' async _call('),text.indexOf(' call(c,p=[]){'));
assert.equal(callMethod(source),callMethod(versions[1][1]));
const patch=Array.from({length:2604},(_,i)=>(i*31+173)&255);
for(const [label,implementation] of versions){
 const context=vm.createContext({setTimeout,clearTimeout});
 vm.runInContext(fs.readFileSync(root+'/web/device-backup.js','utf8'),context);
 vm.runInContext(implementation,context);
 const {Device,pack}=context.DreamsDevice,{PB}=context.DreamsBackup;
 const le=n=>[n&255,n>>>8&255,n>>>16&255,n>>>24&255];
 const link={q:[],log:[],generation:0,failRead:true,lost:false,
  send(p){
   this.log.push(p);const c=p[4];let status=0,data=[];
   if(c===8){this.generation++;data=[2604,PB.crc32(patch),this.generation].flatMap(le);}
   else if(c===5){
    const off=p[6]|p[7]<<7;assert.equal(p[8],this.generation);
    if(this.failRead&&off===224){this.failRead=false;status=3;}
    else data=patch.slice(off,off+224);
   }else if(c===6||c===15)status=3;
   else throw Error('Unexpected request '+c);
   this.q.push([...p.slice(0,6),status,...pack(data),0xf7]);return true;
  },async read(){return this.q.shift();}
 };
 const d=new Device(link,'FM-1_710020500');
 let returned=false;
 await assert.rejects(async()=>{await d.snapshot();returned=true;},e=>e.status===3&&e.code==='snapshot-invalidated'&&/export again/i.test(e.message)&&!/slot.*empty/i.test(e.message));
 await d.tail;
 assert.equal(returned,false,'Failed export must never resolve to partial bytes');
 assert.equal(d.pending,0,'Transfer queue must be reusable');
 assert.deepEqual(link.log.filter(p=>p[4]===5).map(p=>p[6]|p[7]<<7),[0,224],'Invalidation must neither retry nor read more chunks');
 const before=link.log.length;
 assert.deepEqual(Array.from(await d.snapshot()),patch,'A fresh export must obtain a full coherent CRC-checked snapshot');
 assert.equal(link.log[before][4],8);assert.equal(link.generation,2);
 for(const c of [6,15])await assert.rejects(()=>d.call(c),e=>e.status===3&&e.code===undefined&&e.message==='This user slot is empty.');
 const page=label==='packaged HTML'?fs.readFileSync(process.argv[2],'utf8'):template;
 const fields={'export-patch':{},'patch-status':{},'bank-name':{value:'MY BIOME'},'biome-title':{textContent:'Test world'}};
 let downloads=0,blobs=[];
 Object.assign(context,{page:0,$:id=>fields[id],patchRequest:async()=>({bytes:await d.snapshot()}),
  Blob:class {constructor(parts){this.parts=parts;}},
  URL:{createObjectURL(blob){blobs.push(blob);return 'blob:test';},revokeObjectURL(){}},
  document:{createElement(tag){assert.equal(tag,'a');return {click(){downloads++;}};}},
  setTimeout:fn=>{queueMicrotask(fn);return 0;}
 });
 const exportFunction=page.split('\n').find(line=>line.startsWith('async function exportPatch()'));
 const exportClick=page.split('\n').find(line=>line.startsWith("$('export-patch').onclick=async()=>"));
 assert(exportFunction&&exportClick,'Actual file-export UI must be tested');
 vm.runInContext(exportFunction+'\n'+exportClick,context);
 link.failRead=true;
 await fields['export-patch'].onclick();
 assert.equal(downloads,0);assert.equal(blobs.length,0,'No file or Blob may be created after invalidation');
 assert.match(fields['patch-status'].textContent,/export again/i);
 await fields['export-patch'].onclick();
 assert.equal(downloads,1);assert.equal(blobs.length,1);
 assert.deepEqual(JSON.parse(blobs[0].parts[0]).patch,patch,'Fresh UI export downloads the complete patch');
 console.log('PASS '+label+': mid-transfer invalidation, no partial result/retry, fresh export recovery, real empty slots retained, actual file UI saves nothing on failure and recovers.');
}
