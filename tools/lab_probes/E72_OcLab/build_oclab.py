import subprocess, os, struct

S = r'C:\Users\Scute\.gemini\antigravity\brain\872f8182-dd31-416a-9462-0a91bb992a25\scratch'
OUT = r'C:\Users\Scute\.gemini\antigravity\scratch\E72_OcLab'
SDK = r'C:\S60\devices\S60_3rd_FP2_SDK_v1.1_2\epoc32'
GCC = r'C:\gcc-15.2.0\bin\arm-none-symbianelf'
L = SDK + r'\release\armv5\lib'
TOOLS = SDK + r'\tools'
E2E = TOOLS + r'\elf2e32.exe'

os.makedirs(OUT, exist_ok=True)

UID3 = 0xE0001DCA
APP_NAME = 'E72OcLab'

def run(cmd, cwd=None):
    print('RUN:', ' '.join(cmd))
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    if r.stdout: print(r.stdout[-1500:])
    if r.stderr: print(r.stderr[-2500:])
    if r.returncode != 0:
        raise SystemExit(r.returncode)
    return r.stdout

gcce_fixed = S + r'\gcce_fixed.h'
assert os.path.exists(gcce_fixed), 'gcce_fixed.h missing!'

# 1. Assemble startup.s & compile E72OcLab.cpp
run([GCC + '-as.exe', '-march=armv5t', '-mfloat-abi=soft', '-o', S + r'\startup.o', S + r'\startup.s'])
run([
    GCC + '-g++.exe', '-c', '-march=armv5t', '-marm', '-mthumb-interwork', '-mfloat-abi=soft',
    '-O2', '-std=gnu++98', '-fpermissive', '-nostdinc', '-fno-exceptions', '-fno-rtti',
    '-fno-threadsafe-statics', '-fshort-wchar', '-fno-strict-aliasing', '-fno-builtin',
    '-Wno-attributes', '-Wno-narrowing', '-Wno-invalid-offsetof', '-Wno-return-local-addr',
    '-D__SYMBIAN32__', '-D__EPOC32__', '-D__MARM__', '-D__MARM_ARMV5__', '-D__EABI__', '-D__GCCE__',
    '-D__EXE__', '-D_UNICODE', '-D__SUPPORT_CPP_EXCEPTIONS__', '-DNDEBUG', '-D_UREL',
    '-include', gcce_fixed,
    '-I' + SDK + r'\include', '-I' + SDK + r'\include\variant', '-I' + SDK + r'\include\gcce',
    '-o', S + r'\E72OcLab.o', S + r'\E72OcLab.cpp'
])

# 2. Link ELF (euser, efsrv, hal, ws32, fbscli, gdi)
libgcc = run([GCC + '-g++.exe', '-march=armv5t', '-mfloat-abi=soft', '-print-libgcc-file-name']).strip()
link_name = f'{APP_NAME}{{000a0000}}[{UID3:08x}].exe'
run([
    GCC + '-ld.exe', '--target1-abs', '--no-undefined', '-nostdlib', '-shared',
    '-Ttext', '0x8000', '-Tdata', '0x400000', '--default-symver',
    '--entry', '_E32Startup', '-u', '_E32Startup', '-soname', link_name,
    S + r'\startup.o', S + r'\E72OcLab.o',
    L + r'\euser.dso', L + r'\efsrv.dso', L + r'\hal.dso',
    L + r'\ws32.dso', L + r'\fbscli.dso', L + r'\gdi.dso',
    L + r'\drtaeabi.dso', L + r'\dfpaeabi.dso',
    libgcc,
    '-o', S + r'\E72OcLab.elf'
])

