# Histogram of small "push imm" values (render-state / blend / filter enum values end up here)
import sys, collections, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM
def scan(path):
    pe = pefile.PE(path); ib = pe.OPTIONAL_HEADER.ImageBase
    text = [s for s in pe.sections if s.Name.startswith(b'.text')][0]
    code = text.get_data(); base = ib + text.VirtualAddress
    md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
    c = collections.Counter(); off = 0
    while off < len(code):
        got = False
        for ins in md.disasm(code[off:], base + off):
            got = True; off = ins.address - base + ins.size
            if ins.mnemonic == 'push' and ins.operands[0].type == X86_OP_IMM and 0 <= ins.operands[0].imm <= 40:
                c[ins.operands[0].imm] += 1
        if not got: off += 1
    return c
a = scan(sys.argv[1]); b = scan(sys.argv[2])
print(' '.join('%d:%d/%d%s' % (k, a[k], b[k], '!' if a[k] != b[k] else '') for k in range(41)))
