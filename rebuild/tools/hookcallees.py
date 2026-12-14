# For naked hooks that call compiled C helpers: find "call rel32" inside the hook (located by a
# unique byte pattern) and disassemble the callee, to compare which registers it clobbers.
import sys, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
pe = pefile.PE(sys.argv[1]); ib = pe.OPTIONAL_HEADER.ImageBase
img = pe.get_memory_mapped_image()
md = Cs(CS_ARCH_X86, CS_MODE_32)
for pat in sys.argv[2:]:
    p = bytes.fromhex(pat); i = img.find(p)
    print('== pattern', pat, 'at', hex(ib + i) if i >= 0 else None)
    if i < 0: continue
    # scan back up to 40 bytes for the hook start, then decode forward to the pattern
    for back in range(40, 0, -1):
        insns = list(md.disasm(img[i-back:i+len(p)], ib + i - back))
        if insns and insns[-1].address + insns[-1].size == ib + i + len(p) and any(x.mnemonic == 'call' for x in insns):
            break
    for ins in insns:
        print('   %08x %s %s' % (ins.address, ins.mnemonic, ins.op_str))
        if ins.mnemonic == 'call':
            tgt = int(ins.op_str, 16); n = 0
            for c in md.disasm(img[tgt - ib:tgt - ib + 200], tgt):
                print('        > %08x %s %s' % (c.address, c.mnemonic, c.op_str)); n += 1
                if c.mnemonic in ('ret', 'jmp') or n > 40: break
