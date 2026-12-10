// Actual shipped SEL labelling follows the native pending-load precedence.
import fs from 'node:fs';import vm from 'node:vm';import assert from 'node:assert/strict';
const html=fs.readFileSync(new URL('../web/index.html',import.meta.url),'utf8');
const b={textContent:'',classList:{active:false,toggle(_n,v){this.active=v;},remove(){this.active=false;}}};
const c=vm.createContext({$:()=>b,page:47,active:0,hardwareDevice:null,values:{pending:-1,bankPending:-1,raw:[1],muted:[0],fill:0}});
vm.runInContext(html.slice(html.indexOf('function updateFillButton('),html.indexOf('function syncPhraseControls(')),c);
function update(){vm.runInContext('updateSelectButton()',c);}
update();assert.equal(b.textContent,'SEL · Release Room Hold');assert.equal(b.classList.active,true);
for(const field of ['pending','bankPending']){
 c.values[field]=0;update();assert.equal(b.textContent,'SEL · Discard and load');assert.equal(b.classList.active,false);
 c.values[field]=-1;update();assert.equal(b.textContent,'SEL · Release Room Hold');assert.equal(b.classList.active,true);
}
c.values.raw=[0];update();assert.equal(b.classList.active,false);
c.page=42;c.values.fill=2;update();assert.equal(b.textContent,'SEL · Cancel next fill');assert.equal(b.classList.active,true);
c.values.pending=4;update();assert.equal(b.textContent,'SEL · Discard and load');assert.equal(b.classList.active,false);
c.values.pending=-1;update();assert.equal(b.textContent,'SEL · Cancel next fill');
c.page=11;update();assert.equal(b.textContent,'SEL · Invert display');c.hardwareDevice={displayPolarity:false};update();assert.equal(b.textContent,'SEL · Mute track');
c.page=18;c.hardwareDevice=null;update();assert.equal(b.textContent,'SEL · Bank confirmation');assert.equal(b.classList.active,false);
c.hardwareDevice={bankDialogs:false};update();assert.equal(b.textContent,'SEL · Mute track');
c.hardwareDevice={bankDialogs:true};update();assert.equal(b.textContent,'SEL · Bank confirmation');
c.values.bankPending=3;update();assert.equal(b.textContent,'SEL · Discard and load');c.values.bankPending=-1;update();assert.equal(b.textContent,'SEL · Bank confirmation');
assert.match(html,/function macroUI\([\s\S]*?updateSelectButton\(\)/);
assert.match(html,/function receiveEngine\([\s\S]*?updateSelectButton\(\)/);
console.log('PASS actual SEL action labels: Hold/release, pending factory/user load without page change, cancel return, Fill, old-device polarity guard');
