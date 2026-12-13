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

# KHelper_Rfbi v2.1 (@0x8011e190, 32 words = 128B):
#   r1 = 0x75000001 -> Wait RFBI not busy (0xC6025814 & 0x100 == 0), set bit 4 (TIMEGRANULARITY=1) on CS0 (0x60) & CS1 (0x78 if CY1!=0)
#   r1 = 0x75000000 -> Wait RFBI not busy, clear bit 4 (TIMEGRANULARITY=0) on CS0 (0x60) & CS1 (0x78 if CY1!=0)
#   Returns new RFBI_CONFIG0 (0xC6025860)
RFBI_V21_ASM = r'''
    mrs   r3, cpsr
    msr   cpsr_c, #0xd3
    ldr   r2, rfbi_base
    mov   ip, #0x10000
rfbi_wait:
    ldr   r0, [r2, #0x14]
    tst   r0, #0x100
    beq   rfbi_go
    subs  ip, ip, #1
    bne   rfbi_wait
rfbi_go:
    ldr   r0, [r2, #0x60]
    tst   r1, #1
    orrne r0, r0, #0x10
    biceq r0, r0, #0x10
    str   r0, [r2, #0x60]
    ldr   ip, [r2, #0x80]
    cmp   ip, #0
    beq   rfbi_done
    ldr   ip, [r2, #0x78]
    tst   r1, #1
    orrne ip, ip, #0x10
    biceq ip, ip, #0x10
    str   ip, [r2, #0x78]
rfbi_done:
    mov   ip, #0
    mcr   p15, 0, ip, c7, c10, 4
    ldr   r0, [r2, #0x60]
    msr   cpsr_c, r3
    bx    lr
rfbi_base: .word 0xc6025800
'''

w_rfbi = assemble_block('KHelper_Rfbi_v21', 0x8011e190, RFBI_V21_ASM, 32)
print('\nstatic const TUint32 KHelper_Rfbi[32] =')
print('    {')
for i in range(0, 32, 4):
    comma = ',' if i + 4 < 32 else ''
    print('    ' + ', '.join(f'0x{w:08x}u' for w in w_rfbi[i:i+4]) + comma)
print('    };')
