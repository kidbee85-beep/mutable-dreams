// A file import must retain its useful name through export before any bank Save.
import fs from 'node:fs';
import vm from 'node:vm';
import assert from 'node:assert/strict';
const source=fs.readFileSync(new URL('../web/index.html',import.meta.url),'utf8');
const fields={'bank-name':{value:'MY BIOME'},'biome-title':{textContent:'USER BIOME'}};
let rejectImport=false;const bytes=Array(2604).fill(0);bytes[4]=12;bytes.fill(255,620,624);
const c=vm.createContext({page:0,values:{biome:-1,bankName:'OLD ENGINE BANK NAME'},$:id=>fields[id],patchRequest:async(command,patch)=>{if(command==='patch-export')return {bytes};if(rejectImport)throw Error('Rejected by actual import endpoint');return {loaded:true};}});
const start=source.indexOf('async function exportPatch()'),end=source.indexOf("$('export-patch').onclick");
assert.ok(start>=0&&end>start,'Actual export/import function anchors must exist in the web template');
vm.runInContext(source.slice(start,end),c);
async function load(name){c.file=JSON.stringify({format:'mutable-dreams-patch',version:1,name,patch:bytes});return vm.runInContext('importPatch(file)',c);}
async function name(){return (await vm.runInContext('exportPatch()',c)).name;}
await load('Reed Breath Orchard');assert.equal(await name(),'Reed Breath Orchard','Imported User name wins over the generic heading and stale bank state');
assert.equal(c.values.bankName,'OLD ENGINE BANK NAME','No automatic bank edit');
c.page=18;fields['bank-name'].value='My own edited world';assert.equal(await name(),'My own edited world','A name typed before Save is exported');
c.page=0;c.values.biome=-1;bytes.fill(0,620,624);fields['biome-title'].textContent='Velvet Mist';assert.equal(await name(),'Velvet Mist','Factory export follows the loaded factory title');
c.values.biome=0;bytes.fill(255,620,624);fields['biome-title'].textContent='USER BIOME';await load('ABCDEFGHIJKLMNOPQRSTUV abc');assert.equal(fields['bank-name'].value,'ABCDEFGHIJKLMNOPQRSTUV','Do not retain a trailing space at the 23-character boundary');
await load(' Café Garden ');assert.equal(await name(),'Caf Garden');
const previous=fields['bank-name'].value;rejectImport=true;await assert.rejects(()=>load('Do not replace'));assert.equal(fields['bank-name'].value,previous);rejectImport=false;
c.file='{}';await assert.rejects(()=>vm.runInContext('importPatch(file)',c));assert.equal(fields['bank-name'].value,previous);
fields['bank-name'].value=' ';assert.equal(await name(),'USER BIOME','Empty name has an honest fallback');
console.log('PASS imported User name survives export before Save; typed names, factory names, trimmed boundary, ASCII restriction and rejected imports preserve their expected metadata.');
