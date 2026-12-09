// SPDX-License-Identifier: MIT OR GPL-3.0-only
// File inspection has no connection to the live instrument. Its caller validates
// and migrates a copy in a separate firmware WASM instance before describing it.
(()=>{
 const sizes=[652,1292,2100,2220,2288,2356,2604];
 const cleanName=name=>typeof name==='string'?name.replace(/[^ -~]/g,'').trim().slice(0,23).trim():'';
 function parse(text){
  if(typeof text!=='string'||text.length>65536)throw Error('This file is too large to be a Mutable Dreams patch.');
  let p;try{p=JSON.parse(text);}catch{throw Error('This is not a readable patch file.');}
  if(p?.format!=='mutable-dreams-patch'||p.version!==1||!Array.isArray(p.patch)||!sizes.includes(p.patch.length)||p.patch.some(v=>!Number.isInteger(v)||v<0||v>255))throw Error('Choose a Mutable Dreams patch exported by this editor.');
  return {name:cleanName(p.name),bytes:p.patch.slice()};
 }
 function describe(bytes,engineNames){
  if(!Array.isArray(bytes)||bytes.length!==2604||bytes.some(v=>!Number.isInteger(v)||v<0||v>255))throw Error('The patch could not be inspected.');
  const data=new DataView(Uint8Array.from(bytes).buffer),get=off=>data.getInt32(off,true);
  if(data.getUint32(0,true)!==0x4d445231||get(4)!==12)throw Error('The patch needs a supported firmware format.');
  const kit=!!bytes[2100],tracks=[];
  for(let i=0;i<6;i++){
   const off=56+i*88,model=get(off);
   tracks.push({number:i+1,model,engine:engineNames?.[model]||'Unknown voice',muted:!!get(off+48),stored:kit&&i>=3,kit:kit&&i===3,sequence:!!bytes[1292+i*132],length:bytes[1293+i*132]});
  }
  const targets=[...bytes.slice(2238,2244),...bytes.slice(2252,2258)];
  let stepRules=false;
  for(let i=0;i<6;i++)for(let j=0;j<32;j++){const off=1292+i*132+4+j*4;if((bytes[off+2]&128)||(bytes[off+3]&128))stepRules=true;}
  return {tempo:get(28),freeze:!!get(36),kit,tracks,echoWow:bytes[2251],grainLfo:targets.some(v=>v>=7&&v<=8),effectLfo:targets.some(v=>v>=9),stepRules};
 }
 function compatibility(summary,sourceVersion,device){
  if(!device)return {ok:true,label:'Browser instrument',note:'Validated with this development engine. The stored tempo is used unless an external clock or TEMPO RANGE changes the speed.'};
  let reason='';
  if(summary.echoWow&&!device.echoWow)reason='This world uses Echo Wow. Update the FM-1 before loading it.';
  else if(summary.effectLfo&&!device.effectLfo)reason='This world uses separate delay or reverb LFO targets. Update the FM-1 before loading it.';
  else if(summary.grainLfo&&!device.grainLfo)reason='This world uses Grain Size or Grain Position LFO targets. Update the FM-1 before loading it.';
  else if(device.schema<12&&sourceVersion>=12)reason='This file needs a newer Mutable Dreams firmware on the FM-1.';
  return {ok:!reason,label:'Connected FM-1',note:reason||'The FM-1 checks the patch again when you load it. Your current MIDI and clock settings remain separate.'};
 }
 globalThis.DreamsPatchFile=Object.freeze({parse,describe,compatibility});
})();
