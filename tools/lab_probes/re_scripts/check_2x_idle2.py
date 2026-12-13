import struct, subprocess, tempfile, os
rom = open(r'D:\Desktop\EKA2L1\EKA2L1\out\build\x64-Release\bin\data\roms\rm-530\SYM.ROM','rb').read()

def dis(start, end, title):
    print(f'\n=== {title} (0x{start:08x}..0x{end:08x}) ===')
    with tempfile.TemporaryDirectory() as td:
        b = os.path.join(td,'c.bin')
        open(b,'wb').write(rom[start-0x80000000:end-0x80000000])
        print(subprocess.check_output(['arm-none-symbianelf-objdump','-D','-b','binary','-m','arm',f'--adjust-vma=0x{start:x}',b], text=True))

dis(0x800ae140, 0x800ae210, 'Callers of 0x800adfc4')
dis(0x800ae570, 0x800ae600, 'Writers of +0xA0')
dis(0x800aba20, 0x800aba90, 'Reader 0x800aba44 of +0xA0')

# Also check ALL callers of CbusWrite (0x8009db50) or references to 0x8009db50 in SYM.ROM!
print('\n=== Searching refs to VCore reg 30 (0x1e) + CbusWrite in power_resources.dll ===')
for off in range(0x0ab000, 0x0b5000, 4):
    w = struct.unpack_from('<I', rom, off)[0]
    if w in (0xe3a0101e, 0xe3a0207f):
        print(f'  0x{0x80000000+off:08x}: 0x{w:08x}')
