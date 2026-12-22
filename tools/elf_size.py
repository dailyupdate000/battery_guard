#!/usr/bin/env python3
"""elf_size.py -- flash / RAM use of a 32-bit ARM ELF file (like arm-none-eabi-size).
Plain Python, no packages. Usage: elf_size.py file.elf [flash_bytes ram_bytes]"""
import struct
import sys


def sections(path):
    d = open(path, 'rb').read()
    if d[:4] != b'\x7fELF' or d[4] != 1:
        raise SystemExit('not a 32-bit ELF file')
    shoff, = struct.unpack_from('<I', d, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from('<HHH', d, 0x2E)
    hdrs = [struct.unpack_from('<IIIIIIIIII', d, shoff + i * shentsize) for i in range(shnum)]
    stroff = hdrs[shstrndx][4]
    for h in hdrs:
        name = d[stroff + h[0]:d.index(b'\0', stroff + h[0])].decode()
        yield name, h[1], h[2], h[3], h[5]      # name, type, flags, addr, size


def main():
    path = sys.argv[1]
    flash = ram = 0
    for name, typ, flags, addr, size in sections(path):
        if not (flags & 2) or size == 0:         # SHF_ALLOC
            continue
        if name in ('.isr_vector', '.text', '.ARM.exidx'):
            flash += size
        elif name == '.data':
            flash += size
            ram += size
        elif name == '.bss':
            ram += size
    fl = int(sys.argv[2]) if len(sys.argv) > 2 else 0
    rl = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    print(f'{path}: flash {flash} B' + (f' of {fl} ({100 * flash / fl:.0f} %)' if fl else '') +
          f', RAM {ram} B' + (f' of {rl} ({100 * ram / rl:.0f} %) + stack' if rl else ''))
    if (fl and flash > fl) or (rl and ram > rl):
        print('TOO BIG')
        sys.exit(1)


if __name__ == '__main__':
    main()
