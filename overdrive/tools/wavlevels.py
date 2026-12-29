import wave,struct,sys
for w in sys.argv[1:]:
    x=wave.open(w); r=x.getframerate(); n=x.getnframes(); d=x.readframes(n); d=struct.unpack('<%dh'%(len(d)//2),d); c=r*2*2; print(w.split('/')[-1],r,'peak-to-peak per 2 s',[max(d[i:i+c])-min(d[i:i+c]) for i in range(0,len(d)-c//2,c)])
