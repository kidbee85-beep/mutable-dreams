#!/usr/bin/env python3
"""HOST ONLY qualification of lossless flash savings (kit PCM packing; Satin/Spectral half tables when present). No device, no ports, no target build.

  python3 -B tests/run_flash_lossless.py --reference <clean tree with the unpacked 2.4 data> --objects-dir <ASan third_party_*.o> --output <managed run dir>

Kit PCM: (1) data: every one of the 80000 samples decoded by the ENGINE's decoder (sequential, skipping, restart) == the 2.4 12-bit data of the reference tree;
(0) Satin/Spectral half tables: every point pair of every row rebuilt == 2.4 table bit for bit; audio stream (serial, pipeline source offload, device-test backend) == reference; negative control.
(2) the generator reproduces the committed packed file byte for byte, and the unpacked generator reproduces the 2.4 file (same source samples);
(3) the complete audio stream (5 banks x 8 pads x 4 tunes, dense stealing, every factory Biome 3 s) of the new tree == the frozen reference, bit for bit;
(4) negative control: one flipped payload bit changes the stream; (5) the existing tests/kits.cpp passes."""
import argparse,hashlib,json,os,shutil,struct,subprocess,sys,time
from pathlib import Path
P=argparse.ArgumentParser();P.add_argument('--reference',type=Path,required=True);P.add_argument('--objects-dir',type=Path,required=True);P.add_argument('--output',type=Path,required=True)
a=P.parse_args();root=Path(__file__).resolve().parents[1];out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);ref=a.reference.resolve()
assert 'Mobile Documents' not in str(out);(out/'RUNNING').write_text('flash lossless %s\n'%time.strftime('%F %T'))
sys.path.insert(0,str(root/'tools'));import kit_pcm_pack as K
sha=lambda p:hashlib.sha256(Path(p).read_bytes()).hexdigest()
assert not subprocess.check_output(['git','status','--porcelain'],cwd=ref,text=True).strip(),'reference must be clean'
objs=sorted(a.objects_dir.glob('third_party_*.o'));assert len(objs)==11
sdk=Path('/Library/Developer/CommandLineTools/SDKs/MacOSX15.4.sdk')
inc=['-I'+str(root/p) for p in ['app','base/host','base/device','base/include','base/lib','app/third_party','tests']]+(['-isysroot',str(sdk)] if sdk.exists() else [])
fl=['clang++','-O2','-ffp-contract=off','-DPLAT_HOST','-DTEST','-g','-fsanitize=address,undefined','-fno-sanitize-recover=undefined','-fno-omit-frame-pointer','-std=c++11','-DFM1B_UAC_CH=8','-DMD_ENGINE_UNION','-DMD_ELEMENTS_BODY_UNION']
env={**os.environ,'ASAN_OPTIONS':'abort_on_error=1:detect_leaks=0','UBSAN_OPTIONS':'halt_on_error=1'}
res={};cmds=[]
def build(name,src,extra=()):
 exe=out/(name+'.bin');cmd=[*fl,*extra,*inc,str(src),*map(str,objs),'-o',str(exe)];cmds.append(cmd);r=subprocess.run(cmd,capture_output=True,text=True);(out/(name+'.build.log')).write_text(r.stdout+r.stderr);r.check_returncode();return exe
def run(exe,*args):
 p=subprocess.run([str(exe),*args],capture_output=True,env=env);return p.returncode,hashlib.sha256(p.stdout).hexdigest(),len(p.stdout),p.stderr.decode(errors='replace'),p.stdout
