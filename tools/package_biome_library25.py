#!/usr/bin/env python3
"""Private optional-Biome listening/library page, bound to verified files and device captures."""
from pathlib import Path
import argparse,ast,hashlib,html,json,shutil,wave,array,sys,math
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--pack',type=Path,required=True);p.add_argument('--freeze',type=Path,required=True);p.add_argument('--qa',type=Path,required=True);p.add_argument('--device-report',type=Path);p.add_argument('--out',type=Path,required=True);p.add_argument('--font-root',type=Path);p.add_argument('--listening-shift',type=int,default=0,choices=range(8),help='Optional exact power-of-two gain for separate 24-bit listening copies; originals stay untouched');a=p.parse_args()
sha=lambda b:hashlib.sha256(b).hexdigest();esc=lambda s:html.escape(str(s),quote=True)
root=a.out.resolve();assert root.is_relative_to(Path('/Users/christophlink/Developer/Codex').resolve()) or root.is_relative_to(Path('/Users/christophlink/Developer/ChatGPT').resolve());root.mkdir(parents=True,exist_ok=True)
def dest(relative):
 target=root/relative;assert target.resolve().is_relative_to(root),('Export target leaves local destination',relative)
 target.parent.mkdir(parents=True,exist_ok=True);return target

frozen=json.loads(a.freeze.read_text());qa=json.loads(a.qa.read_text());assert qa['pass'] and len(frozen)==len(qa['rows'])==12
pack_source=(a.pack/'source/build_pack.py').read_bytes()
intents={};recommendations={}
for node in ast.walk(ast.parse(pack_source.decode())):
 if isinstance(node,ast.Call) and isinstance(node.func,ast.Name) and node.func.id=='scene':
  name=ast.literal_eval(node.args[0]);intents[name]=ast.literal_eval(node.args[1]);recommendations[name]=ast.literal_eval(node.args[10])
report=json.loads(a.device_report.read_text()) if a.device_report else None
qualified=bool(report and report.get('pass') and report.get('baseline_restored'))
recordings={}
if qualified:
 for row in report['cases']:
  if row.get('verified_biome',{}).get('external_name') and row.get('recording') and not row['maximum_fx']:
   name=row['verified_biome']['external_name'];assert name not in recordings
   expected=next(v for v in frozen if v['name']==name);assert row['verified_biome']['patch_sha256']==expected['patch_sha256']
   recordings[name]=row['recording']
 assert set(recordings)=={row['name'] for row in frozen},'A complete device library requires all twelve exact Biome recordings'
