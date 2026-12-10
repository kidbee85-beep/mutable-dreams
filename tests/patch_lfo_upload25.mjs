// Actual upload entry: unsupported LFO files must send no staging command.
import fs from 'node:fs';import path from 'node:path';import vm from 'node:vm';import assert from 'node:assert/strict';import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const page=fs.readFileSync(process.argv[2]||path.join(root,'web/index.html'),'utf8');
function editor(text){const at=text.indexOf('class Device{'),start=text.lastIndexOf('(()=>{',at),end=text.indexOf('})();',text.indexOf('globalThis.DreamsDevice='))+5;assert(at>0&&start>=0&&end>start);return text.slice(start,end);}
const implementations=[['module',fs.readFileSync(path.join(root,'web/device-editor.js'),'utf8')],['actual page',editor(page)]];
const input=JSON.parse(fs.readFileSync(process.argv[3],'utf8')).patch;assert.equal(input.length,2604);
let checks=0;
for(const [name,source] of implementations){
 const c=vm.createContext({setTimeout,clearTimeout});vm.runInContext(fs.readFileSync(path.join(root,'web/device-backup.js'),'utf8'),c);vm.runInContext(source,c);
 for(const field of [2238,2252])for(const target of [6,7,8,9,10])for(const grain of [false,true])for(const effect of [false,true]){
  const d=new c.DreamsDevice.Device({lost:false},'FM-1_710020500');d.schema=12;d.grainLfo=grain;d.effectLfo=effect;let calls=[];
  d._call=async(command)=>{calls.push(command);return command===11?[4]:[];};
  const bytes=[...input];bytes[field]=target;
  const supported=(target<7)||(target<=8?grain:effect);
  if(supported){await d.upload(bytes);assert.equal(calls[0],11);assert.equal(calls.at(-1),13);assert.equal(calls.filter(v=>v===13).length,1);}
  else{await assert.rejects(()=>d.upload(bytes),/LFO targets/);assert.deepEqual(calls,[],'No staging/upload packets for unsupported file');}
  checks++;
 }
 console.log('PASS',name,'both LFO fields, targets6..10, all4 capability combinations, rejected before first staging request');
}
console.log('PASS',checks,'actual upload capability cases; mocked transport, no FM-1 connection');
