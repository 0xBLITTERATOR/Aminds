#!/usr/bin/env python3
"""R0528 T-STAMP / T-CASEA: the 14-byte RESET-loop test ROM (no Kickstart content; from Gate 0's X5/X6 scratch).
usage: mkrom.py <nops> <out.rom>   - a 256 KB image: SSP $00040000, PC $00FC0008, then
     MOVE.W #$0F00,$DFF180 ; RESET ; NOP x <nops> ; BRA.S to the start
The loop colours the background red and executes RESET once per pass, so a RESET instruction executes in (nearly) every line;
nops = 1 and 12 place it so that, in 25 and 40 of 1,200 fields, it ends a field's last clock (case (a), ADR-0066 D3)."""
import struct,sys
nops=int(sys.argv[1]); out=sys.argv[2]
rom=bytearray(262144)
rom[0:4]=struct.pack('>I',0x00040000); rom[4:8]=struct.pack('>I',0x00FC0008)
body=bytes.fromhex('33FC0F0000DFF180'+'4E70')+bytes.fromhex('4E71')*nops
disp=8-(8+len(body)+2)
code=body+bytes([0x60,disp&0xFF])
rom[8:8+len(code)]=code
open(out,'wb').write(rom)
