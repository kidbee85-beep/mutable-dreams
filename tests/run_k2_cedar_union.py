#!/usr/bin/env python3
"""HOST ONLY K2 (Cedar/Bowed string line inside the engine union) qualification: frozen K1 baseline against the K2 variant.
No device, no ports, no target build. Vendor objects (sanitizer) are reused after an exact third_party tree comparison.

  python3 -B tests/run_k2_cedar_union.py --baseline <clean K1 tree> --objects-dir <dir with third_party_*.o> --output <managed run dir> [--quick]

Compares (bytes, sha256) of the complete probe output stream (audio, stems, active engine/Cedar lines, RNG) of baseline and variant.
Negative controls MUST fail, otherwise the probes see nothing."""
import argparse,hashlib,json,os,re,shutil,subprocess,sys,time,tomllib
from pathlib import Path
P=argparse.ArgumentParser();P.add_argument('--baseline',type=Path,required=True);P.add_argument('--objects-dir',type=Path,required=True)
P.add_argument('--output',type=Path,required=True);P.add_argument('--quick',action='store_true',help='one backend mode only');P.add_argument('--skip-negative',action='store_true')
a=P.parse_args();root=Path(__file__).resolve().parents[1];out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);base=a.baseline.resolve()
assert 'Mobile Documents' not in str(out)
sha=lambda p:hashlib.sha256(Path(p).read_bytes()).hexdigest()
def tree(p):return {str(q.relative_to(p)):sha(q) for q in p.rglob('*') if q.is_file()}
assert tree(root/'app/third_party')==tree(base/'app/third_party'),'vendor tree differs'
assert not subprocess.check_output(['git','status','--porcelain'],cwd=base,text=True).strip(),'baseline must be clean'
base_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=base,text=True).strip()
conf=tomllib.loads((root/'app/fm1.toml').read_text())
objects=[a.objects_dir/(s.replace('/','_').replace('.','_')+'.o') for s in conf['o2'] if s.startswith('third_party/')];assert all(o.is_file() for o in objects)
sdk=Path('/Library/Developer/CommandLineTools/SDKs/MacOSX15.4.sdk')
opts=['-DMD_ENGINE_UNION','-DMD_SOURCE_MIX_PIPELINE','-DMD_ELEMENTS_BODY_UNION','-DMD_MIX_PIPELINE']
def flags(first_include=None,extra=()):
 f=['clang++','-O2','-ffp-contract=off','-DPLAT_HOST','-DTEST','-g','-fsanitize=address,undefined','-fno-sanitize-recover=undefined','-fno-omit-frame-pointer','-std=c++11','-pthread','-DFM1B_UAC_CH=8','-ffunction-sections','-fdata-sections','-DMD_DSP_RAM',*opts,'-include',str(root/'tests/mix_pipeline_host_backend.h')]
 if first_include:f+=['-I'+str(first_include)]
 f+=['-I'+str(root/p) for p in ['app','base/host','base/device','base/include','base/lib','app/third_party','tests']]
 if sdk.exists():f+=['-isysroot',str(sdk)]
 return [*f,*extra]
log=[]
def build(name,src,extra=(),first_include=None):
 exe=out/(name+'.bin')
 if exe.exists() and not os.environ.get('K2_REBUILD'):return exe
 cmd=[*flags(first_include,extra),str(src),*map(str,objects),'-o',str(exe)];r=subprocess.run(cmd,capture_output=True,text=True);(out/(name+'.build.log')).write_text(r.stdout+r.stderr);r.check_returncode();return exe
def run(exe,name,mode='thread',expect_fail=False):
 env={**os.environ,'MD_MIX_MODE':mode,'MD_ROUND':'n','MD_MIX_REPORT':'1','ASAN_OPTIONS':'abort_on_error=1:detect_leaks=0','UBSAN_OPTIONS':'halt_on_error=1:print_stacktrace=1'}
 t=time.monotonic();p=subprocess.Popen([str(exe)],stdout=subprocess.PIPE,stderr=subprocess.PIPE,env=env);h=hashlib.sha256();n=0
 while True:
  x=p.stdout.read(1<<20)
  if not x:break
  h.update(x);n+=len(x)
 err=p.stderr.read().decode();rc=p.wait();(out/(name+'.log')).write_text(err)
 row=dict(name=name,mode=mode,returncode=rc,bytes=n,sha256=h.hexdigest(),seconds=round(time.monotonic()-t,1),stderr_tail=err[-300:])
 log.append(row);print(json.dumps({k:v for k,v in row.items() if k!='stderr_tail'}),flush=True)
 if not expect_fail:assert rc==0,err[-3000:]
 return row,err
