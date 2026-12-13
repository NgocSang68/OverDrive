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

# KHelper_Actlr v1.9 (@0x8011e190, 32 words):
#   r1 == 0x70000000 -> Read CP15 ACTLR
#   r1 == 0x70000001 -> Clean+Inv Entire L1D + DSB + CZ=0 (32KB L1!) + Inv L1I + ISB + DSB + Read ACTLR
#   r1 == 0x70000002 -> Clean+Inv Entire L1D + DSB + CZ=1 (16KB L1!) + Inv L1I + ISB + DSB + Read ACTLR
#   r1 == 0x70000003 -> Read CP15 CTR
ACTLR_ASM = r'''
    mrs   r3, cpsr
    msr   cpsr_c, #0xd3
    and   r1, r1, #3
    cmp   r1, #3
    mrceq p15, 0, r0, c0, c0, 1
    beq   ac_ret
    cmp   r1, #0
    mrceq p15, 0, r0, c1, c0, 1
    beq   ac_ret
    mov   r2, #0
    mcr   p15, 0, r2, c7, c14, 0   @ Clean & Inv Entire L1D (zero RAM accesses follow!)
    mcr   p15, 0, r2, c7, c10, 4   @ DSB
    mrc   p15, 0, r0, c1, c0, 1
    cmp   r1, #1
    biceq r0, r0, #0x40            @ CZ=0 (32KB L1I + 32KB L1D)
    orrne r0, r0, #0x40            @ CZ=1 (16KB L1 stock)
    mcr   p15, 0, r0, c1, c0, 1
    mcr   p15, 0, r2, c7, c5, 0    @ Inv Entire L1I+BTC
    mcr   p15, 0, r2, c7, c5, 4    @ ISB (Flush Prefetch Buffer)
    mcr   p15, 0, r2, c7, c10, 4   @ DSB
    mrc   p15, 0, r0, c1, c0, 1
ac_ret:
    msr   cpsr_c, r3
    bx    lr
'''

# KHelper_Mmio v1.9 (@0x8011e190, 32 words):
#   r1 == 0x710000xx -> RMW PRCM 0xC6033038 bits[5:4] = (r1 & 0x30) + DSB + Read back
#   r1 == 0x72xxxxxx -> Write SDRC_RFR_CTRL_0 (0xC60100A4) = (r1 & 0x00ffffff) + DSB + Read back
MMIO_ASM = r'''
    mrs   r3, cpsr
    msr   cpsr_c, #0xd3
    mov   r2, #0
    mcr   p15, 0, r2, c7, c10, 4
    cmp   r1, #0x72000000
    bcs   mm_rfr
    ldr   r0, mm_3038
    ldr   r2, [r0]
    bic   r2, r2, #0x30
    and   r1, r1, #0x30
    orr   r2, r2, r1
    str   r2, [r0]
    ldr   r0, [r0]
    b     mm_dsb
mm_rfr:
    ldr   r0, mm_a4
    bic   r1, r1, #0xff000000
    str   r1, [r0]
    ldr   r0, [r0]
mm_dsb:
    mov   r2, #0
    mcr   p15, 0, r2, c7, c10, 4
    msr   cpsr_c, r3
    bx    lr
mm_3038: .word 0xc6033038
mm_a4:   .word 0xc60100a4
'''

w_act = assemble_block('KHelper_Actlr', 0x8011e190, ACTLR_ASM, 32)
w_mmi = assemble_block('KHelper_Mmio',  0x8011e190, MMIO_ASM,  32)

for nm, ws in [('KHelper_Actlr', w_act), ('KHelper_Mmio', w_mmi)]:
    print(f'\nstatic const TUint32 {nm}[{len(ws)}] =')
    print('    {')
    for i in range(0, len(ws), 4):
        comma = ',' if i + 4 < len(ws) else ''
        print('    ' + ', '.join(f'0x{w:08x}u' for w in ws[i:i+4]) + comma)
    print('    };')
