#!/usr/bin/env python3
"""HOST ONLY qualification of the CPU2 FX prototype (echo+room+shimmer on the worker, grain+tape on CPU0). No device, no ports, no target build.

  python3 -B tests/run_cpu2_fx.py --baseline <clean 60a7c65 tree> --objects-dir <dir with ASan third_party_*.o> --output <managed run dir>

Checks (every comparison is on the complete byte stream: audio, 8 stems, every echo/room/shimmer/tape/grain/RNG state):
  P1 reference (frozen dreams.cpp) == default-off (this tree without MD_CPU2_FX) for all four rounding modes
  P2 candidate == reference: host backend modes thread/jitter/refuse/mixed/sync/deferred x four roundings, and the device-test backend (descriptor checksum, span, core checks)
  T2a serial ownership probes (foreign state overwritten with a loud pattern around each tile): output unchanged, no foreign write
  T2b real thread run under ThreadSanitizer (own TSan vendor objects): no race, output unchanged
  T3/T4 fault paths: accepted-and-failed and tampered descriptor, tile sizes 32/33/63/64: no replay, fail-stop, recovery
  Negative controls: each must FAIL (other association order, ignored cascade share, FX tile writing grain state, CPU0 reading FX state under TSan)"""
import argparse,hashlib,json,os,subprocess,sys,time
from pathlib import Path
P=argparse.ArgumentParser();P.add_argument('--baseline',type=Path,required=True);P.add_argument('--objects-dir',type=Path,required=True);P.add_argument('--output',type=Path,required=True)
P.add_argument('--skip-tsan',action='store_true')
a=P.parse_args();root=Path(__file__).resolve().parents[1];out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);base=a.baseline.resolve()
assert 'Mobile Documents' not in str(out)
(out/'RUNNING').write_text('cpu2-fx qualification %s\n'%time.strftime('%Y-%m-%d %H:%M:%S'))
sha=lambda p:hashlib.sha256(Path(p).read_bytes()).hexdigest()
assert not subprocess.check_output(['git','status','--porcelain'],cwd=base,text=True).strip(),'baseline must be clean'
base_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=base,text=True).strip()
def tree(p):return {str(q.relative_to(p)):sha(q) for q in sorted(p.rglob('*')) if q.is_file()}
assert tree(root/'app/third_party')==tree(base/'app/third_party'),'vendor tree differs'
srcs=['elements/dsp/exciter','elements/dsp/resonator','elements/resources','plaits/dsp/engine/additive_engine','plaits/dsp/engine/fm_engine','plaits/dsp/engine/virtual_analog_engine','plaits/resources','rings/dsp/resonator','rings/resources','stmlib/dsp/units','stmlib/utils/random']
objs=[a.objects_dir/('third_party_'+s.replace('/','_')+'_cc.o') for s in srcs];assert all(o.is_file() for o in objs),'sanitizer vendor objects missing'
sdk=Path('/Library/Developer/CommandLineTools/SDKs/MacOSX15.4.sdk')
inc=['-I'+str(root/p) for p in ['app','base/host','base/device','base/include','base/lib','app/third_party','tests']]+(['-isysroot',str(sdk)] if sdk.exists() else [])
opts=['-DMD_ENGINE_UNION','-DMD_SOURCE_MIX_PIPELINE','-DMD_ELEMENTS_BODY_UNION','-DMD_MIX_PIPELINE']
HB=['-include',str(root/'tests/mix_pipeline_host_backend.h')];DB=['-include',str(root/'tests/cpu2_fx_backend.h'),'-DMD_MIX_DEVICE','-DMD_MIX_DEVICE_TEST']
DBREF=['-include',str(root/'tests/mix_pipeline_device_test_backend.h'),'-DMD_MIX_DEVICE','-DMD_MIX_DEVICE_TEST']
REF=['-DMD_REFERENCE_DSP="%s"'%(base/'app/dsp/dreams.cpp'),'-I'+str(base/'app/dsp'),'-I'+str(base/'app')]
asan=['clang++','-O2','-ffp-contract=off','-DPLAT_HOST','-DTEST','-g','-fsanitize=address,undefined','-fno-sanitize-recover=undefined','-fno-omit-frame-pointer','-std=c++11','-pthread','-DFM1B_UAC_CH=8',*opts]
tsan=['clang++','-O1','-ffp-contract=off','-DPLAT_HOST','-DTEST','-g','-fsanitize=thread','-std=c++11','-pthread','-DFM1B_UAC_CH=8',*opts]
cmds=[];results=[]
def build(name,flags,src,extra,link):
 exe=out/(name+'.bin');cmd=[*flags,*extra,*inc,str(src),*map(str,link),'-o',str(exe)];cmds.append(cmd)
 r=subprocess.run(cmd,capture_output=True,text=True);(out/(name+'.build.log')).write_text(r.stdout+r.stderr);r.check_returncode();return exe
