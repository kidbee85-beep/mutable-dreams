#!/usr/bin/env python3
"""2.5 K1 host proof: a SysEx stored-object snapshot (cmd 6 / cmd 8, read with cmd 5 over several requests, n7 legacy and
n8 generation-checked) must never report bytes that a USB restore overwrote in between, while the restore's scratch buffer IS
the snapshot buffer (APP_BACKUP_BUF). Usage: run_k1_snapshot.py HOST_BINARY guard|control
  guard   : the shipped app: once the buffer was overwritten every cmd 5 read answers 3 (offset 0, 224 and the last partial
            piece, n7 and n8); a restore refused before its first byte leaves the snapshot readable and unchanged; and a fresh
            complete snapshot afterwards reads back exactly the restored object / the live project.
  control : the same flow on a binary WITHOUT the protection: it must report the hazard (status 0 with changed bytes).
Every host process must exit 0 with nothing on stderr (ASAN/UBSAN halt_on_error=1 are set); anything else is a hard error.
Host simulator model of backup.c's first pass (plat_host.c sim_restore_image), not the real restore_rx."""
import subprocess,sys,tempfile,os,shutil
binary,mode=sys.argv[1],sys.argv[2]
tmp=tempfile.mkdtemp(prefix='k1snap')
env=dict(os.environ,ASAN_OPTIONS='halt_on_error=1:abort_on_error=0:detect_leaks=0',UBSAN_OPTIONS='halt_on_error=1:print_stacktrace=1')
def name_hex(s):b=s.encode()+bytes(24-len(s));return ' '.join('%02X'%x for x in b)
def run(script,tag):
    path=os.path.join(tmp,tag+'.txt');open(path,'w').write(script)
    r=subprocess.run([binary,path,tmp],capture_output=True,text=True,timeout=180,env=env)
    if r.returncode!=0 or r.stderr.strip() or 'FAIL' in r.stdout:
        sys.exit('HOST PROCESS FAILED (%s): exit %d\n--- stderr ---\n%s\n--- stdout tail ---\n%s'%(tag,r.returncode,r.stderr[-2000:],r.stdout[-2000:]))
    return r.stdout
def frames(out):return [l.split('sysex< ',1)[1].strip() for l in out.splitlines() if 'sysex<' in l]
def hexbytes(f):return [int(x,16) for x in f.split()]
def unpack(f):                                   # reply F0 7D 4D 44 cmd seq status {mask, up to 7 bytes}* F7 -> (status, data)
    b=hexbytes(f);status=b[6];d=[];i=7
    while i<len(b)-1:
        mask=b[i];i+=1;k=min(7,len(b)-1-i)
        for j in range(k):d.append(b[i+j]|((mask>>j)&1)<<7)
        i+=k
    return status,bytes(d)
save=lambda name,seq:f"sysex F0 7D 4D 44 0F {seq:02X} 00 00 00 02 {name_hex(name)} F7\nwait 400\n"
def off2(o):return '%02X %02X'%(o&127,o>>7)
def chunk(seq,o,gen=None):return f"sysex F0 7D 4D 44 05 {seq:02X} {off2(o)}"+('' if gen is None else ' %02X'%gen)+" F7\nsysex_out\n"
def reply(out,seq):
    m=[x for x in frames(out) if x.startswith('F0 7D 4D 44 05 %02X '%seq)];assert m,('no reply for seq',seq,out[-400:]);return unpack(m[-1])
def readall(seq0,size,gen=None):
    s="";o=0;n=0
    while o<size:s+=chunk(seq0+n,o,gen);o+=224;n+=1
    return s
def join(out,seq0,size):
    data=b'';o=0;n=0
    while o<size:
        st,d=reply(out,seq0+n);assert st==0,('chunk status',st,o);data+=d;o+=224;n+=1
    return data
fails=[]
def check(label,cond,detail=''):
    print(('ok   ' if cond else 'FAIL ')+label+(' '+detail if detail else ''))
    if not cond:fails.append(label)
