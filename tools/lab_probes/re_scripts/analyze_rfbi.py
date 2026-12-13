import struct, subprocess, tempfile, os

p = r"D:\Desktop\EKA2L1\EKA2L1\out\build\x64-Release\bin\data\drives\z\rm-530\Sys\Bin\d_display.ldd"
d = open(p, "rb").read()

print("d_display.ldd size:", hex(len(d)))
for off in range(0x00, 0x90, 4):
    w = struct.unpack_from("<I", d, off)[0]
    if 0x80000000 <= w <= 0x81000000:
        print(f"  hdr[0x{off:02x}] = 0x{w:08x}")

# Find (0x60, 0x78) or (0x64, 0x7c) RFBI register offset table!
for off in range(0x18000, len(d)-64, 4):
    a, b = struct.unpack_from("<2I", d, off)
    if a == 0x60 and b == 0x78:
        print(f"Found (0x60,0x78) @file 0x{off:x}:", [hex(x) for x in struct.unpack_from("<16I", d, off)])
        base_va = 0x8019bd48 - off
        print(f"Implied ROM base_va = 0x{base_va:08x}")
        break

# Wait: check 0x1b71c = 0x8019bd48 vs file offset!
# Let's locate 0x1c7e0 or 0x1af30 in vtables!
# Wait: earlier 0x1b714 -> 0x8019bd78, 0x1b71c -> 0x8019bd48, 0x1b728 -> 0x8019bd50, 0x1b72c -> 0x8019bd58
# Notice 0x1bd48..0x1bd78 are right after code! Let's inspect d[0x1ee00:0x1f800] and find exact delta!
for delta in range(-0x4000, 0x4000, 4):
    foff = 0x1bd48 + delta
    if 0 <= foff < len(d) - 64:
        ws = struct.unpack_from("<14I", d, foff)
        if ws[0] == 0x60 and ws[1] == 0x78:
            print(f"EXACT MATCH at file 0x{foff:x} (va=0x8019bd48, file+0x{0x8019bd48-foff:08x}):")
            for i, w in enumerate(ws):
                print(f"  0x{0x8019bd48 + i*4:08x} (@file 0x{foff+i*4:x}) = 0x{w:08x}")
            base = 0x8019bd48 - foff
            # Now find vtable containing 0x1af30+base or 0x1c7f0+base!
            fn_va = base + 0x1c7f0
            pat = struct.pack("<I", fn_va)
            idx = d.find(pat)
            print(f"  Looking for fn 0x{fn_va:08x} -> file off {hex(idx) if idx>=0 else 'none'}")
            # Search ALL occurrences of base+0x1b070 or base+0x1c874
            for fn in [0x1c7e0, 0x1c7f0, 0x1c80c, 0x1c828, 0x1c874, 0x1c940, 0x1b070, 0x1d7fc, 0x1d824, 0x1d84c]:
                v = base + fn
                pos = d.find(struct.pack("<I", v))
                if pos >= 0:
                    print(f"  vtable entry for 0x{fn:x} (0x{v:08x}) at file 0x{pos:x} (va 0x{base+pos:08x})")
            break
