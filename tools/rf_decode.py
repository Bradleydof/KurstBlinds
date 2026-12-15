"""Offline AC1109 frame decoder; no hardware I/O. Synthetic self-test."""
import argparse
import struct
from pathlib import Path
MASK = 0xffffffff

def crc(data, poly=0x8c, seed=0, xor=0):
    x = seed
    for a in data:
        x ^= a
        for _ in range(8):
            x = (x >> 1) ^ (poly if x & 1 else 0)
    return x ^ xor

def decode(raw, k, d):
    if len(raw) != 30 or raw[:2] != b"\xff\xfe" or raw[-1:] != b"\x00":
        raise ValueError("invalid frame length or framing")
    bits = ''.join(f'{x:08b}' for x in raw[2:-1])
    sy = [bits[i:i+3] for i in range(0, len(bits), 3)]
    if len(sy) != 72 or not set(sy) <= {'100', '110'}:
        raise ValueError("invalid symbols")
    enc = int(''.join('1' if t == '110' else '0' for t in sy), 2).to_bytes(9, 'big')
    if crc(enc) != 0:
        raise ValueError("CRC mismatch")
    a, c = struct.unpack('>2I', enc[:8]); su = d * 32 & MASK
    for _ in range(32):
        c = (c - (((a << 4) + k[2]) ^ (a + su) ^ ((a >> 5) + k[3]))) & MASK
        a = (a - (((c << 4) + k[0]) ^ (c + su) ^ ((c >> 5) + k[1]))) & MASK
        su = (su - d) & MASK
    plain = struct.pack('>2I', a, c)
    return int.from_bytes(plain[:3], 'little'), int.from_bytes(plain[3:7], 'little'), plain[7]

def self_test():
    # Synthetic fixture with an arbitrary test key, not factory key or actual device data.
    k = (0x12345678, 0xabcdef01, 0x13579bdf, 0x2468ace0)
    d = 0x9e3779b9
    raw = bytes.fromhex('fffeda6db6db69369349a69249a49b69349369a6934da6da4db4db4da600')
    assert decode(raw,k,d) == (0x030201, 0x07060504, 8)
    for bad in (raw[:-1], b'\x00'+raw[1:], raw[:2]+b'\x00'+raw[3:], bytes.fromhex('fffeda6db6db69369349a69249a49b69349369a6934da6da4db4db4da400')):
        try: decode(bad,k,d)
        except ValueError: pass
        else: raise AssertionError('malformed input accepted')
    assert crc(b'123456789') == 0xa1
    assert crc(b'123456789',0x8408,0xffff,0xffff) == 0x906e
    print('PASS: synthetic RF fixture, four malformed frames and CRC check vectors')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--self-test',action='store_true')
    p.add_argument('--firmware',type=Path,help='your own local AC1109 dump of the studied revision (never commit it)')
    p.add_argument('--frame',help='30-byte gateway representation as hex; keep private')
    a=p.parse_args()
    if a.self_test:
        self_test(); return
    if not a.firmware or not a.frame: p.error('provide --firmware and --frame, or --self-test')
    b=a.firmware.read_bytes()
    if len(b)!=65536: p.error('expected a 64 KiB image; verify revision independently')
    k=struct.unpack_from('<4I',b,0x9bc8); d=struct.unpack_from('<I',b,0x9bd8)[0]
    try: v,r,c=decode(bytes.fromhex(a.frame),k,d)
    except ValueError as e: p.error(str(e))
    print(f'numerical={v} identity={r:08X} command={c:02X}')

if __name__=='__main__': main()