manifest={'format':'mutable-dreams-optional-library','version':1,'artist':'Kid Bunka','firmware':'2.5 development','frozen_input_sha256':sha(a.freeze.read_bytes()),'engine_qa_sha256':sha(a.qa.read_bytes()),'device_report_sha256':sha(a.device_report.read_bytes()) if a.device_report else None,'device_gate_pass':qualified,'pack_source_sha256':sha(pack_source),'files':[]}
cards=[];colors=['#aaceb8','#ddc395','#a5beda','#c8b1d8','#86c2b4']
for i,row in enumerate(frozen):
 source=a.pack/'biomes'/Path(row['file']).name;raw=source.read_bytes();data=json.loads(raw);assert data['name']==row['name'] and sha(raw)==row['json_sha256'];assert sha(bytes(data['patch']))==row['patch_sha256']
 check=next(v for v in qa['rows'] if v['name']==row['name']);assert check['exactImport'] and check['seconds']==60 and check['json_sha256']==sha(raw)
 target=dest('Biomes/'+source.name);shutil.copy2(source,target);item={'name':data['name'],'json':'Biomes/'+source.name,'sha256':sha(raw),'patch_sha256':row['patch_sha256'],'engine_seconds':check['seconds']}
 audio='<p class="pending">FM-1 recording is being checked.</p>'
 if data['name'] in recordings:
  rec=recordings[data['name']];wav=Path(rec['file']);assert rec['post_gain_db']==0 and sha(wav.read_bytes())==rec['sha256']
  with wave.open(str(wav),'rb') as w:
   assert w.getnchannels()==2 and w.getsampwidth()==2 and w.getframerate()==44100 and w.getnframes()==rec['frames'] and w.getnframes()>=9*44100
   original_pcm=w.readframes(w.getnframes())
  shutil.copy2(wav,dest('Audio/'+wav.name));item['audio']='Audio/'+wav.name;item['audio_sha256']=rec['sha256'];item['post_gain_db']=0
  player=item['audio'];copy_label='Original USB stereo'
  if a.listening_shift:
   gain=1<<a.listening_shift;gain_db=20*math.log10(gain);samples=array.array('h',original_pcm)
   if sys.byteorder!='little':samples.byteswap()
   assert max(map(abs,samples))*gain<32768,'Listening copy would clip; choose a smaller common gain'
   pcm24=b''.join((n<<(8+a.listening_shift)).to_bytes(3,'little',signed=True) for n in samples)
   player='Listening/'+wav.stem+'-Listening.wav';monitor=dest(player)
   with wave.open(str(monitor),'wb') as w:w.setnchannels(2);w.setsampwidth(3);w.setframerate(44100);w.writeframes(pcm24)
   with wave.open(str(monitor),'rb') as w:
    assert w.getnframes()==rec['frames'] and w.getsampwidth()==3 and w.getnchannels()==2 and w.getframerate()==44100
    check=w.readframes(w.getnframes());assert check==pcm24
   assert all(int.from_bytes(check[i*3:i*3+3],'little',signed=True)==n*(256*gain) for i,n in enumerate(samples))
   item.update(listening_audio=player,listening_audio_sha256=sha(monitor.read_bytes()),listening_gain_factor=gain,listening_gain_db=gain_db,listening_pcm_bits=24)
   copy_label=f'Listening copy +{gain_db:.1f} dB · same fixed gain for all Biomes'
  audio=f'<p class="source">Recorded on the FM-1 · default FX, AIR off<br>{esc(copy_label)}</p><audio controls preload="none" src="{esc(player)}" aria-label="FM-1 recording of {esc(data["name"])}"></audio>'
  if a.listening_shift:audio+=f'<a class="source" href="{esc(item["audio"])}" download>Download untouched original USB WAV</a>'
 color=colors[i%len(colors)];angle=18+(i*19)%72
 art=f'<svg class="flower" viewBox="0 0 120 120" aria-hidden="true"><circle cx="60" cy="60" r="47" fill="none" stroke="currentColor" opacity=".18"/><g fill="none" stroke="currentColor" stroke-width="1.3" transform="rotate({angle} 60 60)">'+''.join(f'<ellipse cx="60" cy="42" rx="13" ry="29" transform="rotate({k*60} 60 60)"/>' for k in range(6))+'</g><circle cx="60" cy="60" r="5" fill="currentColor"/></svg>'
 cards.append(f'<article class="card" style="--accent:{color}"><div class="card-top"><span class="number">{i+1:02d} / 12</span>{art}</div><h2>{esc(data["name"])}</h2><p class="intent">{esc(intents[data["name"]])}</p><p class="suggested"><strong>Try:</strong> {esc(recommendations[data["name"]])} Global controls stay as you set them.</p>{audio}<a class="button" href="{esc(item["json"])}" download>Download Biome <span aria-hidden="true">↓</span></a></article>');manifest['files'].append(item)
fontcss=''
if a.font_root:
 for name in ['TitilliumWeb-Regular.ttf','TitilliumWeb-SemiBold.ttf']:
  source=a.font_root/name;assert source.is_file();shutil.copy2(source,dest('Fonts/'+name))
 license=a.font_root/'Titillium-OFL.txt';assert license.is_file();shutil.copy2(license,dest('Fonts/Titillium-OFL.txt'))
 fontcss="@font-face{font-family:Titillium;src:url('Fonts/TitilliumWeb-Regular.ttf')}@font-face{font-family:Titillium;src:url('Fonts/TitilliumWeb-SemiBold.ttf');font-weight:600}"
