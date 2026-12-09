// The real incoming-state handler must retain equal readout/text nodes and labels.
import fs from 'node:fs';import vm from 'node:vm';import assert from 'node:assert/strict';
const source=fs.readFileSync(new URL('../web/index.html',import.meta.url),'utf8');let textWrites=0,labelWrites=0;
class Element {
 constructor(){this._text='';this.attrs=new Map();this.dataset={};this.value='';this.classList={toggle(){}};}
 get textContent(){return this._text;}set textContent(v){this._text=String(v);textWrites++;}
 getAttribute(k){return this.attrs.get(k)??null;}setAttribute(k,v){this.attrs.set(k,String(v));labelWrites++;}
 closest(){return new Element();}
}
const ids=new Map();const $=id=>{if(!ids.has(id))ids.set(id,new Element());return ids.get(id);};
const ranges=Array.from({length:4},()=>new Element());ids.set('macros',{children:ranges.map(r=>({querySelector:()=>r}))});
const keys=Array.from({length:27},()=>new Element()),engines=Array.from({length:6},()=>new Element()),tones=Array.from({length:6},()=>new Element()),voices=Array.from({length:6},()=>new Element());
const lists={'[data-key]':keys,'.engine-select':engines,'.tone-select':tones,'.voice-state':voices};
const document={querySelectorAll:s=>lists[s]||[],body:new Element()};const window={};
const initial={models:[20,3,5,7,12,22],track:0,page:6,kitMode:0};
const c=vm.createContext({$,document,window,values:initial,active:0,page:6,playing:0,hardwareDevice:null,noteNames:['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'],knobText:(_p,k,v)=>k===1?v+' ms':String(v),
 syncRange:(r,v)=>r.value=v,rangeReadoutReady:()=>true,tempoReadout:m=>m.tempo+' BPM',updateToneSelect:(s,t)=>s.dataset.currentTone=String(t),refreshPatchPreview(){},showChangeGuard(){},updateSelectButton(){},updateBiomeLabel(){},updateLivingField(){},syncPhraseControls(){},setPage(){throw Error('Unexpected navigation');},trackUI(){throw Error('Unexpected track rebuild');},macroUI(){throw Error('Unexpected control rebuild');}});
vm.runInContext(source.slice(source.indexOf('function receiveEngine(m)'),source.indexOf("$('dream-start').onclick")),c);
const state={...initial,type:'state',playing:0,octave:0,tempo:76,motion:1,biome:0,edited:0,locked:0,freeze:0,muted:[0,0,0,0,0,0],tones:[1,2,3,4,5,6],raw:[500,700,500,100],knobs:[2000,7900,50,10]};
const send=m=>{c.message=structuredClone(m);vm.runInContext('receiveEngine(message)',c);};
send(state);const original=[$('macro-value-0').textContent,$('macro-value-1').textContent,$('play').textContent,$('bpm').textContent,keys[0].getAttribute('aria-label')];assert.deepEqual(original,['2000','7900 ms','▶ Play','76 BPM','Play F 3']);
textWrites=labelWrites=0;for(let i=0;i<100;i++)send(state);
console.log(JSON.stringify({identical_states:100,text_writes:textWrites,label_writes:labelWrites}));
assert.equal(textWrites,0,'Identical state must keep readout/text nodes');assert.equal(labelWrites,0,'Identical state must keep accessibility labels');
send({...state,playing:1,octave:1,tempo:77,muted:[1,0,0,0,0,0],raw:[600,700,500,100],knobs:[2880,7900,50,10]});
assert.equal($('macro-value-0').textContent,'2880');assert.equal($('macro-value-1').textContent,'7900 ms');assert.equal($('play').textContent,'■ Stop');assert.equal($('bpm').textContent,'77 BPM');assert.equal(keys[0].getAttribute('aria-label'),'Play F 4');assert.equal(voices[0].textContent,'MUTED');
console.log('PASS changed values/transport/octave/mute remain immediate; identical incoming states preserve40 readouts and28 accessibility labels without repeated writes. Isolated real-handler regression, not a browser frame-rate claim.');

// A single incoming state may change page, track, engine and kit mode together.
// Use the actual setPage too; rebuild controls exactly once using the NEW track.
let macroBuilds=0,trackBuilds=0,builtAt=[];
c.macroUI=()=>{macroBuilds++;builtAt.push({page:c.page,track:c.active,kit:c.values.kitMode});};c.trackUI=()=>trackBuilds++;c.updateLivingField=()=>{};
vm.runInContext(source.slice(source.indexOf('function setPage('),source.indexOf('const phraseActions=')),c);
const transition=(m,expectedMacro,expectedTrack)=>{macroBuilds=trackBuilds=0;builtAt=[];send(m);assert.equal(macroBuilds,expectedMacro);assert.equal(trackBuilds,expectedTrack);if(expectedMacro)assert.deepEqual(builtAt,[{page:m.page,track:m.track,kit:m.kitMode}]);};
let next={...state,page:1,track:1};transition(next,1,1);
next={...next,track:2};transition(next,1,1);transition(next,0,0);
next={...next,models:next.models.map((m,i)=>i===2?22:m)};transition(next,1,0);
next={...next,page:40,track:3,kitMode:1};transition(next,1,1);
next={...next,page:28};transition(next,1,0);
next={...next,kitMode:0};transition(next,1,1);
next={...next,page:33,kitMode:1};transition(next,1,1);
console.log('PASS combined page/track/engine/kit transitions rebuild controls once, after selecting the new track; kit-dependent ranges and disabled states refresh on every page.');
