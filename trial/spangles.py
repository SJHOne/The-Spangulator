"""Trial sounds for The Spangulator. All are calculated from measured pitches and timings: no recording is played. python spangles.py"""
import numpy as np, scipy.signal as ss, soundfile as sf, os
sr=48000; here=os.path.dirname(os.path.abspath(__file__)); rnd=np.random.default_rng(1967)
# The three climbing clusters in the example: pitch in c/s, time of the loudest pulse in seconds, level in dB.
ONE=[(1707,.686,-18),(1763,.788,-19),(1859,.902,-14),(1984,.994,-8),(2155,1.107,-7),(2307,1.195,-5),(2655,1.317,-3),(3063,1.413,0),(3165,1.509,-5),(3240,.780,-15)]
TWO=[(1421,2.175,-14),(1540,2.229,-12),(1588,2.329,-11),(1710,2.540,-5),(1770,2.640,-3),(1876,2.754,-9),(1985,2.850,-5),(2159,2.953,-3),(2330,3.053,-2),(2643,3.155,0),(3065,3.257,0),(3174,3.358,-4)]
THREE=[(1421,3.861,-26),(1534,4.069,-24),(1585,4.322,-17),(1701,4.376,-7),(1766,4.484,-13),(1919,4.298,-7),(2015,4.697,-3),(2157,4.647,-5),(2266,4.604,-6),(2670,4.703,-5),(3180,4.815,-6),(3065,5.094,-2),(3600,4.915,0)]
STEP=.049                                            # one pulse; each note comes back on every third
def pulse(f,secs,glide): n=int(secs*sr); u=np.linspace(0,1,n); g=f*(1+glide*(u-.5)); return np.sin(2*np.pi*np.cumsum(g)/sr+rnd.uniform(0,6))*np.sin(np.pi*u)**1.3
def ladder(notes,secs,step=STEP,every=3,before=2,after=5,grow=9.,fade=8.,glide=.018,length=1.6,top=3000,seed=0):
    """notes: (pitch, time, dB). Before its loudest pulse a note grows by `grow` dB a repeat, and after it dies by `fade`. High notes slide and linger more."""
    y=np.zeros((int(secs*sr),2))
    for k,(f,at,dB) in enumerate(notes):
        high=np.clip((f/top-.55)/.45,0,1); p=.5+.3*np.sin(k*2.4)
        for j in range(-before,after+1+int(3*high)):
            a=10**((dB-(grow*-j if j<0 else fade*(1-.5*high)*j))/20); t=at+j*every*step; s=a*pulse(f*(1+rnd.normal(0,.0012)),step*length*(1+.35*high),glide*high); i=int((t-step*length/2)*sr)
            if i<0 or i+len(s)>len(y): continue
            y[i:i+len(s),0]+=s*np.sqrt(1-p); y[i:i+len(s),1]+=s*np.sqrt(p)
    y+=.035*y**2*np.sign(y)                          # a little squash in the chain
    return y
def room(y,secs=1.6,wet=.18,dark=6000):
    n=int(secs*sr); t=np.arange(n)/sr; h=rnd.normal(0,1,(n,2))*np.exp(-6.9*t/secs)[:,None]*(1-np.exp(-t/.008))[:,None]; h=ss.sosfilt(ss.butter(1,dark,fs=sr,output='sos'),h,0); h/=np.sqrt((h**2).sum(0)); y=np.vstack([y,np.zeros((n,2))]); return y+wet*np.stack([ss.fftconvolve(y[:,c],h[:,c])[:len(y)] for c in (0,1)],1)
def save(name,y,fade=.3): n=int(fade*sr); y=y.copy(); y[-n:]*=np.linspace(1,0,n)[:,None]; y*=.7/np.abs(y).max(); sf.write(os.path.join(here,name+'.wav'),y,sr,subtype='PCM_24'); print('%-46s %5.1f s'%(name,len(y)/sr))
def run(f0,at,ratios,step=STEP,gap=2): m=len(ratios); return [(f0*r,at+gap*step*k,-14+14*min(1,k/(m*.6))) for k,r in enumerate(ratios)]
MEASURED=[f/1421 for f,_,_ in TWO]; just=lambda *s: [2**(x/12) for x in s]
def shift(notes,dt): return [(f,t+dt,d) for f,t,d in notes]
if __name__=='__main__':
    one=shift(ONE,-.3); save('1 One cluster, as measured',room(ladder(one,3)))
    save('2 Three clusters, as measured',room(ladder(ONE+TWO+THREE,7)))
    y=np.zeros((int(13*sr),2))
    for i,s in enumerate((.12,.085,.049,.03)): r=ladder(run(1421,.6 if s<.1 else .8,MEASURED,s),[5,3.6,2.4,1.8][i],s); a=int([0,4.9,8.4,10.8][i]*sr); r=r[:len(y)-a]; y[a:a+len(r)]+=r
    save('3 Four speeds, slow to fast',room(y))
    y=np.zeros((int(9.5*sr),2)); mix=list(MEASURED); rnd.shuffle(mix)
    for i,o in enumerate((MEASURED,MEASURED[::-1],MEASURED[::2]+MEASURED[::-2],mix)): r=ladder(run(1421,.4,o),2.3); a=int(i*2.35*sr); y[a:a+len(r)]+=r
    save('4 Up, down, there and back, scattered',room(y))
    y=np.zeros((int(9.5*sr),2))
    for i,o in enumerate((just(0,2,3,5,7,9,10,12,14,15),just(0,3,7,10,12,15,19),just(0,2,4,6,8,10,12,14),MEASURED)): r=ladder(run(1318.5,.4,o),2.3); a=int(i*2.35*sr); y[a:a+len(r)]+=r
    save('5 Ladders in tune - minor, chord, whole tone, measured',room(y))
    # Our own slow phrase underneath, with a spangle thrown off each long note.
    S=17; y=np.zeros((S*sr,2)); t=np.arange(S*sr)/sr
    for at,l,m in ((0,3.6,57),(4,3.6,53),(8,3.6,55),(12,4.4,52)):
        f=440*2**((m-69)/12); e=np.clip((t-at)/.5,0,1)*np.clip((at+l-t)/.8,0,1); b=sum(np.sin(2*np.pi*f*h*t)*[1,.3,.12][h-1] for h in (1,2,3))*e*.28; y+=b[:,None]
        r=ladder(run(f*8*(1 if m>54 else 1),.35,just(0,3,7,10,12,14,15)),2.6)*.33; a=int((at+.7)*sr); y[a:a+len(r)]+=r
    save('6 Thrown off a slow phrase',room(y,2.6,.3),1)
