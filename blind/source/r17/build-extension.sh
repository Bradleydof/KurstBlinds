#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
clang --target=arm-none-eabi -mcpu=cortex-m0plus -mthumb -Oz -fomit-frame-pointer -ffreestanding -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables -fstack-usage -Wall -Wextra -Werror -c source/r17.c -o build/r17.o
clang --target=arm-none-eabi -mcpu=cortex-m0plus -mthumb -c source/guard17.S -o build/guard17.o
ld.lld -T source/link.ld -Map=build/r17.map build/r17.o build/guard17.o -o build/r17.elf
llvm-objcopy -O binary build/r17.elf build/r17.bin
llvm-objdump -d build/r17.elf > build/r17.disasm.txt
python3 - <<'PY'
from pathlib import Path
import hashlib,json
p=json.loads(Path('patch-plan.json').read_text())
b=Path('build/r17.bin').read_bytes()
if len(b)!=p['extension_bytes'] or hashlib.sha256(b).hexdigest()!=p['extension_sha256']:
    raise SystemExit('STOP: compiler output differs; do not use for the exact R17 update.')
print('PASS: rebuilt extension exactly matches the archived R17 bytes.')
PY
