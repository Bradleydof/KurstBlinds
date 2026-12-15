"""Read-only SWD flash extraction, reconstructed from the recorded successful session.
Not hardware-retested. No target flash programming, erasure or CPU halt.
"""
import argparse
import hashlib
import struct
import time
from pathlib import Path

class SWD:
    def __init__(self):
        from greatfet import GreatFET
        self.g = GreatFET()
        self.io = self.g.gpio.get_pin('J1_P3')
        self.clk = self.g.gpio.get_pin('J1_P4')
        self.IN = self.g.gpio.DIRECTION_IN
        self.OUT = self.g.gpio.DIRECTION_OUT

    def pulse(self):
        self.clk.write(True)
        self.clk.write(False)

    def send(self, value, count):
        for i in range(count):
            self.io.write(bool((value >> i) & 1))
            self.pulse()

    def receive(self, count):
        value = 0
        for i in range(count):
            # This sample ordering is critical on the recorded GPIO implementation.
            value |= int(self.io.read()) << i
            self.pulse()
        return value

    def transfer(self, ap, read, addr, data=0):
        flags = int(ap) | (int(read) << 1) | (addr & 0xC)
        request = 0x81 | (flags << 1) | ((flags.bit_count() & 1) << 5)
        for _ in range(50):
            self.send(request, 8)
            self.io.set_direction(self.IN)
            self.pulse()
            ack = self.receive(3)
            if ack == 1 and read:
                value = self.receive(32)
                parity = self.receive(1)
                self.pulse()
                self.io.set_direction(self.OUT)
                self.send(0, 8)
                if parity != value.bit_count() & 1:
                    raise RuntimeError('SWD read parity error')
                return value
            if ack == 1:
                self.pulse()
                self.io.set_direction(self.OUT)
                self.send(data, 32)
                self.send(data.bit_count() & 1, 1)
                self.send(0, 8)
                return
            self.pulse()
            self.io.set_direction(self.OUT)
            self.send(0, 8)
            if ack != 2:
                raise RuntimeError(f'SWD ACK {ack:03b}')
        raise RuntimeError('SWD WAIT timeout after 50 retries')

    def dp_read(self, a): return self.transfer(False, True, a)
    def dp_write(self, a, v): self.transfer(False, False, a, v)
    def ap_read(self, a):
        self.transfer(True, True, a)
        return self.dp_read(0xC)
    def ap_write(self, a, v):
        self.transfer(True, False, a, v)
        self.dp_read(0xC)
    def mem_read(self, a):
        self.ap_write(4, a)
        return self.ap_read(0xC)

    def initialize(self):
        self.clk.set_direction(self.OUT)
        self.clk.write(False)
        self.io.set_direction(self.OUT)
        self.send((1 << 56)-1, 56)
        self.send(0xE79E, 16)
        self.send((1 << 56)-1, 56)
        self.send(0, 8)
        dpidr = self.dp_read(0)
        print(f'DPIDR {dpidr:08X}', flush=True)
        if dpidr != 0x0BC11477:
            raise RuntimeError('Unexpected SWD debug port')
        self.dp_write(0, 0x1F)
        self.dp_write(8, 0)
        self.dp_write(4, 0x50000000)
        for _ in range(50):
            if self.dp_read(4) & 0xA0000000 == 0xA0000000:
                break
        else:
            raise RuntimeError('Debug/system power-up timeout')
        self.dp_write(8, 0xF0)
        apidr = self.ap_read(0xC)
        print(f'AP IDR {apidr:08X}', flush=True)
        if apidr != 0x04770031:
            raise RuntimeError('Unexpected access port')
        self.dp_write(8, 0)
        self.ap_write(0, 0x23000052)
        print(f'CSW {self.ap_read(0):08X}', flush=True)
        cpuid = self.mem_read(0xE000ED00)
        print(f'CPUID {cpuid:08X}', flush=True)
        if cpuid != 0x410CC601:
            raise RuntimeError('Unexpected CPU ID')
        for a in range(0,32,4):
            print(f'{a:08X}: {self.mem_read(a):08X}', flush=True)

    def read_block(self, addr):
        if not 0 <= addr < 65536 or addr % 1024:
            raise ValueError('Only aligned 1 KiB blocks in known 64 KiB flash')
        self.ap_write(4, addr)
        self.transfer(True, True, 0xC)  # prime posted reads
        words = [self.transfer(True, True, 0xC) for _ in range(255)]
        words.append(self.dp_read(0xC))
        if self.dp_read(4) & 0xB2:
            raise RuntimeError('Sticky debug-port error')
        return struct.pack('<256I', *words)

    def release(self):
        try:
            self.io.set_direction(self.IN)
        finally:
            self.clk.set_direction(self.IN)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--probe', action='store_true')
    p.add_argument('--output', type=Path, default=Path('blind_readback.bin'))
    a = p.parse_args()
    out = a.output
    partial = out.with_suffix('.partial')
    if not a.probe and out.exists():
        p.error('Output exists; refusing to overwrite')
    data = bytearray(partial.read_bytes() if not a.probe and partial.exists() else b'')
    if len(data)>65536 or len(data)%1024:
        p.error('Invalid partial length')
    print('Reconstructed tool; not hardware-retested. Resume only same unchanged unit.')
    swd = SWD()
    try:
        swd.initialize()
        if a.probe:
            return
        started = time.monotonic()
        initial = len(data)
        for addr in range(initial,65536,1024):
            data.extend(swd.read_block(addr))
            tmp = partial.with_suffix('.partial.tmp')
            tmp.write_bytes(data)
            tmp.replace(partial)
            speed = (len(data)-initial)/max(time.monotonic()-started,0.001)
            print(f'{len(data)}/65536 ({len(data)/65536:.1%}) {speed:.1f} B/s',flush=True)
        partial.write_bytes(data)
        partial.replace(out)
        print(f'SHA256 {hashlib.sha256(data).hexdigest()}')
    finally:
        swd.release()

if __name__ == '__main__':
    main()
