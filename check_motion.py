"""Compare projected ribbon edges for frames 4080..4175 (02:50-02:54).
Independent NumPy version of the second chorus in Frame::ribbon.
No video decoding or optical-flow estimation is involved.
"""
from pathlib import Path
import numpy as np
audio = np.loadtxt(Path(__file__).with_name("music.dat"))
fps=24
frames=np.arange(170*fps,174*fps)
t=(frames[:,None]+.5)/fps
dt=t-156.
sin,cos=np.sin,np.cos
phase=.136*dt
arm=.52+.082*cos(.19*dt+.28)
sweep=sin(.177*dt-.9)
yaw=.378*sin(.173*dt-.92)
pitch=.89+.53*sweep+.19*sin(.26*dt)
roll=.051*dt+.27*sin(phase+.92)
radi=.26+.04*sin(phase-.92)
bass,kick=audio[frames,3:4],audio[frames,6:7]

def xyz(x,y,z):
    return np.stack([x,y,z],axis=-1)

def project(v,scale):
    x,y,z=np.moveaxis(v,-1,0)
    x,z=x*cos(yaw)+z*sin(yaw),z*cos(yaw)-x*sin(yaw)
    y,z=y*cos(pitch)-z*sin(pitch),y*sin(pitch)+z*cos(pitch)
    x,y=x*cos(roll)-y*sin(roll),x*sin(roll)+y*cos(roll)
    k=scale/(1-.245*z)
    return np.stack([640+720*(x*k+.042*sin(.21*dt)),
                     360-720*(y*k+.013*cos(.38*dt))],axis=-1)

def trajectory(original):
    # In this excerpt the entrance has finished and the exit has not started.
    scale=radi*(.945+.022*bass if original else .961)
    width=.291*(.89+.25*bass+.08*kick if original else 1.088)
    tracks=[]
    u=np.arange(1140)[None,:]*(2*np.pi/1140)
    for j in [0,1]:
        b=u+phase*.74+.23+j*np.pi
        ca,sa,cb,sb=cos(u),sin(u),cos(b),sin(b)
        R=1+arm*cb
        c=xyz(R*ca,R*sa,arm*sb)
        T=xyz(-R*sa-arm*sb*ca,R*ca-arm*sb*sa,arm*cb)
        T/=np.linalg.norm(T,axis=-1,keepdims=True)
        B=xyz(ca*cb,sa*cb,sb)
        D=np.cross(T,B)
        wind=.18*dt
        turn=wind*.76
        radius=(.76+.21*sin(u*2+wind)+.10*cos(4*b-wind))*width
        angle=1.26*sin(b+turn)+.4*sin(3*u-turn)-wind*.28
        sn=(radius*sin(angle))[...,None]
        cs=(radius*cos(angle))[...,None]
        A=B*cs+D*sn
        F=D*cs-B*sn
        for v in (-1,1):
            qv=2.8*v+.21*sin(2*b+phase)
            z=.43*v*v+.14*sin(2*qv+2*b-.76*wind)
            tracks.append(project(c+A*v+F*z[...,None],scale))
    return np.concatenate(tracks,axis=1)

def stats(p):
    # Difference of successive frame displacements. Constant velocity gives 0.
    dv=np.linalg.norm(np.diff(p,n=2,axis=0),axis=-1)
    return np.sqrt(np.mean(dv**2)),np.percentile(dv,95),np.max(dv)

if __name__=='__main__':
    old,new=trajectory(True),trajectory(False)
    print('Samples per frame:',old.shape[1], 'Frames:',len(frames))
    print('Second difference of projected position, px/frame^2 at 720p')
    print('Version       RMS        P95        Max')
    for label,p in [('original',old),('colour',new)]:
        print(f'{label:9s} ',*(f'{x:10.5f}' for x in stats(p)))
    print('RMS ratio:',round(stats(old)[0]/stats(new)[0],2))
    print('Largest original width change in one frame, %:',
          round(100*np.max(np.abs(np.diff(.89+.25*bass[:,0]+.08*kick[:,0]))/(.89+.25*bass[:-1,0]+.08*kick[:-1,0])),3))
