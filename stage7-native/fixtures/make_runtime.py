"""Build a synthetic, static Mach-O containing real AArch64 instructions."""
import struct
from pathlib import Path

MESSAGE = b'Hello from ARM64!\n'

def mov(reg, imm):
    return 0xd2800000 | imm << 5 | reg

def adr(reg, offset):
    return 0x10000000 | ((offset & 3) << 29) | (((offset >> 2) & 0x7ffff) << 5) | reg

def build(words=None, message=MESSAGE):
    if words is None:
        words = [adr(0, 0x1000), mov(1, len(message)), mov(8, 1), 0xd4000fe1,
                 mov(0, 0), mov(8, 2), 0xd4000fe1]
    code = struct.pack('<' + 'I'*len(words), *words)
    def segment(name, va, fo, fs, prot):
        return struct.pack('<II16sQQQQIIII', 0x19, 72, name, va, 0x1000, fo, fs, prot, prot, 0, 0)
    commands = segment(b'__TEXT', 0x10000, 0x1000, len(code), 5)
    commands += segment(b'__DATA', 0x11000, 0x2000, len(message), 3)
    commands += struct.pack('<IIQQ', 0x80000028, 24, 0x1000, 0)
    header = struct.pack('<8I', 0xfeedfacf, 0x0100000c, 0, 2, 3, len(commands), 0, 0)
    return (header+commands).ljust(0x1000,b'\0') + code.ljust(0x1000,b'\0') + message

if __name__ == '__main__':
    Path(__file__).with_name('hello.macho').write_bytes(build())
