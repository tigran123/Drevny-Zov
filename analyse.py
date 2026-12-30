"""Derive control signals at 24 fps from the original master (time zero is track start)."""
import numpy as np
from scipy.ndimage import gaussian_filter1d
from scipy.signal import find_peaks
import sys, subprocess
raw=subprocess.check_output(['ffmpeg','-v','error','-i',sys.argv[1],'-ar','48000','-ac','2','-f','f32le','-'])
x=np.frombuffer(raw,'<f4').reshape(-1,2)
assert len(x)==352*48000, "Expected the 352 s master at 48 kHz"
fps=24; N=8192
y=np.pad(x.mean(axis=1),N//2)
freq=np.fft.rfftfreq(N,1/48000)
bands=[(33,124),(150,2500),(5200,14500)]
s=[]
for i in range(0,len(x),500):
    sp=np.abs(np.fft.rfft(y[i:i+N]*np.hanning(N))/N)**2
    s.append([sp[(freq>=a)&(freq<b)].sum() for a,b in bands])
s=np.array(s)
g=lambda a,b: gaussian_filter1d(a,b*96,axis=0)
db=10*np.log10(g(s,.028)+1e-14)
padlo=np.percentile(db,4,axis=0); padhi=np.percentile(db,98,axis=0)
print('4th, 98th percentiles',padlo,padhi)
signal=np.clip((db-padlo)/(padhi-padlo),0,1)
env=g(signal,.108)
slow=g(signal,.42)
hit=g(np.maximum(0,db-g(db,.16)),.045)
hit=np.minimum(1,hit/np.percentile(hit,99.5,axis=0))*g(signal,.04)
ctrl=np.column_stack([env,slow,hit])
np.savetxt("music.dat",ctrl[2::4],fmt="%.6f")
for k in range(3):
 p=find_peaks(hit[:,k],height=.33,distance=18)[0]
 print(k,[(round(float(t/96),3),round(float(hit[t,k]),2)) for t in p if t/96>310])
