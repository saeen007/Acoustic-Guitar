import numpy as np
from scipy.io import wavfile
B=[80,160,320,640,1280,2560,5120,10240,20000]
for t in range(3):
    x=wavfile.read(f'/tmp/d{t}.wav')[1].astype(float).mean(1); X=np.abs(np.fft.rfft(x*np.hanning(len(x))))**2; f=np.fft.rfftfreq(len(x),1/44100)
    b=np.array([X[(f>=a)&(f<c)].sum() for a,c in zip(B,B[1:])]); print(t,' '.join('%6.1f'%v for v in 10*np.log10(b/b.sum())))
