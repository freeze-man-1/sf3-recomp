import sys, capstone
d=open(sys.argv[1],'rb').read(); B=0x82000000
md=capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_64|capstone.CS_MODE_BIG_ENDIAN)
a=int(sys.argv[2],16); n=int(sys.argv[3],16)
for i in md.disasm(d[a-B:a-B+n],a): print('%08x  %-8s %s'%(i.address,i.mnemonic,i.op_str))