# --- baseline copies of the probes: only the dreams.cpp include is redirected to the frozen tree; the variant probes run unmodified from tests/
bdir=out/'base';bdir.mkdir(exist_ok=True)
for f in ['engine_union_probe.cpp','cedar_paths_probe.cpp','elements_body_probe.cpp']:
 t=(root/'tests'/f).read_text().replace('#include "dsp/dreams.cpp"','#include "'+str(base/'app/dsp/dreams.cpp')+'"');(bdir/f).write_text(t)
modes=['thread'] if a.quick else ['thread','jitter','refuse']
res={}
def pair(label,probe,extra=()):
 b=build('base-'+label,bdir/probe,extra,first_include=bdir);v=build('k2-'+label,root/'tests'/probe,extra)
 rows=[]
 for m in modes:
  rb,eb=run(b,f'base-{label}-{m}',m);rv,ev=run(v,f'k2-{label}-{m}',m)
  assert (rb['bytes'],rb['sha256'])==(rv['bytes'],rv['sha256']),('MISMATCH',label,m,rb,rv)
  rows.append(dict(mode=m,bytes=rv['bytes'],sha256=rv['sha256'],base_stderr=eb.strip().splitlines()[-2:],k2_stderr=ev.strip().splitlines()[-2:]))
 res[label]=rows;return rows
pair('engine24x24','engine_union_probe.cpp')
pair('cedar-paths','cedar_paths_probe.cpp')
pair('elements-body','elements_body_probe.cpp')
# memory accounting: exactly the 6144 B Cedar line (6 x 512 x int16) leaves md_memory_bytes
def mem(label):
 e=[r for r in log if r['name'].startswith(label+'-cedar-paths-thread')][0];return int(re.search(r'MEM (\d+)',(out/(e['name']+'.log')).read_text()).group(1))
mb,mk=mem('base'),mem('k2');assert mb-mk==6144,(mb,mk);res['md_memory_bytes']=dict(baseline=mb,k2=mk,delta=mk-mb)
# CPU2 host model: the real source+mix job pipeline (thread worker, jitter, refusal, serial fallback) must give the identical audio
src=root/'tests/source_mix_probe.cpp'
bs=build('base-source-mix',src,['-DMD_REFERENCE_SOURCE="'+str(base/'app/dsp/dreams.cpp')+'"']);vs=build('k2-source-mix',src)
sm=[]
for m in (['thread'] if a.quick else ['thread','jitter','refuse','mixed','deferred','sync']):
 rb,eb=run(bs,f'base-source-mix-{m}',m);rv,ev=run(vs,f'k2-source-mix-{m}',m);assert (rb['bytes'],rb['sha256'])==(rv['bytes'],rv['sha256']),('MISMATCH source-mix',m);sm.append(dict(mode=m,bytes=rv['bytes'],sha256=rv['sha256']))
res['source-mix-cpu2-host-model']=sm
# ownership proof: the job's voice union is ASan-poisoned for the whole job; a job that touches it aborts. Same hashes required.
poison=['-DMD_UNION_POISON_TEST','-DMD_UNION_CHECKS']
pr=[]
for label,probe in [('engine24x24','engine_union_probe.cpp'),('cedar-paths','cedar_paths_probe.cpp'),('source-mix','source_mix_probe.cpp')]:
 exe=build('k2-poison-'+label,root/'tests'/probe,poison)
 ref=[r for r in log if r['name'].startswith('k2-'+label+'-thread')][0]
 for m in modes:
  r,_=run(exe,f'k2-poison-{label}-{m}',m)
  assert (r['bytes'],r['sha256'])==(ref['bytes'],ref['sha256']),('poison run differs',label,m);pr.append(dict(probe=label,mode=m,bytes=r['bytes'],sha256=r['sha256']))
