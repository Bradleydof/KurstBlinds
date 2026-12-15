from greatfet import GreatFET
import struct

g = GreatFET()
io = g.gpio.get_pin("J1_P3")
clk = g.gpio.get_pin("J1_P4")

IN = g.gpio.DIRECTION_IN
OUT = g.gpio.DIRECTION_OUT

def pulse():
    clk.write(True)
    clk.write(False)

def send(value, count):
    for i in range(count):
        io.write(bool((value >> i) & 1))
        pulse()

def receive(count):
    value = 0
    for i in range(count):
        value |= int(io.read()) << i
        pulse()
    return value

def transfer(ap, read, addr, data=0):
    flags = int(ap) | (int(read) << 1) | (addr & 0xC)
    request = 0x81 | (flags << 1) | ((flags.bit_count() & 1) << 5)

    for attempt in range(5):
        send(request, 8)
        io.set_direction(IN)
        pulse()
        ack = receive(3)

        if ack == 1:
            if read:
                result = receive(32)
                parity = receive(1)
                pulse()
                io.set_direction(OUT)
                send(0, 8)
                if parity != (result.bit_count() & 1):
                    raise RuntimeError("Parity failure")
                return result
            else:
                pulse()
                io.set_direction(OUT)
                send(data, 32)
                send(data.bit_count() & 1, 1)
                send(0, 8)
                return

        pulse()
        io.set_direction(OUT)
        send(0, 8)

        if ack != 2:
            raise RuntimeError(f"SWD ACK {ack:03b}")

    raise RuntimeError("SWD WAIT timeout")

def dp_read(addr):
    return transfer(False, True, addr)

def dp_write(addr, data):
    transfer(False, False, addr, data)

def ap_read(addr):
    transfer(True, True, addr)
    return dp_read(0xC)

def ap_write(addr, data):
    transfer(True, False, addr, data)
    dp_read(0xC)

def mem_read(addr):
    ap_write(0x4, addr)
    return ap_read(0xC)

try:
    clk.set_direction(OUT)
    clk.write(False)
    io.set_direction(OUT)

    print("Initializing SWD...", flush=True)
    send((1 << 56) - 1, 56)
    send(0xE79E, 16)
    send((1 << 56) - 1, 56)
    send(0, 8)

    print(f"DPIDR: {dp_read(0):08X}", flush=True)

    dp_write(0, 0x1E)
    dp_write(8, 0)
    dp_write(4, 0x50000000)

    for i in range(10):
        status = dp_read(4)
        print(f"CTRL/STAT: {status:08X}", flush=True)
        if status & 0xA0000000 == 0xA0000000:
            break
    else:
        raise RuntimeError("Debug power-up failed")

    dp_write(8, 0xF0)
    print(f"AP IDR: {ap_read(0xC):08X}", flush=True)

    dp_write(8, 0)
    ap_write(0, 0x23000052)
    print(f"AP CSW: {ap_read(0):08X}", flush=True)

    print(f"CPUID: {mem_read(0xE000ED00):08X}", flush=True)

    print("Reading flash vector table...", flush=True)
    words = []

    for addr in range(0, 32, 4):
        value = mem_read(addr)
        words.append(value)
        print(f"{addr:08X}: {value:08X}", flush=True)

    with open("blind_vector.bin", "wb") as f:
        f.write(struct.pack("<8I", *words))

    print("Flash sample saved.")

finally:
    io.set_direction(IN)
    clk.set_direction(IN)
    print("GPIO released.")
