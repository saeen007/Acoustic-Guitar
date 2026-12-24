"""tuning, decay and level of single notes; needs /tmp/render"""
import subprocess,numpy as np
def run(ev,ms): 
    x=subprocess.run(['/tmp/render',str(ms)],input='\n'.join(ev).encode(),capture_output=True).stdout
    return np.frombuffer(x,'f4').reshape(-1,2)
def f0(x,f):
    N=1<<19; X=np.abs(np.fft.rfft(x*np.hanning(len(x)),N)); k=int(f*N/44100); a=int(k*.97);b=int(k*1.03)+2
    i=a+X[a:b].argmax(); p=np.log(X[i-1:i+2]+1e-20); return (i+.5*(p[0]-p[2])/(p[0]-2*p[1]+p[2]))*44100/N
O=[40,45,50,55,59,64]
if __name__=='__main__':
  for ty in (0,1,2):
    print('type',ty); w=0
    for s in range(6):
      for fr in (0,3,7,12,19):
        n=O[s]+fr; x=run([f'0 p {ty} 45 55 70 0',f'1 n {s} {n} 90 0'],3000).mean(1)
        f=440*2**((n-69)/12); c=1200*np.log2(f0(x[13000:75000],f)/f); w=max(w,abs(c))
        e=lambda t:20*np.log10(np.sqrt((x[int(t*44100):int(t*44100)+4410]**2).mean())+1e-9)
        if fr in(0,7,19): print(s,fr,'cents %.2f peak %.3f rms.05 %.1f .5s %.1f 1s %.1f 2.5s %.1f'%(c,abs(x).max(),e(.05),e(.5),e(1),e(2.5)))
    print('worst cents %.2f'%w)
