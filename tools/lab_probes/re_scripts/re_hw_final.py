import struct, subprocess, tempfile, os

rom_path = r'D:\Desktop\EKA2L1\EKA2L1\out\build\x64-Release\bin\data\roms\rm-530\SYM.ROM'
fpsx_path = r'D:\2.NEW_APP_COOKROM\E72 RM-530 v91.004 euro black\RM-530\rm530_091.004_prd.core.fpsx'
objdump = 'arm-none-symbianelf-objdump'

with open(rom_path, 'rb') as f:
    rom = f.read()
with open(fpsx_path, 'rb') as f:
    fpsx = f.read()

def disasm_buf(buf, start_va, title, thumb=False, lookup_buf=None, lookup_base=0):
    print(f'\n==================== {title} ({hex(start_va)}..{hex(start_va+len(buf))}) ====================')
    with tempfile.NamedTemporaryFile(delete=False, suffix='.bin') as tf:
        tf.write(buf); tpath = tf.name
    try:
        flags = ['-D', '-b', 'binary', '-m', 'arm', f'--adjust-vma={hex(start_va)}']
        if thumb: flags += ['-M', 'force-thumb']
        out = subprocess.check_output([objdump] + flags + [tpath], text=True, errors='replace')
        for line in out.splitlines()[7:]:
            if not line.strip(): continue
            extra = ''
            if lookup_buf is not None and '; 0x' in line:
                try:
                    taddr = int(line.split('; 0x')[1].split()[0], 16)
                    off = taddr - lookup_base
                    if 0 <= off <= len(lookup_buf) - 4:
                        val = struct.unpack_from('<I', lookup_buf, off)[0]
                        extra = f'  ==> [{hex(taddr)}] = {hex(val)}'
                except Exception: pass
            print(line + extra)
    finally:
        os.unlink(tpath)

# 1. Find ALL instructions in karap.dll (0x8009d500..0x8009ee00) loading 0x8009e04c (0xc6030708) or 0x8009e05c (0xc6030704)
print('=== 1. karap.dll references to CBUS (0xc6030704 / 0xc6030708) ===')
for va in range(0x8009d500, 0x8009ee00, 4):
    w = struct.unpack_from('<I', rom, va - 0x80000000)[0]
    if (w & 0x0F7F0000) == 0x051F0000:
        imm = w & 0xFFF
        up = (w >> 23) & 1
        tgt = va + 8 + (imm if up else -imm)
        if tgt in (0x8009e04c, 0x8009e05c):
            val = struct.unpack_from('<I', rom, tgt - 0x80000000)[0]
            print(f'  HIT at {hex(va)} loads [{hex(tgt)}] = {hex(val)}')
            disasm_buf(rom[va-0x80000000-0x30 : va-0x80000000+0xa0], va-0x30, f'karap.dll CBUS @{hex(va)}', False, rom, 0x80000000)

# 2. Find ALL references to SDRC (0xC6010070, 0xC6010000, 0xC6011000, 0xC6011180) in SYM.ROM!
print('\n=== 2. SYM.ROM references to SDRC (0xC6010xxx / 0xC6011xxx) ===')
for reg in [0xC6010070, 0xC6010000, 0xC6011000, 0xC6011180]:
    pos = 0
    hits = []
    while True:
        idx = rom[:0x400000].find(struct.pack('<I', reg), pos)
        if idx == -1: break
        hits.append(hex(0x80000000 + idx))
        pos = idx + 4
    print(f'  {hex(reg)}: {hits[:8]}')
    if hits and reg == 0xC6010070:
        va = int(hits[0], 16)
        disasm_buf(rom[va-0x80000000-0x80 : va-0x80000000+0x30], va-0x80, f'SYM.ROM SDRC 0xC6010070 near {hex(va)}', False, rom, 0x80000000)

# 3. Disassemble core.fpsx TrustZone / SCR / NSACR / L220 around 0x6270..0x6304 as ARM32!
# Check exact alignment of 0x6270..0x62e0 (earlier 6280 was 0f30 e8bd -> shift by 2! 0x627e = e8bd0f30? No, 6282=ee11 0201 -> 6282 is 2-byte shifted ARM32: 0xee110f30!)
b_tz = fpsx[0x6240:0x6308]
for a in range(4):
    cnt = sum(1 for i in range(a, len(b_tz)-3, 4) if (b_tz[i+3] & 0xf0) == 0xe0)
    print(f'TZ align={a}: arm_e0={cnt}')
disasm_buf(fpsx[0x6242:0x6306], 0x6242, 'core.fpsx TrustZone / CP15 / L220 (ARM32 @0x6242)', False, fpsx, 0)

# 4. Also check core.fpsx 0x19e80..0x19fe0 (L220 hits 0x2050080c / 0x2050098c / 0x2050018c!)
b_l2 = fpsx[0x19e80:0x1a000]
for a in range(4):
    cnt = sum(1 for i in range(a, len(b_l2)-3, 4) if (b_l2[i+3] & 0xf0) == 0xe0)
    print(f'L2_19e80 align={a}: arm_e0={cnt}')
disasm_buf(fpsx[0x19e83:0x19fff], 0x19e83, 'core.fpsx 0x19e83 (L220 0x2050018c/80c/98c)', False, fpsx, 0)