res['union_poison_and_t_model_eq_v_model_checks']=pr
# --- negative controls (copies of the K2 dsp tree, one deliberate defect each; every one MUST be detected)
neg=[]
if not a.skip_negative:
 ref=[r for r in log if r['name']=='k2-engine24x24-thread'][0]
 def variant(name,edits,extra=()):
  d=out/('neg-'+name);
  if d.exists():shutil.rmtree(d)
  (d/'dsp').mkdir(parents=True);[shutil.copy2(f,d/'dsp'/f.name) for f in (root/'app/dsp').iterdir() if f.is_file()]
  for fn,old,new in edits:
   p=d/'dsp'/fn;t=p.read_text();assert t.count(old)==1,(name,fn,old);p.write_text(t.replace(old,new))
  exe=build('neg-'+name,root/'tests/engine_union_probe.cpp',extra,first_include=d)
  row,err=run(exe,'neg-'+name,'thread',expect_fail=True)
  detected=row['returncode']!=0 or (row['bytes'],row['sha256'])!=(ref['bytes'],ref['sha256'])
  assert detected,('NEGATIVE CONTROL NOT DETECTED',name)
  neg.append(dict(name=name,returncode=row['returncode'],detected_by='abort/trap' if row['returncode'] else 'hash differs',bytes=row['bytes'],stderr_tail=row['stderr_tail'][-160:]))
  print('MUST FAIL: FAILED as expected',name,flush=True)
 variant('shared-line-all-voices',[('cedar.inc','#define CEDAR_LINE(v,i) ((v).engine.cedar.s)','#define CEDAR_LINE(v,i) (voices[0].engine.cedar.s)')])
 variant('stale-bytes-no-clear',[('dreams.cpp','memset(static_cast<void*>(&v->engine),0,sizeof v->engine);','memset(static_cast<void*>(&v->engine),0xA5,sizeof v->engine);'),
   ('dreams.cpp',' case MD_CEDAR:case MD_BOWED:new (&v->engine.cedar) CedarLine();break; // trivial: no destructor, voice_engine_live stays clear\n','')])
 variant('line-overlaps-voice-tail',[('cedar.inc','#define CEDAR_LINE(v,i) ((v).engine.cedar.s)','#define CEDAR_LINE(v,i) (reinterpret_cast<int16_t*>(reinterpret_cast<char*>(&(v).engine)+512))')])
 variant('model-change-without-reset',[('dreams.cpp','{ *p=bound(v,0,MD_MODELS-1);patch.tone_preset[i]=-1;reset_voice(i); }','{ *p=bound(v,0,MD_MODELS-1);patch.tone_preset[i]=-1; }')])
 variant('job-touches-union-poisoned',[('dreams.cpp',' MD_UNION_POISON(*j.voice);\n',' MD_UNION_POISON(*j.voice);{volatile char touch=*(volatile char*)&j.voice->engine;(void)touch;}\n')],extra=['-DMD_UNION_POISON_TEST'])
 variant('t-model-differs-from-v-model',[('cedar.inc','if(t.model!=v.model||(v.model!=MD_CEDAR&&v.model!=MD_BOWED))__builtin_trap();','v.model=MD_FM;if(t.model!=v.model||(v.model!=MD_CEDAR&&v.model!=MD_BOWED))__builtin_trap();')],extra=['-DMD_UNION_CHECKS'])
rep=dict(host_only=True,no_ports=True,no_target_build=True,baseline=str(base),baseline_commit=base_commit,k2_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip(),
 k2_tree_dirty=bool(subprocess.check_output(['git','status','--porcelain'],cwd=root,text=True).strip()),link_gain_measured=False,results=res,negative_controls=neg,runs=log)
(out/'results.json').write_text(json.dumps(rep,indent=2)+'\n');print('PASS K2 host qualification (no link report: 6144 B is calculated, not measured)')
