// Local catalogue filtering and the real option-rendering helper: no MIDI, audio or storage writes.
import fs from 'node:fs';import vm from 'node:vm';import assert from 'node:assert/strict';
const root=new URL('../',import.meta.url),page=fs.readFileSync(new URL('web/index.html',root),'utf8'),catalog=JSON.parse(fs.readFileSync(new URL('presets/catalog.json',root),'utf8'));
const names=JSON.parse(page.match(/const names=(\[[^;]+\]);/)[1].replaceAll("'",'"'));
class Element{constructor(tag='div'){this.tagName=tag;this.children=[];this.dataset={};this.value='';this.textContent='';this.disabled=false;}append(...c){this.children.push(...c);}replaceChildren(...c){this.children=[...c];}addEventListener(){}focus(){}}
const input=new Element('input'),result=new Element('output'),clear=new Element('button'),selects=Array.from({length:6},()=>new Element('select'));
const map=new Map([['tone-search',input],['tone-results',result],['tone-search-clear',clear]]),before=JSON.stringify(catalog);
const context=vm.createContext({CATALOG:catalog,names,hardwareDevice:null,values:{tones:[0,65,69,71,75,663]},document:{createElement:tag=>new Element(tag),querySelectorAll:()=>selects},$:id=>map.get(id),cmd(){throw Error('Searching sent an instrument command');},post(){throw Error('Searching posted an engine/MIDI event');}});
vm.runInContext(fs.readFileSync(new URL('web/tone-filter.js',root),'utf8')+'\nglobalThis.filter=DreamsToneFilter;',context);
vm.runInContext(page.slice(page.indexOf('function updateToneSelect('),page.indexOf('function showChangeGuard(')),context);
const f=context.filter;assert.equal(f.choose(catalog.tones,names).matches.length,664);
for(const query of ['flute','FELT','rings modal','copper','reed','[','<img onerror=alert(1)>',' '.repeat(1000)]){
 const q=f.choose(catalog.tones,names,query);assert.equal(q.total,664);assert.equal(new Set(q.matches.map(t=>t.id)).size,q.matches.length);
 if(query==='rings modal'){assert(q.matches.length>0);assert(q.matches.every(t=>t.model===5));}
 if(query==='flute'){assert(q.matches.length>0);assert(q.matches.every(t=>(t.name+' '+names[t.model]).toLowerCase().includes('flute')));}
 if(query==='FELT')assert(q.matches.some(t=>t.model===20));
}
assert.equal(f.choose(catalog.tones,names,'',16).matches.length,16);assert(f.choose(catalog.tones,names,'',16).matches.every(t=>t.id<16));assert.equal(f.choose(catalog.tones,names,'',0).matches.length,0);
const options=s=>s.children.flatMap(x=>x.tagName==='optgroup'?x.children:[x]);
for(const query of ['flute','no-matching-preset-xyz','reed','']){
 input.value=query;vm.runInContext('refreshToneChoices()',context);
 for(const [i,s] of selects.entries()){const id=context.values.tones[i];assert.equal(s.value,String(id));assert(options(s).some(o=>o.value===String(id)));assert.equal(options(s).filter(o=>o.value===String(id)).length,1,'current sound appears once');}
 if(query==='no-matching-preset-xyz'){assert(result.textContent.includes('No matches'));assert(selects.every(s=>options(s).length===2));}
}
// A different incoming Biome still retains its current sound outside an active filter.
input.value='flute';context.values.tones=[630,631,632,633,634,635];vm.runInContext('refreshToneChoices()',context);assert.deepEqual(selects.map(s=>s.value),context.values.tones.map(String));
// Older device tone count is respected; do not offer incompatible current IDs.
context.hardwareDevice={tones:16};context.values.tones=[0,1,2,3,4,5];input.value='';vm.runInContext('refreshToneChoices()',context);assert(selects.every(s=>options(s).length===17));assert(result.textContent.includes('16 of 16'));
assert.equal(JSON.stringify(catalog),before,'catalogue data is not changed');
assert(page.includes('maxlength="80"')&&page.includes('aria-describedby="tone-results"'));assert(fs.readFileSync(new URL('tools/package_web.py',root),'utf8').includes("replace('__TONE_FILTER__'"));
console.log('PASS664-tone name/engine search, current-sound retention, empty/malformed query, new Biome state, older device limits, accessible markup, unchanged catalogue and zero instrument events');
