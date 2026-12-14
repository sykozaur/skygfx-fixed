# print the code around every "mov [abs], esi ; mov [abs], ebp" pair (inline-asm register grabs)
import sys, re, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
pe = pefile.PE(sys.argv[1]); ib = pe.OPTIONAL_HEADER.ImageBase
text = [s for s in pe.sections if s.Name.startswith(b'.text')][0]
code = text.get_data(); base = ib + text.VirtualAddress
md = Cs(CS_ARCH_X86, CS_MODE_32)
for m in re.finditer(rb'\x89\x35....\x89\x2d', code, re.S):
    start = m.start() - int(sys.argv[2]) if len(sys.argv) > 2 else m.start() - 12
    print('----')
    for ins in md.disasm(code[start:m.start() + 60], base + start):
        print('   %08x  %-28s %s %s' % (ins.address, ins.bytes.hex(), ins.mnemonic, ins.op_str))
