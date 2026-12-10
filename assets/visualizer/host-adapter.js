/* Mutable Dreams visual-only host adapter — Kid Bunka, Codex & Claude review.
 * Original creature renderer: Sarmiento / Funkelectric. Adapted with permission; see NOTICE.txt.
 * Never owns audio routing, MIDI ports, device commands, monitoring or demo sound.
 */
const clamp=(v,lo=0,hi=1)=>Math.max(lo,Math.min(hi,Number.isFinite(v)?v:0));
export function attachVisualizer(root,getSignal){
 const q=s=>root.querySelector(s),toggle=q('[data-viz-toggle]'),panel=q('[data-viz-panel]'),canvas=q('canvas'),status=q('[data-viz-status]'),pause=q('[data-viz-pause]');
 if(!toggle||!panel||!canvas||!status||!pause||!q('[data-viz-species]')||!q('[data-viz-fx]'))return {open(){},close(){},refresh(){},stats:{unavailable:true}};
 const media=matchMedia('(prefers-reduced-motion: reduce)');
 let failure='',rebase=true,refreshKey='',renderer=null,opened=false,loading=false,paused=false,visible=true,generation=0,raf=0,last=0,lastFrame=0,phase=0,ro=null,io=null,mo=null,analyser=null,fft=null,wave=null,previousEnergy=0;
 let noteTrack=-1,noteCount=-1;
 const tracks=new Float32Array(6),samples=[];
 const metrics={frames:0,meanMs:0,maxMs:0,errors:0,source:'none',notes:0};
 const signal=()=>{try{return getSignal()||{};}catch(error){return {};}};
 const still=()=>paused||media.matches||signal().state?.motion===0;
 const publish=()=>{root.dataset.visualizerStats=JSON.stringify({...metrics,opened,loading,paused,rafPending:!!raf,observers:!!ro,analyserAttached:!!analyser,canvas:[canvas.width,canvas.height]});};
 function stop(){if(raf)cancelAnimationFrame(raf);raf=0;last=lastFrame=0;}
 function describe(){pause.setAttribute('aria-pressed',String(paused));pause.disabled=media.matches||signal().state?.motion===0;const message=failure|| (loading?'Opening the garden…':!opened?'Visualizer off. Your instrument keeps playing.':media.matches?'Still · Reduced Motion':signal().state?.motion===0?'Still · instrument motion is off':paused?'Still · drawing paused':metrics.source==='browser'?'Living · browser mix analysis':metrics.source==='device'?'Living · device connection, no USB-audio analysis':'Living · start the browser instrument for audio response');if(status.textContent!==message)status.textContent=message;publish();}
 function read(dt,neutral=false){
  const s=signal(),state=s.state||{},candidate=s.analyser||null;
  if(candidate!==analyser||(candidate&&(fft?.length!==candidate.frequencyBinCount||wave?.length!==candidate.fftSize))){analyser=candidate;fft=analyser?new Uint8Array(analyser.frequencyBinCount):null;wave=analyser?new Uint8Array(analyser.fftSize):null;previousEnergy=0;}
  const reportedTempo=Number(state.tempoHundredths)/100;const bpm=Number.isFinite(reportedTempo)&&reportedTempo>0?clamp(reportedTempo,.9375,220):30;
  const r={impulse:0,sub:0,energy:0,polyphony:0,tiltX:0,tiltY:0,swarmBoost:0,centroid:0,mid:0,low:0,air:0,bpm,clockLocked:true,clockPhase:phase,tracks};
  // This is a host drawing phase from the reported tempo, not a MIDI-clock lock.
  if(neutral){tracks.fill(0);rebase=true;return r;}
  phase=(phase+dt*r.bpm/60)%1;r.clockPhase=phase;
  for(let i=0;i<6;i++)tracks[i]*=Math.exp(-dt*3);
  if(Number.isInteger(state.events)&&Number.isInteger(state.track)){
   if(!rebase&&noteTrack===state.track&&noteCount!==-1&&((state.events-noteCount)>>>0)>0&&((state.events-noteCount)>>>0)<=16){
    const t=state.track;if(t>=0&&t<6){tracks[t]=1;if(Number.isInteger(state.lastNote)&&state.lastNote>=24&&state.lastNote<=96){renderer.triggerNote(state.lastNote,.55,t);metrics.notes++;}}
   }
   noteTrack=state.track;noteCount=state.events;
  }
  rebase=false;const nextSource=analyser?'browser':s.hardware?'device':'none';if(nextSource!==metrics.source){metrics.source=nextSource;describe();}
  if(analyser&&s.context?.state==='running'){
   analyser.getByteFrequencyData(fft);analyser.getByteTimeDomainData(wave);
   let power=0;for(let i=0;i<wave.length;i++){const v=(wave[i]-128)/128;power+=v*v;}
   r.energy=clamp(Math.sqrt(power/wave.length)*6);
   const hz=s.context.sampleRate/(fft.length*2),band=(lo,hi)=>{let sum=0,n=0;for(let i=Math.max(1,Math.floor(lo/hz));i<Math.min(fft.length,Math.ceil(hi/hz));i++){sum+=fft[i]/255;n++;}return n?sum/n:0;};
   r.sub=band(30,120);r.low=band(120,500);r.mid=band(500,3000);r.air=band(3000,12000);
   let weight=0,total=0;for(let i=1;i<fft.length;i++){weight+=fft[i]*i;total+=fft[i];}r.centroid=total?weight/total/fft.length:0;
   r.impulse=clamp((r.energy-previousEnergy)*4);previousEnergy+= (r.energy-previousEnergy)*(1-Math.exp(-dt*8));
  }
  return r;
 }
 function draw(dt,neutral=false){
  if(!renderer)return;
  const t=performance.now();
  try{
   const r=read(dt,neutral);
   // Upstream rotates at a minimum40BPM. Host rotation supports actual2.5slow tempo.
   renderer.params.bpmRotate=false;renderer.bpmOrbit=(renderer.bpmOrbit+dt*r.bpm/60*Math.PI/8)%(Math.PI*2);
   renderer.updateAndRender(dt,r);
   const ms=performance.now()-t;metrics.frames++;metrics.maxMs=Math.max(metrics.maxMs,ms);samples.push(ms);if(samples.length>300)samples.shift();metrics.meanMs=samples.reduce((a,b)=>a+b,0)/samples.length;publish();
  }catch(error){metrics.errors++;paused=true;failure='Drawing paused. Your instrument keeps playing.';stop();describe();console.error('Mutable Dreams visualizer:',error);}
 }
 function frame(t){raf=0;if(!opened||document.hidden||!visible||still()){rebase=true;publish();return;}const interval=1000/30;if(!lastFrame||t-lastFrame>=interval){const dt=last?clamp((t-last)/1000,.001,.05):1/30;const elapsed=lastFrame?t-lastFrame:interval;last=t;lastFrame=t-(elapsed%interval);draw(dt);}if(!paused)raf=requestAnimationFrame(frame);publish();}
 function sync(redraw=false){stop();describe();if(!renderer||!opened)return;if(still()){rebase=true;if(redraw)draw(.001,true);return;}if(!document.hidden&&visible)raf=requestAnimationFrame(frame);else rebase=true;publish();}
 function refresh(){const s=signal(),key=[s.state?.motion,s.context?.state,!!s.analyser,!!s.hardware].join('|');if(key!==refreshKey){refreshKey=key;sync();}}
 const onVisibility=()=>sync(),onMotion=()=>refresh();
 function configure(redraw=true){if(!renderer)return;renderer.params.species=q('[data-viz-species]').value;renderer.params.asciiFx=q('[data-viz-fx]').value;renderer.params.ecoMode=true;renderer.params.density=.65;renderer.params.swarmCount=4;renderer.params.glowStrength=1.2;renderer.params.reactivity=1.1;renderer.params.spaceMacro=.6;renderer.params.motionMacro=.25;if(redraw)sync(true);}
 async function open(){
  if(opened||loading)return;const token=++generation;loading=true;failure='';describe();toggle.textContent='Cancel opening';toggle.setAttribute('aria-busy','true');
  try{
   const {GlyphSceneRenderer}=await import('./glyph-renderer.js');
   if(token!==generation)return;
   panel.hidden=false;renderer=new GlyphSceneRenderer(canvas);opened=true;paused=false;noteTrack=noteCount=-1;phase=0;metrics.errors=0;
   configure(false);renderer.resize();draw(.001,true);let sizeKey='';ro=new ResizeObserver(entries=>{const box=entries.at(-1).contentRect,key=box.width+'x'+box.height;if(box.width<1||box.height<1){visible=false;stop();return;}if(renderer&&key!==sizeKey){sizeKey=key;renderer.resize();sync(true);}});ro.observe(canvas);
   io=new IntersectionObserver(entries=>{visible=entries.at(-1).isIntersecting;sync();});io.observe(canvas);
   mo=new MutationObserver(onMotion);mo.observe(document.body,{attributes:true,attributeFilter:['class']});document.addEventListener('visibilitychange',onVisibility);media.addEventListener('change',onMotion);
   toggle.textContent='Close visualizer';toggle.setAttribute('aria-expanded','true');sync();
  }catch(error){if(token!==generation)return;close();failure='The visualizer could not open. Your instrument keeps playing.';metrics.errors++;describe();console.error(error);}
  finally{if(token===generation){loading=false;toggle.disabled=false;toggle.removeAttribute('aria-busy');if(!opened)toggle.textContent='Open living visualizer';describe();}}
 }
 function close(){const restoreFocus=panel.contains(document.activeElement);failure='';rebase=true;refreshKey='';++generation;loading=false;opened=false;stop();ro?.disconnect();io?.disconnect();mo?.disconnect();ro=io=mo=null;document.removeEventListener('visibilitychange',onVisibility);media.removeEventListener('change',onMotion);renderer=null;analyser=fft=wave=null;tracks.fill(0);canvas.width=canvas.height=1;panel.hidden=true;toggle.disabled=false;toggle.textContent='Open living visualizer';toggle.setAttribute('aria-expanded','false');toggle.removeAttribute('aria-busy');if(restoreFocus)toggle.focus();describe();}
 toggle.addEventListener('click',()=>opened||loading?close():open());pause.addEventListener('click',()=>{paused=!paused;sync();});q('[data-viz-species]').addEventListener('change',configure);q('[data-viz-fx]').addEventListener('change',configure);
 describe();return {open,close,refresh,get stats(){return {...metrics,opened,loading,paused,rafPending:!!raf,observers:!!ro,analyserAttached:!!analyser,canvas:[canvas.width,canvas.height],sampleCount:samples.length};}};
}