# 3. Convert to E32Image EXE with EXACT OverDrive capabilities
exe_out = S + r'\E72OcLab.exe'
run([
    E2E, '--elfinput=' + S + r'\E72OcLab.elf', '--output=' + exe_out,
    '--targettype=EXE', '--linkas=' + link_name,
    '--uid1=0x1000007a', '--uid2=0x00000000', f'--uid3=0x{UID3:08x}',
    f'--sid=0x{UID3:08x}', '--vid=0x0',
    '--capability=PowerMgmt+WriteDeviceData+ReadDeviceData+CommDD',
    '--fpu=softvfp', '--heap=0x40000,0x400000', '--stack=0x8000',
    '--libpath=' + L, '--compressionmethod=none'
])
print('EXE built:', exe_out, os.path.getsize(exe_out), 'bytes')

# 4. Build bit-exact Symbian v3 _reg.rsc
def crc16_ccitt(data):
    crc = 0
    for b in data:
        crc ^= (b << 8)
        for _ in range(8):
            crc = (((crc << 1) ^ 0x1021) if (crc & 0x8000) else (crc << 1)) & 0xFFFF
    return crc

def symbian_uid_checksum(u1, u2, u3):
    raw = struct.pack('<III', u1, u2, u3)
    return (crc16_ccitt(raw[1::2]) << 16) | crc16_ccitt(raw[0::2])

def build_reg_rsc(uid3, app_file, hidden=0):
    name_b = app_file.encode('ascii')
    n = len(name_b)
    u1, u2 = 0x101f4a6b, 0x101f8021
    chk = symbian_uid_checksum(u1, u2, uid3)
    max_uncomp = 35 + 2 * n
    hdr = struct.pack('<IIIIBHB', u1, u2, uid3, chk, 0x00, max_uncomp, 0x01)
    prefix9 = b'\x00' * 8 + bytes([n])
    suffix25 = (
        struct.pack('<I', 0) + b'\x00' + struct.pack('<I', 1) +
        bytes([hidden, 0, 0, 0, 0, 0]) + struct.pack('<HHHI', 0, 0, 0, 0)
    )
    res1 = bytes([0x00, 0x09]) + prefix9 + bytes([n]) + name_b + bytes([0x19]) + suffix25
    idx_off = len(hdr) + len(res1)
    return hdr + res1 + struct.pack('<HH', len(hdr), idx_off)

reg_rsc = S + r'\E72OcLab_reg.rsc'
open(reg_rsc, 'wb').write(build_reg_rsc(UID3, APP_NAME, hidden=0))

# 5. Package Unsigned SIS + Self-Signed SISX
pkg_path = S + r'\E72OcLab.pkg'
open(pkg_path, 'w', encoding='ascii').write(
f'''; E72 RFBI Flicker-Killer + 1.04GHz + 415MHz RAM Lab v2.1
&EN
#{{"E72 OC Lab"}},(0x{UID3:08X}),2,1,0
%{{"E72 OverDrive Lab"}}
:"E72 OverDrive Lab"
[0x101F7961], 0, 0, 0, {{"Series60ProductID"}}
"{exe_out}" - "!:\\sys\\bin\\E72OcLab.exe"
"{reg_rsc}" - "!:\\private\\10003a3f\\import\\apps\\E72OcLab_reg.rsc"
''')

sis_unsigned = os.path.join(OUT, 'E72OcLab_v2.1_Unsigned.sis')
if os.path.exists(sis_unsigned): os.remove(sis_unsigned)
run([TOOLS + r'\makesis.exe', pkg_path, sis_unsigned], cwd=S)

cer_path = S + r'\selfsign.cer'
key_path = S + r'\selfsign.key'
assert os.path.exists(cer_path) and os.path.exists(key_path), 'selfsign cert missing!'
sisx_signed = os.path.join(OUT, 'E72OcLab_v2.1_SelfSigned.sisx')
if os.path.exists(sisx_signed): os.remove(sisx_signed)
run([TOOLS + r'\signsis.exe', sis_unsigned, sisx_signed, cer_path, key_path, ''], cwd=S)

print('\n=== BUILD COMPLETE ===')
print('  Unsigned SIS :', sis_unsigned, os.path.getsize(sis_unsigned), 'bytes')
print('  Signed SISX  :', sisx_signed, os.path.getsize(sisx_signed), 'bytes')
