import subprocess, os, struct

S = r'C:\Users\Scute\.gemini\antigravity\brain\872f8182-dd31-416a-9462-0a91bb992a25\scratch'
OUT = r'C:\Users\Scute\.gemini\antigravity\scratch\E72_Fast3D_Patches'
SDK = r'C:\S60\devices\S60_3rd_FP2_SDK_v1.1_2\epoc32'
GCC = r'C:\gcc-15.2.0\bin\arm-none-symbianelf'
L = SDK + r'\release\armv5\lib'
TOOLS = SDK + r'\tools'

os.makedirs(OUT, exist_ok=True)

def crc16_ccitt(data):
    crc = 0
    for b in data:
        crc ^= (b << 8)
        for _ in range(8):
            if crc & 0x8000:
                crc = ((crc << 1) ^ 0x1021) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF
    return crc

def symbian_uid_checksum(u1, u2, u3):
    raw = struct.pack('<III', u1, u2, u3)
    c_even = crc16_ccitt(raw[0::2])
    c_odd  = crc16_ccitt(raw[1::2])
    return (c_odd << 16) | c_even

# Self-test UID checksum against real Nokia E72 ROM _reg.rsc files!
assert symbian_uid_checksum(0x101f4a6b, 0x101f8021, 0x101f9515) == 0x833ccce9, 'UID CRC mismatch on lcdui!'
assert symbian_uid_checksum(0x101f4a6b, 0x101f8021, 0x1020e4f1) == 0xb854d723, 'UID CRC mismatch on Anykey!'

def build_reg_rsc(uid3, app_file, hidden=0):
    """Build exact Symbian v3 compressed APP_REGISTRATION_INFO _reg.rsc binary."""
    name_b = app_file.encode('ascii')
    n = len(name_b)
    u1, u2 = 0x101f4a6b, 0x101f8021
    chk = symbian_uid_checksum(u1, u2, uid3)
    # Resource #1 payload using Symbian compressed-unicode run encoding (exact match to rcomp -u):
    # Uncompressed size = 8 (reserved) + 1 (LTEXT len) + 2*n (UTF-16LE app_file) + 1 (pad if odd? wait: 9+2*5+25=44, +1 align = 45=0x2d!)
    # Check lcdui (n=5): 8+1+1(align)+10+25 = 45 = 0x2d; Anykey (n=6): 8+1+1(align)+12+25 = 47 = 0x2f!
    max_uncomp = 35 + 2 * n
    hdr = struct.pack('<IIIIBHB', u1, u2, uid3, chk, 0x00, max_uncomp, 0x01)
    assert len(hdr) == 0x14
    # Resource 1 compressed stream:
    # 0x00 (start in non-unicode mode? wait: in lcdui: 00 09 <9B> 05 <5B> 19 <25B>)
    # Note: 0x00 byte = flags/extra? Wait: in lcdui byte 0x14 is 0x00 (first byte of resource? No: 0x14 is start of resource #1!)
    # Let's check: in lcdui, bytes 0x14..0x3e:
    #   [0x14]=0x00 (0 bytes unicode), [0x15]=0x09 (9 bytes raw: 8B zeros + 1B len),
    #   [0x1f]=0x05 (5 ASCII chars in unicode run), [0x25]=0x19 (25 bytes raw: suffix)
    prefix9 = b'\x00' * 8 + bytes([n])
    suffix25 = (
        struct.pack('<I', 0) +          # attributes (4)
        b'\x00' +                       # localisable_resource_file len=0 (1)
        struct.pack('<I', 1) +          # localisable_resource_id = 1 (4)
        bytes([hidden, 0, 0, 0, 0, 0]) +# hidden, embed, newfile, launch, group_name(len=0), default_screen (6)
        struct.pack('<HHHI', 0, 0, 0, 0)# datatype_list, file_ownership_list, service_list, opaque_data (10)
    )
    assert len(suffix25) == 25
    res1 = bytes([0x00, 0x09]) + prefix9 + bytes([n]) + name_b + bytes([0x19]) + suffix25
    idx_off = len(hdr) + len(res1)
    idx_tbl = struct.pack('<HH', len(hdr), idx_off)
    return hdr + res1 + idx_tbl