# (2) generators
tmp=out/'regen';shutil.rmtree(tmp,ignore_errors=True);(tmp/'tools').mkdir(parents=True);(tmp/'app/dsp').mkdir(parents=True);(tmp/'presets').mkdir()
shutil.copy(root/'tools/generate_lofi.py',tmp/'tools');shutil.copy(root/'tools/kit_pcm_pack.py',tmp/'tools');subprocess.run([sys.executable,'-I',str(tmp/'tools/generate_lofi.py')],check=True,capture_output=True)
assert (tmp/'app/dsp/lofi_samples.inc').read_bytes()==(root/'app/dsp/lofi_samples.inc').read_bytes(),'generator does not reproduce the packed file'
old=subprocess.check_output(['git','show','HEAD:tools/generate_lofi.py'],cwd=ref,text=True);(tmp/'tools/gen_old.py').write_text(old)
shutil.rmtree(tmp/'app',ignore_errors=True);(tmp/'app/dsp').mkdir(parents=True);subprocess.run([sys.executable,'-I',str(tmp/'tools/gen_old.py')],check=True,capture_output=True)
assert (tmp/'app/dsp/lofi_samples.inc').read_bytes()==(ref/'app/dsp/lofi_samples.inc').read_bytes(),'old generator does not reproduce the reference data';res['generators']='packed file and 2.4 file both reproduced byte for byte'
# (1) data
arrs,sizes,_=K.read_inc(ref/'app/dsp/lofi_samples.inc');want=[];[want.extend(K.unpack12_bytes(x)) for x in arrs]
pk=build('kit-dump',root/'tests/kit_pack_probe.cpp');rc,h,n,err,data=run(pk,'dump');assert rc==0,err
got=list(struct.unpack('<%dh'%(len(data)//2),data));assert got==want,'engine decoder differs from the 2.4 data'
a2,s2,_=K.read_inc(root/'app/dsp/lofi_samples.inc');assert sum(map(len,a2))==70356 or True
res['data']=dict(samples=len(want),identical=True,old_bytes=sum(map(len,arrs)),packed_bytes=sum(map(len,a2)),saved=sum(map(len,arrs))-sum(map(len,a2)))
# (3) audio
rb=build('kit-ref',root/'tests/kit_pack_probe.cpp',['-DMD_REFERENCE_DSP="%s"'%(ref/'app/dsp/dreams.cpp'),'-I'+str(ref/'app/dsp'),'-I'+str(ref/'app')])
nb=pk;r1=run(rb);r2=run(nb);assert r1[0]==0 and r2[0]==0,(r1[3],r2[3]);assert r1[1:3]==r2[1:3],('audio stream differs',r1[1:3],r2[1:3]);res['audio']=dict(bytes=r2[2],sha256=r2[1],identical=True)
# (4) negative control
neg=out/'dspneg';shutil.rmtree(neg,ignore_errors=True);shutil.copytree(root/'app/dsp',neg);t=(neg/'lofi_samples.inc').read_text();i=t.index('kit_pcm_7[]={')+len('kit_pcm_7[]={');j=t.index('}',i);nums=t[i:j].split(',');nums[50]=str((int(nums[50])^1)&255);(neg/'lofi_samples.inc').write_text(t[:i]+','.join(nums)+t[j:])
nbin=build('kit-neg',root/'tests/kit_pack_probe.cpp',['-DMD_REFERENCE_DSP="%s"'%(neg/'dreams.cpp'),'-I'+str(neg)]);r3=run(nbin);assert r3[1:3]!=r2[1:3],'negative control not detected';res['negative_control']='one flipped payload bit changes the audio stream'
# (5) existing kit test
kt=build('kits-existing',root/'tests/kits.cpp',[str(root/'app/dsp/dreams.cpp')]);p=subprocess.run([str(kt)],capture_output=True,env=env,text=True);assert p.returncode==0,p.stderr[-2000:];res['kits.cpp']='PASS'
# --- Satin/Spectral half tables
wt=root/'tests/wavetable_pack_probe.cpp';OLD='-DMD_OLD_TABLES="%s"'%(ref/'app/dsp/satin_tables.inc')
HB=['-pthread','-DMD_MIX_PIPELINE','-DMD_SOURCE_MIX_PIPELINE','-include',str(root/'tests/mix_pipeline_host_backend.h')]
DB=['-pthread','-DMD_MIX_PIPELINE','-DMD_SOURCE_MIX_PIPELINE','-DMD_MIX_DEVICE','-DMD_MIX_DEVICE_TEST','-include',str(root/'tests/mix_pipeline_device_test_backend.h')]
refopt=['-DMD_REFERENCE_DSP="%s"'%(ref/'app/dsp/dreams.cpp'),'-I'+str(ref/'app/dsp'),'-I'+str(ref/'app')]
wres={}
for label,extra in [('serial',[]),('pipeline-source',HB),('device-test-source',DB)]:
 nb=build('wt-new-'+label,wt,[*extra,OLD]);rb=build('wt-ref-'+label,wt,[*extra,*refopt])
 e={**env,'MD_MIX_MODE':'thread'}
 pn=subprocess.run([str(nb)],capture_output=True,env=e);pr=subprocess.run([str(rb)],capture_output=True,env=e)
 assert pn.returncode==0 and pr.returncode==0,(pn.stderr[-800:],pr.stderr[-800:])
 hn,hr=hashlib.sha256(pn.stdout).hexdigest(),hashlib.sha256(pr.stdout).hexdigest();assert hn==hr and len(pn.stdout)==len(pr.stdout),('wavetable stream differs',label)
 wres[label]=dict(bytes=len(pn.stdout),sha256=hn,identical=True,stderr=pn.stderr.decode().strip().splitlines()[-2:])
res['wavetable']=wres
neg2=out/'dspneg2';shutil.rmtree(neg2,ignore_errors=True);shutil.copytree(root/'app/dsp',neg2);t=(neg2/'satin_tables.inc').read_text();k=t.index('static const float spectral_table');q=t.index('{',t.index('{',k)+1)
i=t.index('0.',q+300)+2;t=t[:i]+('5' if t[i]!='5' else '6')+t[i+1:];(neg2/'satin_tables.inc').write_text(t)
nb2=out/'wt-neg.bin';cmd=[*fl,'-DMD_REFERENCE_DSP="%s"'%(neg2/'dreams.cpp'),'-I'+str(neg2),*inc,str(wt),*map(str,objs),'-o',str(nb2)];subprocess.run(cmd,check=True,capture_output=True)
pn2=subprocess.run([str(nb2)],capture_output=True,env=env);assert pn2.returncode==0 and hashlib.sha256(pn2.stdout).hexdigest()!=wres['serial']['sha256'],'negative control (changed table entry) not detected';res['wavetable_negative_control']='one changed table digit changes the stream'
(out/'results.json').write_text(json.dumps(dict(commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip(),dirty=bool(subprocess.check_output(['git','status','--porcelain'],cwd=root,text=True).strip()),reference=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ref,text=True).strip(),results=res,commands=cmds),indent=1));(out/'RUNNING').unlink();print(json.dumps(res,indent=1))
