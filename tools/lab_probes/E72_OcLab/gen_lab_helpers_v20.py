import subprocess, tempfile, struct, os

def assemble_block(name, base_addr, asm_src, max_words):
    full_asm = f'.syntax unified\n.arm\n.text\n.global _start\n_start:\n{asm_src}\n'
    with tempfile.TemporaryDirectory() as td:
        s_p = os.path.join(td, 'k.s')
        o_p = os.path.join(td, 'k.o')
        e_p = os.path.join(td, 'k.elf')
        b_p = os.path.join(td, 'k.bin')
        with open(s_p, 'w') as f: f.write(full_asm)
        subprocess.check_call([r'C:\gcc-15.2.0\bin\arm-none-symbianelf-as.exe', '-march=armv5t', s_p, '-o', o_p])
        subprocess.check_call([r'C:\gcc-15.2.0\bin\arm-none-symbianelf-ld.exe', f'-Ttext=0x{base_addr:x}', o_p, '-o', e_p])
        subprocess.check_call([r'C:\gcc-15.2.0\bin\arm-none-symbianelf-objcopy.exe', '-O', 'binary', e_p, b_p])
        raw = open(b_p, 'rb').read()
        print(f'=== {name} @0x{base_addr:08x}: {len(raw)}B / {max_words*4}B ===')
        assert len(raw) <= max_words * 4, f'{name} OVERFLOW: {len(raw)} > {max_words*4}'
        while len(raw) < max_words * 4:
            raw += struct.pack('<I', 0xe12fff1e)
        ws = struct.unpack(f'<{max_words}I', raw)
        out = subprocess.check_output([r'C:\gcc-15.2.0\bin\arm-none-symbianelf-objdump.exe', '-d', e_p], text=True)
        for l in out.splitlines()[6:]:
            if l.strip(): print(' ', l)
        return ws

# KHelper_Mmio v2.0 (@0x8011e190, 32 words = 128B):
#   0x710000xx -> RMW PRCM 0xC6033038 bits[5:4] = (r1 & 0x30) + DSB + Read back
#   0x72xxxxxx -> Write SDRC_RFR_CTRL_0 (0xC60100A4) = r1 & 0xffffff + DSB + Read back
#   0x73xxxxxx -> Write SDRC_ACTIM_CTRLB_0/1 (0xC60100A0 & 0xC60100C8) = r1 & 0xffffff + DSB + Read back
#   0x74xxxxxx -> Write SDRC_POWER (0xC6010070) = r1 & 0xffffff + DSB + Read back
MMIO_V20_ASM = r'''
    mrs   r3, cpsr
    msr   cpsr_c, #0xd3
    mov   ip, r1, lsr #24
    bic   r1, r1, #0xff000000
    cmp   ip, #0x71
    bne   mm_sdrc
    ldr   r0, mm_3038
    ldr   r2, [r0]
    bic   r2, r2, #0x30
    and   r1, r1, #0x30
    orr   r2, r2, r1
    str   r2, [r0]
    ldr   r0, [r0]
    b     mm_dsb
mm_sdrc:
    ldr   r2, mm_sdrc_base
    cmp   ip, #0x72
    streq r1, [r2, #0xa4]
    ldreq r0, [r2, #0xa4]
    cmp   ip, #0x73
    streq r1, [r2, #0xa0]
    streq r1, [r2, #0xc8]
    ldreq r0, [r2, #0xa0]
    cmp   ip, #0x74
    streq r1, [r2, #0x70]
    ldreq r0, [r2, #0x70]
mm_dsb:
    mov   r2, #0
    mcr   p15, 0, r2, c7, c10, 4
    msr   cpsr_c, r3
    bx    lr
mm_3038:      .word 0xc6033038
mm_sdrc_base: .word 0xc6010000
'''

w_mmi = assemble_block('KHelper_Mmio_v20', 0x8011e190, MMIO_V20_ASM, 32)
print('\nstatic const TUint32 KHelper_Mmio[32] =')
print('    {')
for i in range(0, 32, 4):
    comma = ',' if i + 4 < 32 else ''
    print('    ' + ', '.join(f'0x{w:08x}u' for w in w_mmi[i:i+4]) + comma)
print('    };')
