import struct,sys
nops=int(sys.argv[1]); out=sys.argv[2]
rom=bytearray(262144)
rom[0:4]=struct.pack('>I',0x00040000); rom[4:8]=struct.pack('>I',0x00FC0008)
body=bytes.fromhex('33FC0F0000DFF180'+'4E70')+bytes.fromhex('4E71')*nops
disp=8-(8+len(body)+2)
code=body+bytes([0x60,disp&0xFF])
rom[8:8+len(code)]=code
open(out,'wb').write(rom)
