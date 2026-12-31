#!/usr/bin/env python3
"""Build an offline R16/R17 image for the SAME physical blind. Never communicates with hardware."""
import argparse,json,struct,sys
from pathlib import Path
from blind_extract_state import read_dump,extract,profile,sha,require,BASE,ID_OFFSET

def build(source,state,template,blind_id=None):
    require(state==extract(source),'State does not match exact source dump; edited, stale or mismatched state')
    name,_=profile(template);require(name in ('R16','R17'),'Destination must be exact supported R16 or R17 code')
    prior=state['telemetry_id']
    if prior is not None:
        i=int(prior,16);require(blind_id is None or blind_id==i,'Existing expanded ID cannot be silently changed')
    else:
        require(blind_id is not None,'Stock source requires an explicitly assigned unique --blind-id');i=blind_id
    require(0<i<0xffffffff,'Invalid expanded telemetry ID')
    result=bytearray(template);result[BASE:]=source[BASE:];struct.pack_into('<I',result,ID_OFFSET,i)
    require(profile(result)==(name,i) and result[BASE:]==source[BASE:],'Final image verification failed')
    require(result[:ID_OFFSET]==template[:ID_OFFSET] and result[ID_OFFSET+4:BASE]==template[ID_OFFSET+4:BASE],'Unexpected executable changes')
    return bytes(result)
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('source_dump');p.add_argument('state_json');p.add_argument('output');p.add_argument('--template',required=True,help='Locally generated full R16/R17 image');p.add_argument('--blind-id',type=lambda x:int(x,16));p.add_argument('--same-unit',action='store_true');a=p.parse_args()
    require(a.same_unit,'Confirm source belongs to the same physical blind; do not clone another unit')
    source=read_dump(a.source_dump);state=json.loads(Path(a.state_json).read_text());require(state==extract(source),'State does not match source')
    template=read_dump(a.template)
    result=build(source,state,template,a.blind_id)
    with Path(a.output).open('xb') as f:f.write(result)
    require(Path(a.output).read_bytes()==result,'Output readback mismatch')
    print('Verified offline image:',a.output,'SHA256',sha(result));print('No hardware writes. Use only the reviewed installer with the same physical unit.')
if __name__=='__main__':main()