# Byte-for-byte self-test against real Nokia E72 ROM lcdui_reg.rsc!
real_lcdui = open(r'D:\Desktop\EKA2L1\EKA2L1\out\build\x64-Release\bin\data\drives\z\rm-530\private\10003a3f\apps\lcdui_reg.rsc', 'rb').read()
gen_lcdui = build_reg_rsc(0x101f9515, 'lcdui', hidden=1)
assert gen_lcdui == real_lcdui, f'RSC mismatch!\nGEN : {gen_lcdui.hex()}\nREAL: {real_lcdui.hex()}'
print('VERIFIED: build_reg_rsc matches real Nokia E72 ROM lcdui_reg.rsc BIT-FOR-BIT!')

def run(cmd, cwd=None, check=True):
    print('RUN:', ' '.join(cmd))
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    if r.stdout: print(r.stdout[-1500:])
    if r.stderr: print(r.stderr[-1500:])
    if check and r.returncode != 0:
        raise SystemExit(r.returncode)
    return r

# Build E72GLESBench_reg.rsc (visible in Menu: hidden=0!)
reg_rsc = S + r'\E72GLESBench_reg.rsc'
open(reg_rsc, 'wb').write(build_reg_rsc(0xE0001DC2, 'E72GLESBench', hidden=0))
print('RSC built:', reg_rsc, os.path.getsize(reg_rsc), 'bytes')

exe_out = S + r'\E72GLESBench.exe'
assert os.path.exists(exe_out), 'E72GLESBench.exe missing!'

# Create S60v3 PKG and build Unsigned SIS
pkg_path = S + r'\E72GLESBench.pkg'
open(pkg_path, 'w', encoding='ascii').write(
f'''; E72 GLES 1.1 Automated Benchmark (S60v3 / Nokia E72)
&EN
#{{"E72 GLES Bench"}},(0xE0001DC2),1,0,0
%{{"E72 Fast3D Lab"}}
:"E72 Fast3D Lab"
[0x101F7961], 0, 0, 0, {{"Series60ProductID"}}
"{exe_out}" - "!:\\sys\\bin\\E72GLESBench.exe"
"{reg_rsc}" - "!:\\private\\10003a3f\\import\\apps\\E72GLESBench_reg.rsc"
''')

sis_unsigned = os.path.join(OUT, 'E72GLESBench_v1.0_Unsigned.sis')
if os.path.exists(sis_unsigned): os.remove(sis_unsigned)
run([TOOLS + r'\makesis.exe', pkg_path, sis_unsigned], cwd=S)
print('Unsigned SIS built:', sis_unsigned, os.path.getsize(sis_unsigned), 'bytes')

# Generate Symbian-compatible RSA-1024 SHA1 self-signed cert (valid 20 years!) via openssl in WSL
key_path = S + r'\selfsign.key'
cer_path = S + r'\selfsign.cer'
wsl_s = '/mnt/c/Users/Scute/.gemini/antigravity/brain/872f8182-dd31-416a-9462-0a91bb992a25/scratch'
run(['wsl', '-d', 'EmuUbuntu', '-u', 'emu', 'bash', '-c',
     f'openssl genrsa -traditional -out {wsl_s}/selfsign.key 1024 && '
     f'openssl req -new -x509 -sha1 -key {wsl_s}/selfsign.key -out {wsl_s}/selfsign.cer -days 7300 -subj "/CN=E72Fast3D/O=Local/C=VN"'])

sisx_signed = os.path.join(OUT, 'E72GLESBench_v1.0_SelfSigned.sisx')
if os.path.exists(sisx_signed): os.remove(sisx_signed)
run([TOOLS + r'\signsis.exe', sis_unsigned, sisx_signed, cer_path, key_path, ''], cwd=S)
print('Self-Signed SISX built:', sisx_signed, os.path.getsize(sisx_signed), 'bytes')