style=fontcss+'''*{box-sizing:border-box}html{color-scheme:dark;scroll-behavior:smooth}body{margin:0;background:#080d15;color:#f9f7ec;font:18px/1.6 Titillium,system-ui,sans-serif;background-image:radial-gradient(ellipse at 85% 0,#29453d55,transparent 45%),radial-gradient(ellipse at 0 42%,#34345a44,transparent 40%)}main,footer{max-width:1180px;margin:auto;padding:32px 32px 60px}.eyebrow,.number{text-transform:uppercase;letter-spacing:.16em;font-size:12px;color:#ddc395}header{padding:40px 0 35px;max-width:850px}h1{font:clamp(44px,7vw,80px)/1.07 Georgia,serif;letter-spacing:-.03em;margin:19px 0 24px}h1 em{color:#aaceb8;font-weight:400}h2{font:29px/1.15 Georgia,serif;letter-spacing:-.02em;color:var(--accent);margin:4px 0 16px}p{color:#b4c3c9}header>p{max-width:690px;font-size:21px}.tag{display:inline-block;border:1px solid #aaceb855;border-radius:22px;padding:7px 15px;color:#aaceb8;font-size:14px}.guide{background:#101b25b8;border:1px solid #aaceb831;border-radius:28px 8px;padding:24px 30px;margin:10px 0 32px}.guide summary{cursor:pointer;color:#f9f7ec;font-size:21px}.guide ol{padding-left:24px;color:#b4c3c9}.guide li{padding:6px 0}.guide strong{color:#f9f7ec}.guide p{font-size:16px;margin-bottom:0}.grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:22px}.card{display:flex;flex-direction:column;background:linear-gradient(145deg,#172633dd,#101b25d9);border:1px solid #c8d6d82b;border-radius:30px 9px;padding:22px}.card-top{display:flex;align-items:center;justify-content:space-between;height:100px;margin-bottom:10px}.flower{width:98px;height:98px;color:var(--accent)}.intent{font-size:17px;margin-top:0;flex:1}.suggested{font-size:14px;line-height:1.5;color:#ddc395}.source,.pending{font-size:13px;color:#aaceb8;line-height:1.45;margin:12px 0}audio{display:block;width:100%;height:42px;margin:0 0 18px}.button{display:flex;justify-content:space-between;align-items:center;border:1px solid #aaceb850;border-radius:13px;color:#f9f7ec;text-decoration:none;padding:11px 15px;font-weight:600}.button:hover{background:#aaceb818}.button:focus-visible,summary:focus-visible,audio:focus-visible{outline:3px solid #ddc395;outline-offset:5px}.note{font-size:15px;max-width:850px;margin:26px 0;color:#b4c3c9}footer{border-top:1px solid #aaceb82b;font-size:15px;padding-top:24px}footer p{margin:4px 0}a{color:#aaceb8}@media(max-width:900px){.grid{grid-template-columns:repeat(2,minmax(0,1fr))}}@media(max-width:560px){main,footer{padding:22px 18px 36px}header{padding:20px 0}header>p{font-size:18px}.grid{grid-template-columns:1fr;gap:17px}.card{padding:22px}.guide{padding:20px}h1{font-size:48px}.card-top{height:80px}.flower{height:84px;width:84px}}@media(prefers-reduced-motion:reduce){html{scroll-behavior:auto}}'''
recording_note=f'Listening copies use the same fixed +{20*math.log10(1<<a.listening_shift):.1f} dB gain for all twelve worlds, without individual normalization. Original USB recordings are linked separately and unchanged. These low-level captures are listening sketches, not final mastered demos.' if a.listening_shift else 'Original USB recordings may be quiet at the captured Master position; no gain has been added.'
status='The scoped FM-1 checks passed. Listening feedback is still welcome.' if qualified else 'Private preview. FM-1 checks are in progress.'
page='<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Twelve more worlds · Mutable Dreams</title><style>'+style+'</style><main><header><span class="eyebrow">Mutable Dreams · Optional Biome collection · 2.5 development</span><h1>Twelve more worlds.<br><em>Room to wander.</em></h1><p>Breathing reeds. Glass in uneven circles. A low room of overtones. Choose a world and make it your own.</p><span class="tag">'+status+'</span></header><details class="guide" open><summary>Open a world. Keep your own.</summary><ol><li><strong>Export or save your current Biome first.</strong> Use the private 2.5 Web Studio or its matching FM-1 editor, and stop playback.</li><li>Download a Biome below, then choose <strong>Import patch</strong>. Browser mode loads it in the browser; a connected editor loads the current live Biome on the FM-1.</li><li>Start at a comfortable Master level and press Play. To keep your version, choose your own User Bank slot and Save explicitly.</li></ol><p>AIR/Shimmer, Tempo Range and Master keep your chosen global settings. Granular settings are in the file; a live granular recording is not stored. Names use up to 23 printable ASCII characters.</p></details><div class="grid">'+''.join(cards)+'</div><p class="note">The 60-second engine checks passed for all twelve worlds. A short device recording shows only the captured passage. It does not replace listening through a complete arrangement or checking your own edited combinations. '+recording_note+'</p></main><footer><p>Created by <strong>Kid Bunka</strong> · Mutable Dreams</p><p>Thank you to Sarmiento and everyone helping the project grow.</p></footer></html>'
dest('index.html').write_text(page);dest('Manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
for item in manifest['files']:
 assert sha(dest(item['json']).read_bytes())==item['sha256']
 if 'audio' in item:assert sha(dest(item['audio']).read_bytes())==item['audio_sha256']
 if 'listening_audio' in item:assert sha(dest(item['listening_audio']).read_bytes())==item['listening_audio_sha256']
print(json.dumps({'page':str(root/'index.html'),'biomes':len(cards),'verified_device_recordings':len(recordings),'device_gate_pass':qualified},indent=2))
