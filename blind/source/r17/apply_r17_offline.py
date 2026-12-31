#!/usr/bin/env python3
"""Build an exact R17 update image from an owner's compatible R16 dump offline.
No device access, no factory dumps, no key material, no flash programming.
"""
import argparse
import hashlib
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
def digest(data):
    return hashlib.sha256(data).hexdigest()
def require(ok, message):
    if not ok:
        raise ValueError(message)
def normalized(data):
    return data[:0xa3fc] + bytes(4) + data[0xa400:0xf000]

def reconstruct(own_dump, extension):
    plan = json.loads((HERE / 'patch-plan.json').read_text())
    require(len(own_dump) == 0x10000, 'Need a full verified 64 KiB same-unit R16 dump')
    require(digest(normalized(own_dump)) == plan['r16_normalized_sha256'],
            'Not the exact supported R16 application; no output written')
    ident = own_dump[0xa3fc:0xa400]
    require(ident not in (bytes(4), b'\xff'*4), 'Invalid/erased local telemetry identity')
    require(len(extension) == plan['extension_bytes'] and digest(extension) == plan['extension_sha256'],
            'Wrong R17 extension; use the exact archived independent scheduler or matching rebuild')
    out = bytearray(own_dump)
    loc, cap = plan['extension_offset'], plan['extension_capacity']
    require((loc,cap) == (0xd200,0x800) and len(extension)<=cap, 'Unexpected extension bounds')
    out[loc:loc+cap] = extension.ljust(cap,b'\xff')
    touched = set(range(loc,loc+cap))
    for edit in plan['edits']:
        a = edit['offset']
        b = bytes.fromhex(edit['replacement'])
        require(0x3000 <= a and a+len(b) <= 0xda00 and not touched.intersection(range(a,a+len(b))),
                'Unexpected/repeated replacement range')
        out[a:a+len(b)] = b
        touched.update(range(a,a+len(b)))
    require(out[0xa3fc:0xa400] == ident and out[0xf000:] == own_dump[0xf000:],
            'Identity or native state changed')
    require(digest(normalized(out)) == plan['r17_normalized_sha256'],
            'Result does not match the accepted R17 application; no output written')
    changed = {a for a in range(0,0x10000,512) if own_dump[a:a+512] != out[a:a+512]}
    require(changed == set(plan['changed_sector_order']), 'Unexpected changed sectors')
    return bytes(out)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--input',type=Path,required=True,help='your own double-read verified R16 flash dump')
    p.add_argument('--output',type=Path,required=True,help='new local file; never overwrite any existing file')
    p.add_argument('--extension',type=Path,default=HERE/'r17-scheduler.bin')
    a=p.parse_args()
    try:
        result=reconstruct(a.input.read_bytes(),a.extension.read_bytes())
        with a.output.open('xb') as f:
            f.write(result)
        require(a.output.read_bytes()==result,'Output readback mismatch')
    except (OSError,ValueError) as e:
        p.exit(1,'STOP: '+str(e)+'\n')
    print('PASS: exact R17 application, verified 13 changed sectors, preserved identity and native state.')
    print('Offline output only. Keep it private. No programming performed.')
if __name__=='__main__':
    main()
