"""the demo WAV: python3 demo.py OUT.wav [type]"""
import sys,random,subprocess,numpy as np
from scipy.io import wavfile
O=[40,45,50,55,59,64]
CH={'G':(3,2,0,0,0,3),'C':(-1,3,2,0,1,0),'D':(-1,-1,0,2,3,2),'Em':(0,2,2,0,0,0),'Am':(-1,0,2,2,1,0)}
random.seed(4); ev=[]; cur=[None]*6
def hold(t,c):
    for s,f in enumerate(CH[c]):
        n=None if f<0 else O[s]+f
        if cur[s] is not None and cur[s]!=n: ev.append((t-35,f'd {s} {.12 if f>=0 else .25}'))
        cur[s]=n
def strum(t,v,up=0,lo=0,hi=5):
    ss=[s for s in range(lo,hi+1) if cur[s] is not None]
    if up: ss=ss[::-1][:4]
    gap=(24-v*.13)/max(1,len(ss)-1)*1.6; 
    for k,s in enumerate(ss): ev.append((t+k*gap+random.uniform(0,1.5),f'n {s} {cur[s]} {max(1,min(127,v-k*(4 if up else 1)+random.randint(-7,7)))}'))
def pk(t,s,v): 
    if cur[s] is not None: ev.append((t+random.uniform(-3,3),f'n {s} {cur[s]} {v+random.randint(-6,6)}'))
ty=int(sys.argv[2]) if len(sys.argv)>2 else 0
ev.append((0,f'p {ty} 45 55 70 25')); t=200
for s,f,v in [(0,0,85),(1,2,85),(2,2,85),(3,0,80),(4,1,85),(5,0,85),(5,3,100)]:   # single notes
    ev.append((t,f'n {s} {O[s]+f} {v}')); t+=700
t+=900
for s in range(6): ev.append((t,f'd {s} .15'))
t+=400; e8=60000/92/2                                                       # fingerpicked
for c,b in (('G',0),('Em',0),('C',1),('D',2)):
    hold(t,c)
    for i,s in enumerate((b,3,4,3,5,3,4,3)): pk(t+i*e8,s,88 if i==0 else 70)
    t+=8*e8
hold(t,'G'); strum(t,60); t+=2600
e16=60000/104/4                                                             # strummed
for c in ('G','C','D','Em','G','C','D','G'):
    hold(t,c)
    for st,up,v in ((0,0,100),(4,0,82),(6,1,68),(10,1,72),(12,0,86),(14,1,66)): strum(t+st*e16,v,up,lo=0 if st==0 else 1)
    t+=16*e16
strum(t,80); t+=4500
ev.sort(key=lambda e:e[0])
x=np.frombuffer(subprocess.run(['/tmp/render',str(t)],input='\n'.join(f'{a:.2f} {b}' for a,b in ev).encode(),capture_output=True).stdout,'f4').reshape(-1,2).copy()
print('peak',abs(x).max(),'rms strum',np.sqrt((x[int((t-12000)*44.1):int((t-5000)*44.1)]**2).mean()))
x*=.85/abs(x).max(); wavfile.write(sys.argv[1],44100,(x*32767).astype('i2'))
