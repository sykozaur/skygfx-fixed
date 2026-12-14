import sys, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM, X86_REG_ESP, X86_REG_EBP, X86_REG_INVALID
pe = pefile.PE(sys.argv[1]); want = {int(x, 16) for x in sys.argv[2:]}
text = [s for s in pe.sections if s.Name.startswith(b'.text')][0]
code = text.get_data(); base = pe.OPTIONAL_HEADER.ImageBase + text.VirtualAddress
md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
insns = []; off = 0
while off < len(code):
    got = False
    for ins in md.disasm(code[off:], base + off):
        got = True; off = ins.address - base + ins.size; insns.append(ins)
    if not got: off += 1
for i, ins in enumerate(insns):
    for op in ins.operands:
        if op.type == X86_OP_MEM and op.mem.base not in (X86_REG_ESP, X86_REG_EBP, X86_REG_INVALID) and op.mem.index == X86_REG_INVALID and op.mem.disp in want:
            print('----', hex(ins.address))
            for j in insns[max(0, i-6):i+4]:
                print('   %08x  %s %s' % (j.address, j.mnemonic, j.op_str))
