from greatfet import GreatFET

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
        clk.write(True)
        clk.write(False)
    return value

try:
    clk.set_direction(OUT)
    clk.write(False)
    io.set_direction(OUT)

    print("Initializing SWD...")
    send((1 << 56) - 1, 56)
    send(0xE79E, 16)
    send((1 << 56) - 1, 56)
    send(0, 8)

    print("Requesting DPIDR...")
    send(0xA5, 8)

    io.set_direction(IN)
    pulse()
    ack = receive(3)

    print(f"ACK: {ack:03b}")

    if ack == 1:
        value = receive(32)
        parity = receive(1)
        print(f"DPIDR: 0x{value:08X}")
        print("Parity:", "PASS" if parity == (value.bit_count() % 2) else "FAIL")
        pulse()
    else:
        print("No valid SWD read response.")

finally:
    io.set_direction(IN)
    clk.set_direction(IN)
    print("GPIO released.")
