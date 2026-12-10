#!/usr/bin/env python3
from pathlib import Path
import base64,json,sys,shutil,os,re,hashlib
from html.parser import HTMLParser
from urllib.parse import urlsplit,urljoin,unquote
import html
R=Path(__file__).resolve().parents[1];out=Path(sys.argv[1]);
if out.resolve().is_relative_to(R.resolve()):raise SystemExit('Export must be outside the source repository')
out.parent.mkdir(parents=True,exist_ok=True)
s=(R/'web/index.html').read_text();w=(R/'web/app_worklet.js').read_text()+(R/'web/worklet.js').read_text().replace('import "./app_worklet.js";','')
catalog=(R/'presets/catalog.json').read_text();counts=json.loads(catalog)
assert s.count('__LIVING_VISUALIZER__')==1
s=s.replace('__LIVING_VISUALIZER__',(R/'web/visualizer-section.html').read_text())
s=s.replace('__MUSICAL_BIOMES__',str(len(counts['biomes'])-1)).replace('__TONE_COUNT__',str(len(counts['tones'])))
s=s.replace('__RANGE_CONTROLS__',(R/'web/range-controls.js').read_text())
s=s.replace('__PATCH_PREVIEW__',(R/'web/patch-preview.js').read_text())
s=s.replace('__TONE_FILTER__',(R/'web/tone-filter.js').read_text())
assert s.count('__MD_BRAND__')==1,'WebStudio brand placeholder must occur once'
s=s.replace('__MD_BRAND__',(R/'web/md-brand.css').read_text())
extra_catalog=json.loads((R/'presets/extra-biomes/catalog.json').read_text());extra_worlds=[]
for entry in extra_catalog['biomes']:
 source=(R/'presets/extra-biomes'/entry['file']).resolve()
 if not source.is_relative_to((R/'presets/extra-biomes').resolve()):raise SystemExit('Extra Biome leaves source directory')
 text=source.read_text()
 if hashlib.sha256(source.read_bytes()).hexdigest()!=entry['sha256']:raise SystemExit('Extra Biome hash mismatch: '+entry['file'])
 extra_worlds.append(dict(entry,text=text))
s=s.replace('__EXTRA_BIOMES__',json.dumps(extra_worlds).replace('<','\\u003c'))

s=s.replace('__DEVICE_BACKUP__',(R/'web/device-backup.js').read_text()).replace('__DEVICE_EDITOR__',(R/'web/device-editor.js').read_text()).replace('__DEVICE_UI__',(R/'web/device-ui.js').read_text())
s=s.replace('__DEV_PATCHES__',(R/'presets/development-patches.json').read_text()).replace('__CATALOG__',catalog).replace('__WASM__',base64.b64encode((Path(os.environ.get('MD_BUILD_ROOT',str(R/'app/build')))/'wasm/dreams.wasm').read_bytes()).decode()).replace('__WORKLET__',json.dumps(w)).replace('__SCREEN__','data:image/png;base64,'+base64.b64encode((R/'assets/live.png').read_bytes()).decode());captions=out.parent/'Mutable-Dreams-Tutorial.vtt'
if captions.exists():s=s.replace('src="Mutable-Dreams-Tutorial.vtt"','src="data:text/vtt;base64,'+base64.b64encode(captions.read_bytes()).decode()+'"')
# The template links its shared site styles and player script. Include those
# small assets beside local exports too, preserving defer and script order.
linked=set(re.findall(r'<(?:link|script)\b[^>]*(?:href|src)=["\'](assets/[^"\']+\.(?:css|js))["\']',s))
for relative in sorted(linked):
 source=(R/relative).resolve();target=out.parent/relative
 if not source.is_relative_to((R/'assets').resolve()) or not source.is_file():
  raise SystemExit('Missing or external site asset: '+relative)
 if not target.resolve().is_relative_to(out.parent.resolve()):
  raise SystemExit('Export asset leaves destination: '+relative)
 target.parent.mkdir(parents=True,exist_ok=True)
 if source!=target.resolve():shutil.copy2(source,target)
# Local typography, its licence, and the existing botanical photograph are
# part of the Studio's design, including offline candidate packages.
for relative in ('assets/TitilliumWeb-Regular.ttf','assets/TitilliumWeb-SemiBold.ttf','assets/OFL-TitilliumWeb.txt','radio-fern.jpg'):
 source=(R/relative).resolve();target=out.parent/relative
 if not source.is_relative_to(R.resolve()) or not source.is_file():
  raise SystemExit('Missing Studio design asset: '+relative)
 target.parent.mkdir(parents=True,exist_ok=True)
 if source!=target.resolve():shutil.copy2(source,target)
# Versioned, explicitly permitted visual-only modules and original credit art.
for name in ('host-adapter.js','glyph-renderer.js','glyph-atlas.js','visualizer.css','Sarmiento-Audio-Bazar.jpg','NOTICE.txt'):
 relative=Path('assets/visualizer')/name;source=(R/relative).resolve();target=out.parent/relative
 if not source.is_relative_to((R/'assets/visualizer').resolve()) or not source.is_file():raise SystemExit('Missing visualizer asset: '+name)
 if not target.resolve().is_relative_to(out.parent.resolve()):raise SystemExit('Visualizer asset leaves destination')
 target.parent.mkdir(parents=True,exist_ok=True)
 if source!=target.resolve():shutil.copy2(source,target)
