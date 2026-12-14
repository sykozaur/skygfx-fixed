# Compare two x86 PE images by the multiset of [reg+disp] memory-operand displacements
# (base reg not esp/ebp, 0 < disp < 0x200) and of small push/mov immediates.
# Struct-layout mistakes in a compat header show up as displacements present in one build only.
import sys, collections, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM, X86_OP_IMM, X86_REG_ESP, X86_REG_EBP, X86_REG_INVALID

def scan(path):
    pe = pefile.PE(path)
    text = [s for s in pe.sections if s.Name.startswith(b'.text')][0]
    code = text.get_data(); base = pe.OPTIONAL_HEADER.ImageBase + text.VirtualAddress
    md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
    disp = collections.Counter(); calls = collections.Counter(); imms = collections.Counter()
    off = 0
    while off < len(code):
        got = False
        for ins in md.disasm(code[off:], base + off):
            got = True
            off = ins.address - base + ins.size
            for op in ins.operands:
                if op.type == X86_OP_MEM and op.mem.base not in (X86_REG_ESP, X86_REG_EBP, X86_REG_INVALID) \
                        and op.mem.index == X86_REG_INVALID and 0 < op.mem.disp < 0x200:
                    key = '%s[+0x%x]' % ('call' if ins.mnemonic == 'call' else 'mem', op.mem.disp)
                    (calls if ins.mnemonic == 'call' else disp)[key] += 1
                if op.type == X86_OP_IMM and ins.mnemonic == 'push' and 0x53F20000 <= (op.imm & 0xffffffff) <= 0x53F2FFFF:
                    imms['push 0x%x' % (op.imm & 0xffffffff)] += 1
                if op.type == X86_OP_IMM and ins.mnemonic in ('cmp','mov') and 0x53F20000 <= (op.imm & 0xffffffff) <= 0x53F2FFFF:
                    imms['%s 0x%x' % (ins.mnemonic, op.imm & 0xffffffff)] += 1
        if not got:
            off += 1
    return disp, calls, imms

a = scan(sys.argv[1]); b = scan(sys.argv[2])
for name, ca, cb in (('mem disp', a[0], b[0]), ('indirect calls', a[1], b[1]), ('pipe-id imms', a[2], b[2])):
    keys = sorted(set(ca) | set(cb), key=lambda k: (len(k), k))
    print('==', name, '(official vs ours)')
    for k in keys:
        mark = '' if (ca[k] > 0) == (cb[k] > 0) else '   <-- only in ' + ('official' if ca[k] else 'ours')
        print('  %-16s %5d %5d%s' % (k, ca[k], cb[k], mark))
