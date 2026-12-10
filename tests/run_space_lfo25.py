#!/usr/bin/env python3
"""Host qualification of the separate effect-LFO prototype. No device ports."""
import argparse,datetime,filecmp,hashlib,json,os,subprocess,sys,time,tomllib
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--reference',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--evidence',type=Path,required=True)
a=p.parse_args();root=Path(__file__).resolve().parents[1];ref=a.reference.resolve();out=a.output.resolve();ev=a.evidence.resolve()
local=Path('/Users/christophlink/Developer/Codex').resolve()
assert root.is_relative_to(local) and ref.is_relative_to(local)
assert out.is_relative_to(local/'Tools/Speicherpflege/managed') and not out.exists()
assert ev.is_relative_to(local/'outputs')
out.mkdir();(out/'RUNNING').write_text('Space LFO host qualification active\n');(out/'.keep').write_text('Current space-LFO prototype evidence\n');ev.mkdir(parents=True,exist_ok=True)
conf=tomllib.loads((root/'app/fm1.toml').read_text());report={'started':datetime.datetime.now().astimezone().isoformat(),'pass':False,'scope':'Isolated host prototype only. No firmware target build, no device timing, no subjective listening approval.','source_tree':str(root),'reference_tree':str(ref),'tests':[]}
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def manifest(tree):return {str(p.relative_to(tree)):sha(p) for p in (tree/'app').rglob('*') if p.is_file() and p.suffix in ('.h','.c','.cc','.cpp','.inc','.toml') and 'build' not in p.relative_to(tree).parts}
report['candidate_sources']=manifest(root);report['reference_sources']=manifest(ref)
vendor=lambda tree:{str(p.relative_to(tree/'app/third_party')):sha(p) for p in (tree/'app/third_party').rglob('*') if p.is_file()}
assert vendor(root)==vendor(ref),'Vendor sources must be byte-identical'
env={**os.environ,'MD_BUILD_ROOT':str(out),'MD_APP_VERSION':'2.5.0-DEV','ASAN_OPTIONS':'halt_on_error=1:abort_on_error=1','UBSAN_OPTIONS':'halt_on_error=1:print_stacktrace=1','WASI_SDK':str(local/'Tools/wasi-sdk-34.0-arm64-macos')}
def run(name,cmd,trace=None,expected_failure=False):
 started=time.monotonic()
 if trace:
  with trace.open('wb') as f:r=subprocess.run(list(map(str,cmd)),cwd=root,env=env,stdout=f,stderr=subprocess.PIPE)
  text=r.stderr.decode(errors='replace');(out/(name+'.log')).write_text(text)
 else:
  r=subprocess.run(list(map(str,cmd)),cwd=root,env=env,capture_output=True,text=True);text=r.stdout+r.stderr;(out/(name+'.log')).write_text(text)
 report['tests'].append({'name':name,'command':list(map(str,cmd)),'returncode':r.returncode,'seconds':time.monotonic()-started,'expected_failure':expected_failure});print(name,r.returncode,flush=True)
 if expected_failure:assert r.returncode!=0 and 'FAIL' in text and 'r.delay<neutral.delay' in text,'Negative control did not expose the intended missing delay route'
 else:assert r.returncode==0,text[-6000:]
 return text
