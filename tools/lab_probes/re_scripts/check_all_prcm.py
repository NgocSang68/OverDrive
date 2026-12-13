import struct, subprocess, tempfile, os
rom = open(r'D:\Desktop\EKA2L1\EKA2L1\out\build\x64-Release\bin\data\roms\rm-530\SYM.ROM','rb').read()

for val in [0xc6033080, 0xc6033084, 0xc6033088, 0xc60330a0, 0xc60330a4, 0xc60330a8,
            0xc60330b0, 0xc6033100, 0xc6033104, 0xc6033108, 0xc6032604, 0xc603260c]:
    pat = struct.pack('<I', val)
    offs = []
    i = 0
    while True:
        i = rom.find(pat, i)
        if i < 0: break
        offs.append(hex(0x80000000+i))
        i += 4
    print(f'0x{val:08x}: {offs}')
