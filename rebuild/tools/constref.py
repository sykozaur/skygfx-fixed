# List instructions that reference a given 32-bit float constant (by address of the constant in the
# image or as an immediate), to compare how both builds use e.g. 1/255 and 255.
import sys, struct, collections, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM, X86_OP_IMM, X86_REG_INVALID
pe = pefile.PE(sys.argv[1]); ib = pe.OPTIONAL_HEADER.ImageBase
img = pe.get_memory_mapped_image()
for fv in sys.argv[2:]:
    pat = struct.pack('<f', float(eval(fv)))
    addrs = set(); i = img.find(pat)
    while i >= 0:
        addrs.add(ib + i); i = img.find(pat, i + 1)
    text = [s for s in pe.sections if s.Name.startswith(b'.text')][0]
    code = text.get_data(); base = ib + text.VirtualAddress
    md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
    c = collections.Counter(); off = 0
    while off < len(code):
        got = False
        for ins in md.disasm(code[off:], base + off):
            got = True; off = ins.address - base + ins.size
            for op in ins.operands:
                if op.type == X86_OP_MEM and op.mem.base == X86_REG_INVALID and (op.mem.disp & 0xffffffff) in addrs:
                    c[ins.mnemonic] += 1
                if op.type == X86_OP_IMM and (op.imm & 0xffffffff) == struct.unpack('<I', pat)[0]:
                    c[ins.mnemonic + ' imm'] += 1
        if not got: off += 1
    print(sys.argv[1].split('/')[-1], fv, dict(c))