out.write_text(s);print(out)

# Private2.0 guides share the firmware-rendered screenshots; no network needed.
for guide in (R/'web/guides').glob('*.html') if (R/'web/guides').exists() else []:
 shutil.copy2(guide,out.parent/guide.name)
 if guide.name=="Journey-Guide.html":
  dest=out.parent/guide.name;dest.write_text(dest.read_text().replace("Mutable-Dreams-2.0-Journey.html",out.name))
 if guide.name=="Creative-Guide.html":
  dest=out.parent/guide.name;dest.write_text(dest.read_text().replace("Mutable-Dreams-2.0-Creative.html",out.name).replace("Mutable-Dreams-2.0.html",out.name))
 if guide.name in ("Grain-Guide.html","MIDI-Performance.html"):
  dest=out.parent/guide.name;dest.write_text(dest.read_text().replace("__WEB_STUDIO_FILE__",out.name))
 if guide.name=="MIDI-Guide.html":
  dest=out.parent/guide.name;dest.write_text(dest.read_text().replace("Mutable-Dreams-2.0-Journey.html",out.name))
if (R/'assets/journey').exists():
 (out.parent/'Screenshots').mkdir(exist_ok=True)
 for shot in (R/'assets/journey').glob('*.png'):shutil.copy2(shot,out.parent/'Screenshots'/shot.name)

if (R/'assets/creative').exists():
 (out.parent/'Screenshots').mkdir(exist_ok=True)
 for shot in (R/'assets/creative').glob('*.png'):shutil.copy2(shot,out.parent/'Screenshots'/shot.name)

# A private instrument export can use the published support site instead of
# presenting broken local manual, recovery and demo links. Keep inline engine
# code unchanged; make missing decorative CSS assets explicit online references.
if '--public-links' in sys.argv:
 public='https://kidbee85-beep.github.io/mutable-dreams/'
 rewritten=[]
 # CSS URLs resolve relative to the stylesheet, including ../ artwork paths.
 for css in (out.parent/'assets').glob('*.css'):
  text=css.read_text();edits=[]
  for match in re.finditer(r"url\(\s*([\"']?)([^\"')]+)\1\s*\)",text):
   value=html.unescape(match[2].strip());parts=urlsplit(value)
   if not parts.path or parts.scheme or parts.netloc:continue
   if (css.parent/unquote(parts.path)).resolve().is_file():continue
   replacement=urljoin(urljoin(public,css.relative_to(out.parent).as_posix()),value)
   edits.append((match.start(2),match.end(2),replacement));rewritten.append({'page':css.relative_to(out.parent).as_posix(),'kind':'css-url','from':value,'to':replacement})
  for start,end,value in sorted(edits,reverse=True):text=text[:start]+value+text[end:]
  css.write_text(text)
 for page in [out,*[p for p in out.parent.glob('*.html') if p!=out]]:
  text=page.read_text();starts=[0]
  for match in re.finditer('\n',text):starts.append(match.end())
  edits=[]
  class References(HTMLParser):
   def handle_starttag(self,tag,attrs):
    if tag not in ('a','img','audio','video','source','track','iframe','link','script'):return
    raw=self.get_starttag_text();line,col=self.getpos();offset=starts[line-1]+col
    if tag=='script' and dict(attrs).get('src')=='assets/radio-player.js':
     at=offset+raw.rfind('>');edits.append((at,at,' data-support-base="'+public+'"'))
     rewritten.append({'page':page.name,'kind':'dynamic-radio-support-base','from':'radio.html','to':urljoin(public,'radio.html')})
    for match in re.finditer(r"(?<!\S)(?:href|src|poster)\s*=\s*([\"'])(.*?)\1",raw):
     value=html.unescape(match[2]);parts=urlsplit(value)
     if not parts.path or parts.scheme or parts.netloc:continue
     target=(page.parent/unquote(parts.path)).resolve()
     if target.is_file():
      if target.suffix not in ('.js','.css') or not target.is_relative_to((out.parent/'assets').resolve()):continue
      version=hashlib.sha256(target.read_bytes()).hexdigest()[:12]
      replacement=html.escape(value+('&' if parts.query else '?')+'mdasset='+version,quote=True)
      edits.append((offset+match.start(2),offset+match.end(2),replacement));continue
     replacement=html.escape(urljoin(public,value),quote=True)
     edits.append((offset+match.start(2),offset+match.end(2),replacement))
     rewritten.append({'page':page.name,'from':value,'to':html.unescape(replacement)})
   handle_startendtag=handle_starttag
  References(convert_charrefs=False).feed(text)
  for start,end,value in sorted(edits,reverse=True):text=text[:start]+value+text[end:]
  page.write_text(text)
 (out.parent/'Public-support-links.json').write_text(json.dumps({'public_support_site':public,'rewritten':rewritten},indent=2)+'\n')
