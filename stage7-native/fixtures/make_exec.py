"""Create a synthetic standalone Mach-O fixture from known ARM64 code.
Not an Apple-linked or installable iOS app."""
import struct
from pathlib import Path

def build(words=None):
    if words is None: words=[0x10008001,0xf9400020,0x91000800,0xf9000020,0xf9400020,0xd65f03c0]
    code=struct.pack('<'+'I'*len(words),*words)
    def segment(name,va,fo,fs,prot):
        return struct.pack('<II16sQQQQIIII',0x19,72,name,va,0x1000,fo,fs,prot,prot,0,0)
    commands=segment(b'__TEXT',0x10000,0x1000,len(code),5)+segment(b'__DATA',0x11000,0x2000,8,3)+struct.pack('<IIQQ',0x80000028,24,0x1000,0)
    hdr=struct.pack('<8I',0xfeedfacf,0x0100000c,0,2,3,len(commands),0,0)
    return (hdr+commands).ljust(0x1000,b'\0')+code.ljust(0x1000,b'\0')+struct.pack('<Q',40)
if __name__=='__main__': Path(__file__).with_name('standalone.macho').write_bytes(build())
