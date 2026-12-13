import struct, subprocess, tempfile, os

rom_path = r'D:\Desktop\EKA2L1\EKA2L1\out\build\x64-Release\bin\data\roms\rm-530\SYM.ROM'
with open(rom_path, 'rb') as f:
    rom = f.read()

objdump = 'arm-none-symbianelf-objdump'
def disasm(start_va, length, title):
    print(f'\n=== {title} ===')
    with tempfile.NamedTemporaryFile(delete=False, suffix='.bin') as tf:
        tf.write(rom[start_va-0x80000000:start_va-0x80000000+length]); tp = tf.name
    out = subprocess.check_output([objdump, '-D', '-b', 'binary', '-m', 'arm', f'--adjust-vma={hex(start_va)}', tp], text=True)
    os.unlink(tp)
    for l in out.splitlines()[7:]:
        if not l.strip(): continue
        extra = ''
        if '; 0x' in l:
            try:
                taddr = int(l.split('; 0x')[1].split()[0], 16)
                if 0x80000000 <= taddr < 0x80000000 + len(rom) - 4:
                    val = struct.unpack_from('<I', rom, taddr - 0x80000000)[0]
                    extra = f' ==> [{hex(taddr)}]={hex(val)}'
            except Exception: pass
        print(l + extra)

# 1. karap.dll CBUS write entry (0x8009db50..0x8009dc20)
disasm(0x8009db50, 0xd0, 'karap.dll CBUS Write Entry (0x8009db50..0x8009dc20)')

# 2. Check karap.dll lock helpers at 0x800a18a8 and 0x800a18b0 (what kernel APIs do they call? NKern::DisableAllInterrupts or FMWait?)
disasm(0x800a1890, 0x40, 'karap.dll lock stubs (0x800a1890..0x800a18d0)')

# 3. Find karap.dll export directory and see if CbusRead/CbusWrite are exported!
pat = 'karap.dll'.encode('utf-16le')
idx = rom.find(pat)
sz, addr = struct.unpack_from('<II', rom, idx - 10)
print(f'\nkarap.dll TRomEntry: addr={hex(addr)} size={hex(sz)}')
h = addr - 0x80000000
p_da64 = rom[h:h+0x1000].find(struct.pack('<I', 0x8009da64))
print(f'0x8009da64 found in header at +{hex(p_da64) if p_da64 != -1 else "NONE"}')
if p_da64 != -1:
    # TRomImageHeader export dir is at h + 0x7c usually; print surrounding exports
    for k in range(-4, 10):
        v = struct.unpack_from('<I', rom, h + p_da64 + k*4)[0]
        print(f'  [{k:+2d}] {hex(addr + p_da64 + k*4)} = {hex(v)}')

# 4. Also check 0x80116d80..0x80116ee0 (the code that loads 0xC6010070 & 0xC6033044 at 0x80116f70!)
disasm(0x80116de0, 0x110, 'SDRC 0xC6010070 caller (0x80116de0..0x80116ef0)')