try:
 run('build-host',[sys.executable,'-B',root/'tools/build_local.py','host','--sanitize'])
 san=out/'san';objects=[san/(s.replace('/','_').replace('.','_')+'.o') for s in conf['o2'] if s.startswith('third_party/')]
 report['vendor_objects']=[{'file':str(p),'sha256':sha(p)} for p in objects]
 includes=[root/p for p in ['app','app/dsp','base/host','base/device','base/include','base/lib','app/third_party','tests']]+[san/'gen']
 flags=['-O2','-ffp-contract=off','-DPLAT_HOST','-DTEST','-DFM1B_UAC_CH=8','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer',*['-I'+str(p) for p in includes]]
 sdk=Path('/Library/Developer/CommandLineTools/SDKs/MacOSX15.4.sdk')
 if sdk.exists():flags+=['-isysroot',str(sdk)]
 cpp=['clang++',*flags,*conf.get('o2_cflags',[]),'-std=c++11','-pthread']
 probe=root/'tests/space_lfo25_probe.cpp'
 def build(name,extra=(),source=probe):
  target=out/(name+'.bin');run(name+'-build',[*cpp,*extra,source,*objects,'-o',target]);return target
 feature=build('feature')
 run('new-routes', [feature])
 baseline=build('reference',['-DMD_SPACE_LFO_LEGACY_ONLY','-DMD_REFERENCE_SOURCE="'+str(ref/'app/dsp/dreams.cpp')+'"'])
 left=out/'reference-trace.dat';right=out/'candidate-trace.dat'
 run('reference-legacy',[baseline,'legacy'],left);run('candidate-legacy',[feature,'legacy'],right)
 assert filecmp.cmp(left,right,shallow=False),'Existing stereo/stem/patch bytes changed'
 report['legacy_trace']={'byte_exact':True,'bytes':left.stat().st_size,'sha256':sha(left),'factory_biomes':312,'frames_per_factory':8192,'existing_lfo_cases':72}
 pipeline=build('pipeline',['-UMD_MIX_DEVICE','-DMD_MIX_PIPELINE','-include',str(root/'tests/mix_pipeline_host_backend.h')])
 run('pipeline-routes',[pipeline])
 left=out/'serial-new-trace.dat';right=out/'pipeline-new-trace.dat'
 run('serial-new',[feature,'newtrace'],left);run('pipeline-new',[pipeline,'newtrace'],right)
 assert filecmp.cmp(left,right,shallow=False),'New sends differ between serial and threaded source+mix'
 report['pipeline_trace']={'byte_exact':True,'bytes':left.stat().st_size,'sha256':sha(left),'scope':'Threaded host model, not an AC79 cache/timing proof'}
 bad=ev/'Negative-DSP.cpp';text=(root/'app/dsp/dreams.cpp').read_text();before='route==4||route==MD_LFO_TARGET_DELAY_SEND';assert text.count(before)==1;bad.write_text(text.replace(before,'route==4'))
 negative=build('negative',['-DMD_REFERENCE_SOURCE="'+str(bad)+'"']);run('negative-missing-delay-route',[negative],expected_failure=True)
 run('motion-build',[*cpp,root/'tests/motion.cpp',san/'dsp_dreams_cpp.o',*objects,'-o',out/'motion.bin'])
 run('motion',[out/'motion.bin'])
 cflags=[*flags,'-DFM1B_MIRROR=1','-Wno-unknown-attributes']
 run('editor-c',['clang',*cflags,'-c',root/'tests/editor_transfer_test.c','-o',out/'editor.o'])
 run('editor-link',['clang++',*flags,out/'editor.o',san/'dsp_dreams_cpp.o',*objects,'-o',out/'editor.bin'])
 run('editor-native',[out/'editor.bin'])
 if (root/'tests/k1_sync_lifetime_test.c').exists():
  run('k1-sync-c',['clang',*cflags,'-c',root/'tests/k1_sync_lifetime_test.c','-o',out/'k1-sync.o'])
  run('k1-sync-link',['clang++',*flags,out/'k1-sync.o',san/'dsp_dreams_cpp.o',*objects,'-o',out/'k1-sync.bin'])
  run('k1-sync',[out/'k1-sync.bin'])
 run('map-build',['clang',*cflags,root/'base/tests/dreams_backup_map_test.c','-o',out/'map.bin'])
 run('map',[out/'map.bin',san/'dreams-map-test.mddb'])
 screen=out/'screens';screen.mkdir();run('ui-help',[san/'mutable-dreams-host',root/'tests/space-lfo25-ui.txt',screen])
 run('web-build',[sys.executable,'-B',root/'tools/build_local.py','web'])
 html=out/'preview/Mutable-Dreams-2.5-Space-LFO-Prototype.html'
 run('package',[sys.executable,'-B',root/'tools/package_web.py',html,'--public-links'])
 for name in ['device_editor','device_snapshot_errors','patch_file_names','range_controls','page_shortcuts']:
  run('web-'+name,['node',root/f'tests/{name}.mjs',html])
 run('factory-wasm',['node',root/'tests/web_factory_pack25.mjs',out/'wasm/dreams.wasm',local/'outputs/Mutable-Dreams-2.5-Entwicklung-20261201/Tools/Factory312-reference.raw',out/'Factory-Recall.json'])
 assert manifest(root)==report['candidate_sources'] and manifest(ref)==report['reference_sources'],'Source changed during qualification'
 report['html']={'file':str(html),'sha256':sha(html)};report['pass']=True
except BaseException as e:
 report['error']=repr(e);raise
finally:
 report['ended']=datetime.datetime.now().astimezone().isoformat();(out/'Report.json').write_text(json.dumps(report,indent=2)+'\n');(ev/'Host-Report.json').write_text(json.dumps(report,indent=2)+'\n')
if report['pass']:
 (out/'RUNNING').unlink()
 r=subprocess.run([sys.executable,'-B',str(local/'Tools/Speicherpflege/care.py'),'register-test','--directory',str(out),'--project','mutable-dreams-25','--platform','arm64','--key','space-lfo-host'],capture_output=True,text=True,cwd=local)
 (ev/'Storage-Receipt.txt').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stdout+r.stderr
 print('PASS: protected evidence '+str(ev),flush=True)
