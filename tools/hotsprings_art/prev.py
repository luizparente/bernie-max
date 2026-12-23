import sys, engine, importlib
name=sys.argv[1]; per=int(sys.argv[2]); scale=int(sys.argv[3]); out=sys.argv[4]
m=importlib.import_module(name)
f=[fn(False).grid() for n,fn in m.FRAMES]
grounds=(0x2a2440,0xb8d8d0) if len(sys.argv)<6 else (0x2a2440,)
engine.sheet(out,[f[i:i+per] for i in range(0,len(f),per)],scale=scale,grounds=grounds)
print('clipped',[n for n,fn in m.FRAMES if fn(False).clipped()])
