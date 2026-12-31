#!/usr/bin/env python3
"""Extract native persistent state from a verified KurstBlinds 64 KiB dump. Offline only."""
import argparse, hashlib, json, struct, zipfile
from pathlib import Path
SIZE=65536; BASE=0xf000; ID_OFFSET=0xa3fc
STOCK='9cf5dfde5715c28d52dd9a4bd8865836325b39c82c7f642f122959198d593413'
R16='b2f0513609c35c68dfddc0252a5f326a1b44ac72ef0397ceff99a4fe07b6433a'
R17='4c29d535a3557bb8da166b9db6248fc7d302592c4931082cec2d0f3afa9ffee0'
PROFILES={STOCK:'stock-AC1109',R16:'R16',R17:'R17',
 '999641e2525b0097652b7e79bdb168a601aba7d1c3f08cbe3a04c0fa38eed37e':'R14',
 '9674f64d807f29b667a71c4b192faae14a028d58e86b37e186840e8e9210c105':'R14a',
 'a6716b74d36cb9d003e3c2620b4ffd60247acf9224be1333ff658aa32796d1ac':'R15'}
def sha(b):return hashlib.sha256(b).hexdigest()
def require(ok,msg):
    if not ok: raise ValueError(msg)
def read_dump(path):
    p=Path(path)
    if p.suffix.lower()=='.zip':
        with zipfile.ZipFile(p) as z:
            for n in ('flash.bin','SHA256SUMS.txt'):
                require(z.namelist().count(n)==1,'Missing or duplicate backup member '+n)
            require(z.getinfo('flash.bin').file_size==SIZE,'Invalid backup length')
            require(z.getinfo('SHA256SUMS.txt').file_size<=4096,'Invalid manifest length')
            b=z.read('flash.bin'); lines=z.read('SHA256SUMS.txt').decode().splitlines()
            require(lines==[sha(b)+'  flash.bin'],'Backup checksum mismatch')
    else:b=p.read_bytes()
    require(len(b)==SIZE,'Expected exact 64 KiB flash dump');return b
def profile(b):
    c=bytearray(b[:BASE]);c[ID_OFFSET:ID_OFFSET+4]=b'\xff'*4
    name=PROFILES.get(sha(c));require(name is not None,'Unsupported or mixed executable image; no migration')
    i=struct.unpack_from('<I',b,ID_OFFSET)[0]
    require(i==0xffffffff if name.startswith('stock') else i not in (0,0xffffffff),'Invalid image identity field')
    return name,i if not name.startswith('stock') else None
def inspect_state(b):
    require(len(b)==4096,'Bad persistence size'); t=b[0x400:0x600]; c=b[0x600:0x618]; pos=struct.unpack_from('<I',b,0x800)[0]; n=t[160]; warnings=[]
    if n==255 and t[:164]==b'\xff'*164:n=0;warnings.append('Erased pairing table; native initialization expected')
    require(n<=20,'Invalid native remote count')
    slots=[]
    for i in range(n):
        rid,ref=struct.unpack_from('<II',t,i*8);require(rid not in (0,0xffffffff) and ref<=0xffffff,'Invalid active remote slot '+str(i));slots.append({'slot':i+1,'id':f'{rid:08X}','persisted_freshness_reference':ref})
    require(len({s['id'] for s in slots})==len(slots),'Duplicate active remote identities')
    if c==b'\xff'*24:
        cfg={'erased':True};warnings.append('Erased calibration/configuration; native initialization and calibration required')
    else:
        hi,lo,preset,magic=struct.unpack_from('<4I',c,8);require(magic==0x20210712 and c[0] in (0,1),'Invalid config magic/orientation')
        f=c[7]; ep=f&3; ep=((ep&1)<<1)|((ep&2)>>1) if c[0] else ep
        valid=(f&0x83)==0x83 and 150<=hi-lo<=0x7fffffff
        cfg={'erased':False,'orientation':c[0],'native_flags':f,'logical_endpoint_flags':ep,'calibrated':valid,'raw_upper':hi,'raw_lower':lo,'raw_preset':preset,'preset_flag':bool(f&4),'settings_bytes_1_to_6':c[1:7].hex(),'magic':f'{magic:08X}'}
        if (f&0x83)==0x83 and not valid:raise ValueError('Invalid calibrated span')
        if valid and not lo<=pos<=hi:warnings.append('Saved encoder position outside endpoints; preserve exactly; inspect mechanism before powered movement')
    return {'remotes':slots,'configuration':cfg,'saved_position_raw':pos,'opaque_factory_prefix_sha256':sha(b[:512]),'warnings':warnings}
def extract(b):
    name,i=profile(b); raw=b[BASE:];return {'schema':'kurstblinds-state-v1','source_sha256':sha(b),'source_profile':name,'telemetry_id':f'{i:08X}' if i is not None else None,'native_region_sha256':sha(raw),'native_region_hex':raw.hex(),'decoded':inspect_state(raw)}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('dump');p.add_argument('output');a=p.parse_args()
    state=extract(read_dump(a.dump));
    with Path(a.output).open('x',encoding='utf-8') as f:json.dump(state,f,indent=2);f.write('\n')
    print('Extracted private state:',state['source_profile'],len(state['decoded']['remotes']),'paired remotes; native area SHA256',state['native_region_sha256'])
    for w in state['decoded']['warnings']:print('WARNING:',w)
if __name__=='__main__':main()
