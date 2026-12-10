#!/usr/bin/env python3
"""Lossless block-delta packing of the Lo-Fi kit's 12-bit PCM (2.5 flash saving). MIT OR GPL-3.0-only.

Format (per sample array, decoded by kit_pair() in app/dsp/lofi_kit.inc), blocks of 32 samples (the last one may be shorter):
  byte0 = (w << 4) | (first >> 8)   first = the block's first sample as 12-bit two's complement, byte1 = first & 255
  then (n-1) deltas of w bits each (w in 0..13, two's complement, LSB first, consecutive bits), padded to a whole byte.
  Two zero bytes follow the last block of every array (the decoder may read up to two bytes past a block's payload).
No block depends on another one: every block restarts at its raw first sample, so decoding is exact and a voice that starts at sample 0
and moves forward only ever decodes each block once.

  python3 tools/kit_pcm_pack.py convert app/dsp/lofi_samples.inc [out.inc]   old 12-bit inc -> packed inc, decode-verified
  python3 tools/kit_pcm_pack.py verify  old.inc packed.inc                    every sample of the two files identical
"""
import re,sys
from pathlib import Path
BLOCK=32
def unpack12_bytes(b):
    s=[]
    for i in range(0,len(b),3):
        p0,p1,p2=b[i:i+3]
        for v in ((p0<<4)|(p1>>4),((p1&15)<<8)|p2):s.append((v^2048)-2048)
    return s
def pack_array(samples):
    out=bytearray()
    for start in range(0,len(samples),BLOCK):
        blk=samples[start:start+BLOCK];d=[blk[i]-blk[i-1] for i in range(1,len(blk))]
        w=0
        while d and not all(-(1<<(w-1))<=x<(1<<(w-1)) if w else x==0 for x in d):w+=1
        assert w<=13
        first=blk[0]&4095;out+=bytes([(w<<4)|(first>>8),first&255])
        bits=0;nb=0;payload=bytearray()
        for x in d:
            bits|=(x&((1<<w)-1))<<nb;nb+=w
            while nb>=8:payload.append(bits&255);bits>>=8;nb-=8
        if nb:payload.append(bits&255)
        out+=payload
    out+=b'\0\0'
    return bytes(out)
def unpack_array(data,count):
    s=[];p=0
    while len(s)<count:
        n=min(BLOCK,count-len(s));w=data[p]>>4;first=(((data[p]&15)<<8)|data[p+1]);first=(first^2048)-2048;p+=2
        cur=first;s.append(cur);bit=0
        for _ in range(n-1):
            v=0
            if w:
                byte=bit>>3;sh=bit&7;v=((data[p+byte]|(data[p+byte+1]<<8)|(data[p+byte+2]<<16))>>sh)&((1<<w)-1)
                if v>>(w-1):v-=1<<w
            cur+=v;s.append(cur);bit+=w
        p+=(( (n-1)*w)+7)//8
    assert data[p:]==b'\0\0',data[p:]
    return s
def read_inc(path):
    t=Path(path).read_text()
    arrs=re.findall(r'static const uint8_t (kit_pcm_\d+)\[\]=\{([^}]*)\}',t)
    sizes=[int(x) for x in re.findall(r'\{kit_pcm_\d+,(\d+)\}',t)]
    return [bytes(int(x) for x in body.replace('\n','').split(',') if x.strip()) for _,body in arrs],sizes,t
def write_packed(samples_list,path):
    lines=['/* Generated original PCM: tools/generate_lofi.py + tools/kit_pcm_pack.py. MIT OR GPL-3.0-only. 12-bit samples, lossless 32-sample block-delta packing (format: tools/kit_pcm_pack.py). */']
    packed=[pack_array(s) for s in samples_list]
    for i,b in enumerate(packed):lines+=['static const uint8_t kit_pcm_'+str(i)+'[]={',','.join(map(str,b)),'};']
    lines+=['struct KitSample {const uint8_t *data;unsigned size;};','static const KitSample kit_samples[%d]={'%len(packed)+','.join('{kit_pcm_%d,%d}'%(i,len(s)) for i,s in enumerate(samples_list))+'};']
    Path(path).write_text('\n'.join(lines)+'\n');return sum(map(len,packed))
if __name__=='__main__':
    cmd=sys.argv[1]
    if cmd=='convert':
        arrs,sizes,_=read_inc(sys.argv[2]);S=[unpack12_bytes(a) for a in arrs]
        assert [len(s) for s in S]==sizes
        out=sys.argv[3] if len(sys.argv)>3 else sys.argv[2]
        n=write_packed(S,out);arrs2,sizes2,_=read_inc(out)
        assert sizes2==sizes and all(unpack_array(a,len(s))==s for a,s in zip(arrs2,S)),'decode mismatch'
        print('packed bytes',n,'(was',sum(map(len,arrs)),') samples',sum(sizes),'verified lossless')
    elif cmd=='verify':
        a1,s1,_=read_inc(sys.argv[2]);a2,s2,_=read_inc(sys.argv[3])
        assert s1==s2 and all(unpack12_bytes(x)==unpack_array(y,n) for x,y,n in zip(a1,a2,s1));print('identical:',sum(s1),'samples in',len(s1),'arrays')