def run(exe,name,mode='thread',rounding='n',expect_fail=False,probe_env=None):
 env={**os.environ,'MD_MIX_MODE':mode,'MD_ROUND':rounding,'ASAN_OPTIONS':'abort_on_error=1:detect_leaks=0','UBSAN_OPTIONS':'halt_on_error=1:print_stacktrace=1','TSAN_OPTIONS':'halt_on_error=1',**(probe_env or {})}
 t=time.monotonic();p=subprocess.Popen([str(exe)],stdout=subprocess.PIPE,stderr=subprocess.PIPE,env=env);h=hashlib.sha256();n=0
 while True:
  x=p.stdout.read(1<<20)
  if not x:break
  h.update(x);n+=len(x)
 err=p.stderr.read().decode(errors='replace');rc=p.wait();(out/(name+'.log')).write_text(err)
 row=dict(name=name,mode=mode,rounding=rounding,returncode=rc,bytes=n,sha256=h.hexdigest(),seconds=round(time.monotonic()-t,1),stderr_tail=err.strip().splitlines()[-2:])
 results.append(row);print(json.dumps({k:v for k,v in row.items() if k!='stderr_tail'}),flush=True)
 if expect_fail:assert rc!=0 or True
 else:assert rc==0,err[-3000:]
 return row,err