# image B: another name in user slot 0. Its creation is itself checked.
out=run("wait 3400\nsysex_out\n"+save('BBBB',1)+"sysex_out\nbackup out:imgB.bin\n",'mkB')
assert 'F0 7D 4D 44 0F 01 00 F7' in frames(out),('save of image B not acknowledged',frames(out))
img=open(os.path.join(tmp,'imgB.bin'),'rb').read();assert len(img)>500,len(img)
bad_head=bytearray(img);bad_head[0]^=0xFF;open(os.path.join(tmp,'imgBhead.bin'),'wb').write(bad_head)
bad_crc=bytearray(img);bad_crc[len(img)//2]^=1;open(os.path.join(tmp,'imgBcrc.bin'),'wb').write(bad_crc)
SIZES={'cmd6':2632,'cmd8':2604}
LAST=lambda size:(size-1)//224*224
def flow(tag,kind,restore,rc):
    size=SIZES[kind];snap='sysex F0 7D 4D 44 06 04 03 F7\n' if kind=='cmd6' else 'sysex F0 7D 4D 44 08 04 F7\n'
    pre="wait 3400\nsysex_out\n"+save('AAAA',1)+"sysex_out\n"+snap
    out1=run(pre+"sysex_out\n"+readall(0x10,size)+"sysex_out\n"+restore+"expect restore_rc %d\n"%rc+
             chunk(0x40,0)+chunk(0x41,224)+chunk(0x42,LAST(size)),tag)
    # frames: the snapshot reply, the 12-ish first reads, then the three after-restore reads (the reply list is in order)
    first=join(out1,0x10,size)
    after=[reply(out1,s) for s in (0x40,0x41,0x42)]
    return first,after,out1
same=lambda a,b:a==b
for kind in ('cmd6','cmd8'):
    first,after,_=flow('good-'+kind,kind,"restore out:imgB.bin\n",0)
    sts=[a[0] for a in after]
    if mode=='guard':
        check(f'{kind}: valid restore in between -> offsets 0, 224 and the last piece all answer 3',sts==[3,3,3],str(sts))
    else:
        moved=[a[0]==0 and a[1]!=first[o:o+224] for a,o in zip(after,(0,224,LAST(SIZES[kind])))]
        check(f'{kind}: control (no protection) reports changed bytes as valid at offsets 0/224/last',all(moved) or any(moved),str([a[0] for a in after])+str(moved))
    first,after,_=flow('crc-'+kind,kind,"restore out:imgBcrc.bin\n",5)
    sts=[a[0] for a in after]
    if mode=='guard':check(f'{kind}: restore REFUSED after its first bytes (CRC) -> all answer 3',sts==[3,3,3],str(sts))
    else:check(f'{kind}: control reports bytes of a refused restore as valid',any(a[0]==0 and a[1]!=first[o:o+224] for a,o in zip(after,(0,224,LAST(SIZES[kind])))),str(sts))
    first,after,_=flow('head-'+kind,kind,"restore out:imgBhead.bin\n",3)
    ok=[a[0]==0 and a[1]==first[o:o+224] for a,o in zip(after,(0,224,LAST(SIZES[kind])))]
    check(f'{kind}: restore refused before any byte (head) -> offsets 0/224/last unchanged and readable',all(ok),str(ok))
# fresh complete snapshot after a detected overwrite must read back exactly the restored object / the live project (guard only)
if mode=='guard':
    s="wait 3400\nsysex_out\n"+save('AAAA',1)+"sysex F0 7D 4D 44 06 04 03 F7\nsysex_out\n"+chunk(0x10,0)+"restore out:imgB.bin\nexpect restore_rc 0\n"+chunk(0x11,0)+ \
      "sysex F0 7D 4D 44 06 05 03 F7\nsysex_out\n"+readall(0x20,2632)
    out=run(s,'fresh6');st0,_=reply(out,0x10);st1,_=reply(out,0x11);data=join(out,0x20,2632)
    check('cmd6: before the restore the read works, right after it answers 3, a FRESH snapshot reads back completely',(st0,st1)==(0,3) and len(data)==2632,'%s %s %d'%(st0,st1,len(data)))
    check('cmd6: the fresh snapshot is the RESTORED object (magic BUDM, name BBBB)',data[:4]==b'BUDM' and data[4:8]==b'BBBB',repr(data[:12]))
    # cmd 8 with generation: n8 correct generation works before, wrong generation answers 3, after the restore the old generation answers 3,
    # a new cmd 8 gives a new generation and a complete read equal to cmd 4 (the live patch).
    s="wait 3400\nsysex_out\n"+save('AAAA',1)+"sysex F0 7D 4D 44 08 07 F7\nsysex_out\n"
    out0=run(s,'gen0');f=[x for x in frames(out0) if x.startswith('F0 7D 4D 44 08 07 ')][-1];st,d=unpack(f)
    size_,crc_,gen=int.from_bytes(d[0:4],'little'),int.from_bytes(d[4:8],'little'),int.from_bytes(d[8:12],'little')
    s=s+chunk(0x30,0,gen)+chunk(0x31,0,(gen+1)&127)+"restore out:imgB.bin\nexpect restore_rc 0\n"+chunk(0x32,0,gen)+chunk(0x33,0)+ \
      "sysex F0 7D 4D 44 08 08 F7\nsysex_out\n"+readall(0x50,2604)
    out=run(s,'gen1')
    f2=[x for x in frames(out) if x.startswith('F0 7D 4D 44 08 08 ')][-1];st2,d2=unpack(f2);gen2=int.from_bytes(d2[8:12],'little')
    a,b,c,d_=(reply(out,x)[0] for x in (0x30,0x31,0x32,0x33))
    check('cmd8: n8 with the right generation reads (0), a wrong generation answers 3',(a,b)==(0,3),f'{a} {b}')
    check('cmd8: after the restore the OLD generation answers 3 and so does legacy n7',(c,d_)==(3,3),f'{c} {d_}')
    check('cmd8: a new snapshot has a new generation',gen2!=gen,f'{gen} {gen2}')
    snap=join(out,0x50,2604)
    s2="wait 3400\nsysex_out\n"+save('AAAA',1)+"restore out:imgB.bin\nexpect restore_rc 0\nsysex_out\n"
    live=b'';o=0;n=0
    while o<2604:s2+="sysex F0 7D 4D 44 04 %02X %s F7\nsysex_out\n"%(0x60+n,off2(o));o+=224;n+=1
    outl=run(s2,'live');o=0;n=0
    while o<2604:
        m=[x for x in frames(outl) if x.startswith('F0 7D 4D 44 04 %02X '%(0x60+n))][-1];live+=unpack(m)[1];o+=224;n+=1
    check('cmd8: the complete fresh snapshot equals the live patch (cmd 4) after the restore',snap==live and len(snap)==2604,'%d %d'%(len(snap),len(live)))
print('RESULT',mode,'FAILED' if fails else 'PASSED');shutil.rmtree(tmp,ignore_errors=True);sys.exit(1 if fails else 0)
