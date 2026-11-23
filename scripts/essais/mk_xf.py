import numpy as np, soundfile as sf, os
os.makedirs(r"C:\Claude\MediaAccess\tmp\fondu\audio\xf", exist_ok=True); os.chdir(r"C:\Claude\MediaAccess\tmp\fondu\audio\xf")
sr=44100
def tone(name,f,dur,amp=0.3):
    t=np.arange(int(sr*dur))/sr
    x=amp*np.sin(2*np.pi*f*t)
    e=int(0.005*sr); w=np.ones_like(x); w[:e]=np.linspace(0,1,e); w[-e:]=np.linspace(1,0,e)
    sf.write(name, np.stack([x*w,x*w],1).astype(np.float32), sr, subtype='PCM_24')
for n,f,d in [('a440',440,16),('b660',660,16),('c880',880,6),('d550',550,14),('e330',330,12),('f990',990,12),('g770',770,30)]:
    tone(n+'.flac',f,d)
print('ok')