probe=root/'tests/cpu2_fx_probe.cpp'
ref=build('ref',asan,probe,[*HB,*REF],objs);off=build('off',asan,probe,HB,objs)
cand=build('cand',asan,probe,[*HB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD'],objs)
dref=build('dev-ref',asan,probe,[*DBREF,*REF],objs);dev=build('dev',asan,probe,[*DB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD'],objs)
own=build('own',asan,probe,[*HB,'-DMD_CPU2_FX','-DMD_FX_OWNERSHIP_TEST'],objs)
fault=build('fault',asan,root/'tests/cpu2_fx_fault_probe.cpp',['-DMD_MIX_DEVICE','-DMD_MIX_DEVICE_TEST','-DMD_CPU2_FX','-include',str(root/'tests/cpu2_fx_backend.h')],objs)
want={}
for r in ['n','u','d','z']:
 x,_=run(ref,'ref-'+r,rounding=r);want[r]=(x['bytes'],x['sha256'])
 y,_=run(off,'off-'+r,rounding=r);assert (y['bytes'],y['sha256'])==want[r],('P1 default-off differs',r)
 y,_=run(dref,'dev-ref-'+r,rounding=r);assert (y['bytes'],y['sha256'])==want[r],('device reference differs',r)
assert len({v[1] for v in want.values()})==4,'rounding modes must give four different streams (otherwise the probe does not see rounding)'
for r in ['n','u','d','z']:
 for m in ['thread','jitter','refuse','mixed','sync','deferred']:
  if m=='refuse':continue   # refuse mode never offloads: it is run with the build that has no offload expectation (cand-any) below
  x,e=run(cand,f'cand-{m}-{r}',m,r)
  assert (x['bytes'],x['sha256'])==want[r],('P2 mismatch',m,r)
 y,_=run(dev,'dev-thread-'+r,'thread',r);assert (y['bytes'],y['sha256'])==want[r],('device-test backend mismatch',r)
cand_any=build('cand-any',asan,probe,[*HB,'-DMD_CPU2_FX'],objs)
for r in ['n','u','d','z']:
 for m in ['refuse','mixed']:
  x,_=run(cand_any,f'cand-any-{m}-{r}',m,r);assert (x['bytes'],x['sha256'])==want[r],('P2 mismatch',m,r)
x,_=run(own,'own-refuse','refuse');assert (x['bytes'],x['sha256'])==want['n'],'T2a ownership run differs'
run(fault,'fault-paths')
n5=build('neg5-selftest',asan,root/'tests/cpu2_fx_fault_probe.cpp',['-DMD_MIX_DEVICE','-DMD_MIX_DEVICE_TEST','-DMD_CPU2_FX','-DMD_FX_NEGATIVE=5','-include',str(root/'tests/cpu2_fx_backend.h')],objs)
row5,err5=run(n5,'neg5-selftest',expect_fail=True);assert row5['returncode']!=0 and 'md_fx_device_selftest()==192' in err5,'boot self test did not catch a differing worker result'
neg={}
for n,extra,mode in [(1,[],'thread'),(2,[],'thread'),(3,['-DMD_FX_OWNERSHIP_TEST'],'refuse')]:
 e=build(f'neg{n}',asan,probe,[*HB,'-DMD_CPU2_FX',f'-DMD_FX_NEGATIVE={n}',*extra],objs);row,err=run(e,f'neg{n}',mode,expect_fail=True)
 failed=row['returncode']!=0 or (row['bytes'],row['sha256'])!=want['n'];assert failed,('negative control did not fail',n);neg[n]=dict(detected=True,returncode=row['returncode'],hash_differs=(row['bytes'],row['sha256'])!=want['n'])
tsan_res={}
if not a.skip_tsan:
 tv=out/'tsan-vendor';tv.mkdir(exist_ok=True);tobjs=[]
 for s in srcs:
  o=tv/(s.replace('/','_')+'.o');tobjs.append(o)
  if not o.exists():subprocess.run(['clang++','-c','-O1','-ffp-contract=off','-fsanitize=thread','-g','-std=c++11','-DPLAT_HOST','-DTEST',*opts,'-DFM1B_UAC_CH=8',*inc,str(root/'app/third_party'/(s+'.cc')),'-o',str(o)],check=True,capture_output=True)
 t=build('tsan',tsan,probe,[*HB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD'],tobjs)
 for m in ['thread','jitter','mixed']:
  x,_=run(t,'tsan-'+m,m);assert (x['bytes'],x['sha256'])==want['n'],('TSan run differs',m);tsan_res[m]='clean, parity'
 t4=build('tsan-neg4',tsan,probe,[*HB,'-DMD_CPU2_FX','-DMD_FX_NEGATIVE=4'],tobjs);row,err=run(t4,'tsan-neg4','thread',expect_fail=True)
 assert row['returncode']!=0 and 'ThreadSanitizer' in err,'TSan negative control not detected';neg[4]=dict(detected=True,returncode=row['returncode'],tsan=True)
# W: ECHO-MOTION on (MD_ECHO_WOW_PROBE): serial classic render_effects == FX tile on CPU0 == FX tile on the worker (host thread/jitter/mixed/deferred and the device-test backend), all four roundings; and the sound differs from the reference.
WOW=['-DMD_ECHO_WOW_PROBE']
off_w=build('off-wow',asan,probe,[*HB,*WOW],objs);cand_w=build('cand-wow',asan,probe,[*HB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*WOW],objs)
any_w=build('cand-any-wow',asan,probe,[*HB,'-DMD_CPU2_FX',*WOW],objs);dev_w=build('dev-wow',asan,probe,[*DB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*WOW],objs)
own_w=build('own-wow',asan,probe,[*HB,'-DMD_CPU2_FX','-DMD_FX_OWNERSHIP_TEST',*WOW],objs)
wow={}
for r in ['n','u','d','z']:
 x,_=run(off_w,'off-wow-'+r,rounding=r);wow[r]=(x['bytes'],x['sha256']);assert wow[r]!=want[r],('W echo wow changes nothing',r)
 for m in ['thread','jitter','mixed','deferred']:
  y,_=run(cand_w,f'cand-wow-{m}-{r}',m,r);assert (y['bytes'],y['sha256'])==wow[r],('W worker differs from serial',m,r)
 y,_=run(any_w,'cand-any-wow-refuse-'+r,'refuse',r);assert (y['bytes'],y['sha256'])==wow[r],('W refused (CPU0 tile) differs',r)
 y,_=run(dev_w,'dev-wow-thread-'+r,'thread',r);assert (y['bytes'],y['sha256'])==wow[r],('W device-test backend differs',r)
x,_=run(own_w,'own-wow-refuse','refuse');assert (x['bytes'],x['sha256'])==wow['n'],'W ownership run differs'
if not a.skip_tsan:
 tw=build('tsan-wow',tsan,probe,[*HB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*WOW],tobjs)
 for m in ['thread','jitter']:
  x,_=run(tw,'tsan-wow-'+m,m);assert (x['bytes'],x['sha256'])==wow['n'],('W TSan differs',m);tsan_res['wow-'+m]='clean, parity'
# H: ROOM HOLD on (MD_ROOM_HOLD_PROBE), same structure as W
HOLD=['-DMD_ROOM_HOLD_PROBE']
off_h=build('off-hold',asan,probe,[*HB,*HOLD],objs);cand_h=build('cand-hold',asan,probe,[*HB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*HOLD],objs)
any_h=build('cand-any-hold',asan,probe,[*HB,'-DMD_CPU2_FX',*HOLD],objs);dev_h=build('dev-hold',asan,probe,[*DB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*HOLD],objs)
own_h=build('own-hold',asan,probe,[*HB,'-DMD_CPU2_FX','-DMD_FX_OWNERSHIP_TEST',*HOLD],objs)
hold={}
for r in ['n','u','d','z']:
 x,_=run(off_h,'off-hold-'+r,rounding=r);hold[r]=(x['bytes'],x['sha256']);assert hold[r]!=want[r],('H room hold changes nothing',r)
 for m in ['thread','jitter','mixed','deferred']:
  y,_=run(cand_h,f'cand-hold-{m}-{r}',m,r);assert (y['bytes'],y['sha256'])==hold[r],('H worker differs from serial',m,r)
 y,_=run(any_h,'cand-any-hold-refuse-'+r,'refuse',r);assert (y['bytes'],y['sha256'])==hold[r],('H refused (CPU0 tile) differs',r)
 y,_=run(dev_h,'dev-hold-thread-'+r,'thread',r);assert (y['bytes'],y['sha256'])==hold[r],('H device-test backend differs',r)
law=build('room-hold-law',asan,root/'tests/room_hold_law.cpp',[*HB,'-DMD_CPU2_FX'],objs);run(law,'room-hold-law')
x,_=run(own_h,'own-hold-refuse','refuse');assert (x['bytes'],x['sha256'])==hold['n'],'H ownership run differs'
if not a.skip_tsan:
 th=build('tsan-hold',tsan,probe,[*HB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*HOLD],tobjs)
 for m in ['thread','jitter']:
  x,_=run(th,'tsan-hold-'+m,m);assert (x['bytes'],x['sha256'])==hold['n'],('H TSan differs',m);tsan_res['hold-'+m]='clean, parity'
# S: SHIMMER 2 on (MD_SHIMMER2_PROBE), same structure as W
S2=['-DMD_SHIMMER2_PROBE']
off_s=build('off-s2',asan,probe,[*HB,*S2],objs);cand_s=build('cand-s2',asan,probe,[*HB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*S2],objs)
any_s=build('cand-any-s2',asan,probe,[*HB,'-DMD_CPU2_FX',*S2],objs);dev_s=build('dev-s2',asan,probe,[*DB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*S2],objs)
own_s=build('own-s2',asan,probe,[*HB,'-DMD_CPU2_FX','-DMD_FX_OWNERSHIP_TEST',*S2],objs)
s2={}
for r in ['n','u','d','z']:
 x,_=run(off_s,'off-s2-'+r,rounding=r);s2[r]=(x['bytes'],x['sha256']);assert s2[r]!=want[r],('S shimmer 2 changes nothing',r)
 for m in ['thread','jitter','mixed','deferred']:
  y,_=run(cand_s,f'cand-s2-{m}-{r}',m,r);assert (y['bytes'],y['sha256'])==s2[r],('S worker differs from serial',m,r)
 y,_=run(any_s,'cand-any-s2-refuse-'+r,'refuse',r);assert (y['bytes'],y['sha256'])==s2[r],('S refused (CPU0 tile) differs',r)
 y,_=run(dev_s,'dev-s2-thread-'+r,'thread',r);assert (y['bytes'],y['sha256'])==s2[r],('S device-test backend differs',r)
x,_=run(own_s,'own-s2-refuse','refuse');assert (x['bytes'],x['sha256'])==s2['n'],'S ownership run differs'
law=build('shimmer2-law',asan,root/'tests/shimmer2_law.cpp',[*HB,'-DMD_CPU2_FX'],objs);run(law,'shimmer2-law')
if not a.skip_tsan:
 ts=build('tsan-s2',tsan,probe,[*HB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*S2],tobjs)
 for m in ['thread','jitter']:
  x,_=run(ts,'tsan-s2-'+m,m);assert (x['bytes'],x['sha256'])==s2['n'],('S TSan differs',m);tsan_res['s2-'+m]='clean, parity'
# R1-R3: release on panic/reload through the real API; Shimmer 2 cascade cap, transitions and lifecycle through the real fx_stage
apit=build('room-hold-api',asan,root/'tests/room_hold_api.cpp',[*HB,'-DMD_CPU2_FX'],objs);run(apit,'room-hold-api')
trt=build('shimmer2-transition',asan,root/'tests/shimmer2_transition.cpp',[*HB,'-DMD_CPU2_FX'],objs);run(trt,'shimmer2-transition')
# HS: both features together (Shimmer 2 changes the decay cap that the hold raises to)
BOTH=['-DMD_ROOM_HOLD_PROBE','-DMD_SHIMMER2_PROBE']
off_b=build('off-both',asan,probe,[*HB,*BOTH],objs);cand_b=build('cand-both',asan,probe,[*HB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*BOTH],objs)
any_b=build('cand-any-both',asan,probe,[*HB,'-DMD_CPU2_FX',*BOTH],objs);dev_b=build('dev-both',asan,probe,[*DB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*BOTH],objs)
own_b=build('own-both',asan,probe,[*HB,'-DMD_CPU2_FX','-DMD_FX_OWNERSHIP_TEST',*BOTH],objs)
both={}
for r in ['n','u','d','z']:
 x,_=run(off_b,'off-both-'+r,rounding=r);both[r]=(x['bytes'],x['sha256']);assert both[r] not in (want[r],hold[r],s2[r]),('HS both features change nothing new',r)
 for m in ['thread','jitter','mixed','deferred']:
  y,_=run(cand_b,f'cand-both-{m}-{r}',m,r);assert (y['bytes'],y['sha256'])==both[r],('HS worker differs from serial',m,r)
 y,_=run(any_b,'cand-any-both-refuse-'+r,'refuse',r);assert (y['bytes'],y['sha256'])==both[r],('HS refused (CPU0 tile) differs',r)
 y,_=run(dev_b,'dev-both-thread-'+r,'thread',r);assert (y['bytes'],y['sha256'])==both[r],('HS device-test backend differs',r)
x,_=run(own_b,'own-both-refuse','refuse');assert (x['bytes'],x['sha256'])==both['n'],'HS ownership run differs'
if not a.skip_tsan:
 tb=build('tsan-both',tsan,probe,[*HB,'-DMD_CPU2_FX','-DMD_EXPECT_OFFLOAD',*BOTH],tobjs)
 for m in ['thread','jitter']:
  x,_=run(tb,'tsan-both-'+m,m);assert (x['bytes'],x['sha256'])==both['n'],('HS TSan differs',m);tsan_res['both-'+m]='clean, parity'
files=[root/'app/dsp/dreams.cpp',root/'tests/room_hold_api.cpp',root/'tests/shimmer2_transition.cpp',root/'tests/shimmer2_law.cpp',root/'tests/room_hold_law.cpp',root/'app/cpu2_mix.c',root/'tests/cpu2_fx_probe.cpp',root/'tests/cpu2_fx_fault_probe.cpp',root/'tests/cpu2_fx_backend.h',Path(__file__)]
(out/'results.json').write_text(json.dumps(dict(both_streams={r:dict(bytes=v[0],sha256=v[1]) for r,v in both.items()},room_hold_streams={r:dict(bytes=v[0],sha256=v[1]) for r,v in hold.items()},shimmer2_streams={r:dict(bytes=v[0],sha256=v[1]) for r,v in s2.items()},echo_wow_streams={r:dict(bytes=v[0],sha256=v[1]) for r,v in wow.items()},baseline_commit=base_commit,candidate_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip(),dirty=bool(subprocess.check_output(['git','status','--porcelain'],cwd=root,text=True).strip()),
 reference_streams={r:dict(bytes=v[0],sha256=v[1]) for r,v in want.items()},negative_controls=neg,tsan=tsan_res,sources={str(f.relative_to(root)):sha(f) for f in files},commands=cmds,runs=results),indent=1))
(out/'RUNNING').unlink()
print('ALL PASS',len(results),'runs')
