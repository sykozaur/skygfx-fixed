# Collect (state, set/get) for every RwRenderStateSet/Get call: "push <state>" followed by a call
# through a function pointer loaded from [reg+0x20] (Set) or [reg+0x24] (Get) of the engine globals.
import sys, collections, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_OP_REG
pe = pefile.PE(sys.argv[1]); ib = pe.OPTIONAL_HEADER.ImageBase
text = [s for s in pe.sections if s.Name.startswith(b'.text')][0]
code = text.get_data(); base = ib + text.VirtualAddress
md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
insns = []; off = 0
while off < len(code):
    got = False
    for ins in md.disasm(code[off:], base + off):
        got = True; off = ins.address - base + ins.size; insns.append(ins)
    if not got: off += 1
c = collections.Counter()
for i, ins in enumerate(insns):
    if ins.mnemonic != 'call': continue
    kind = None
    op = ins.operands[0]
    if op.type == X86_OP_MEM and op.mem.disp in (0x20, 0x24): kind = op.mem.disp
    elif op.type == X86_OP_REG:
        # register call: look back for "mov reg, [x+0x20/0x24]"
        for j in range(i - 1, max(0, i - 12), -1):
            p = insns[j]
            if p.mnemonic == 'mov' and len(p.operands) == 2 and p.operands[0].type == X86_OP_REG and p.operands[0].reg == op.reg:
                if p.operands[1].type == X86_OP_MEM and p.operands[1].mem.disp in (0x20, 0x24): kind = p.operands[1].mem.disp
                break
    if kind is None: continue
    # the state is the last push before the call (first argument)
    for j in range(i - 1, max(0, i - 8), -1):
        p = insns[j]
        if p.mnemonic == 'push':
            st = p.operands[0].imm if p.operands[0].type == X86_OP_IMM else 'reg/mem'
            c[('Set' if kind == 0x20 else 'Get', st)] += 1
            break
print(sorted(c.items(), key=lambda kv: (kv[0][0], str(kv[0][1]))))
