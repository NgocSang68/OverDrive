import struct, subprocess, tempfile, os
rom = open(r'D:\Desktop\EKA2L1\EKA2L1\out\build\x64-Release\bin\data\roms\rm-530\SYM.ROM','rb').read()

def dis(start, end, title):
    print(f'\n=== {title} (0x{start:08x}..0x{end:08x}) ===')
    with tempfile.TemporaryDirectory() as td:
        b = os.path.join(td,'c.bin')
        open(b,'wb').write(rom[start-0x80000000:end-0x80000000])
        print(subprocess.check_output(['arm-none-symbianelf-objdump','-D','-b','binary','-m','arm',f'--adjust-vma=0x{start:x}',b], text=True))

dis(0x800ac240, 0x800ac2e0, 'VCore Ref 1 @ 0x800ac274')
dis(0x800adbe0, 0x800adcd0, 'VCore Ref 2 @ 0x800adc48')

# Also search ENTIRE SYM.ROM for CbusWrite (0x8009db50) calls or mov r1, #0x1e near mov r2, #0x7f!
print('\n=== Searching ALL mov r2,#0x7f (0xe3a0207f) in entire SYM.ROM ===')
for off in range(0, len(rom), 4):
    if struct.unpack_from('<I', rom, off)[0] == 0xe3a0207f:
        # Check if +/- 32 bytes contains mov r1, #0x1e or mov r0, #1
        win = struct.unpack_from('<16I', rom, max(0, off-32))
        if 0xe3a0101e in win or 0xe3a00001 in win:
            print(f'  0x{0x80000000+off:08x}')
