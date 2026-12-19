import warnings;warnings.filterwarnings("ignore")
import numpy as np, glob, os, json
from scipy import signal
SR=44100; R={}
NN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']
def db(x): return 20*np.log10(max(x,1e-12))
for fp in sorted(glob.glob(os.environ.get('AND','f32')+'/*.f32')):
    nm=os.path.basename(fp)[:-4]; x=np.fromfile(fp,dtype='<f4').reshape(-1,2).astype(np.float64); L,Rr=x[:,0],x[:,1]; M=(L+Rr)/2; S=(L-Rr)/2; n=len(M); dur=n/SR
    pk=np.abs(x).max(); act=np.abs(M)>1e-4; rms=np.sqrt(np.mean(M[act]**2)) if act.any() else 0
    # envelope (20ms RMS frames)
    h=int(.02*SR); fr=np.sqrt(np.convolve(M**2,np.ones(h)/h,'same'))[::h]; t=np.arange(len(fr))*.02; pi=fr.argmax(); fm=fr[pi]
    lo,hi=np.argmax(fr>.1*fm),np.argmax(fr>.9*fm); att=max(0,(hi-lo)*.02)
    def tdrop(d):
        i=np.where(fr[pi:]<fm*10**(-d/20))[0]; return (i[0]*.02) if len(i) else None
    lev=lambda f: db(fr[min(len(fr)-1,int(len(fr)*f))]/fm)
    # long-term spectrum
    f,P=signal.welch(M,SR,nperseg=16384,noverlap=8192); P=P+1e-20; tot=P.sum()
    B={'sub<60':(0,60),'low60-250':(60,250),'lm250-1k':(250,1000),'mid1-4k':(1000,4000),'hi4-10k':(4000,10000),'air>10k':(10000,22050)}
    bands={k:round(100*P[(f>=a)&(f<b)].sum()/tot,1) for k,(a,b) in B.items()}
    cen=(f*P).sum()/tot; cs=np.cumsum(P)/tot; r85=f[np.searchsorted(cs,.85)]; r99=f[np.searchsorted(cs,.99)]
    m=(f>150)&(f<12000); tilt=np.polyfit(np.log2(f[m]),10*np.log10(P[m]),1)[0]
    # stereo
    corr=np.corrcoef(L,Rr)[0,1] if L.std()>0 and Rr.std()>0 else 1; sw=db(np.sqrt(np.mean(S**2))/max(np.sqrt(np.mean(M**2)),1e-12))
    def bw(a,b):
        sos=signal.butter(4,[a,b],'band',fs=SR,output='sos'); m2=signal.sosfilt(sos,M); s2=signal.sosfilt(sos,S); return db(np.sqrt(np.mean(s2**2))/max(np.sqrt(np.mean(m2**2)),1e-12))
    wl,wm,wh=bw(30,150),bw(150,2000),bw(2000,12000)
    # movement: centroid over time (1s windows) + amplitude modulation depth
    cents=[]
    for s0 in range(0,n-SR,SR//2):
        ff,pp=signal.periodogram(M[s0:s0+SR],SR); pp+=1e-20; cents.append((ff*pp).sum()/pp.sum())
    cv=np.std(cents)/np.mean(cents) if len(cents)>2 else 0
    e=np.sqrt(np.convolve(M**2,np.ones(int(.05*SR))/int(.05*SR),'same'))[::int(.05*SR)]; seg=e[int(len(e)*.15):int(len(e)*.6)] if len(e)>40 else e
    tr=np.polyval(np.polyfit(np.arange(len(seg)),seg,2),np.arange(len(seg))); am=100*np.std(seg-tr)/max(np.mean(seg),1e-12)
    # chord / unison: chroma + peak clustering (first 60%)
    seg2=M[int(n*.1):int(n*.5)]; ff,pp=signal.periodogram(seg2*np.hanning(len(seg2)),SR); mk=(ff>55)&(ff<2000)
    pk_i,_=signal.find_peaks(pp[mk],prominence=pp[mk].max()*1e-4); fq=ff[mk][pk_i]; amp=pp[mk][pk_i]
    ch=np.zeros(12)
    for a_,b_ in zip(fq,amp): ch[int(round(12*np.log2(a_/440)+69))%12]+=b_
    ch/=ch.max(); notes=[NN[i] for i in np.argsort(-ch) if ch[i]>.2][:7]
    top=fq[np.argsort(-amp)[:40]]; top=np.sort(top); cl=1+np.sum(np.diff(12*np.log2(top))>1.0) if len(top) else 0; den=len(top)/max(cl,1)
    # DC, clicks at start (first sample)
    dc=M.mean(); st=abs(M[:8]).max()
    R[nm]=dict(dur=round(dur,2),peak=round(db(pk),1),rms=round(db(rms),1),dc=round(db(abs(dc)),0),att_s=round(att,3),t6=tdrop(6),t20=tdrop(20),t60=tdrop(60),lev25=round(lev(.25),1),lev50=round(lev(.5),1),lev75=round(lev(.75),1),bands=bands,cent=round(cen),r85=round(r85),r99=round(r99),tilt=round(tilt,1),corr=round(corr,2),side_dB=round(sw,1),w_low=round(wl,1),w_mid=round(wm,1),w_hi=round(wh,1),cent_var=round(cv,3),am_pct=round(am,1),notes=notes,peaks_per_cluster=round(den,1),start=round(st,4))
    r=R[nm]; print(f"\n{nm}\n dur {r['dur']}s peak {r['peak']} rms {r['rms']} dBFS dc {r['dc']}dB | att {r['att_s']}s -6dB@{r['t6']} -20dB@{r['t20']} -60dB@{r['t60']} lvl 25/50/75% {r['lev25']}/{r['lev50']}/{r['lev75']}dB")
    print(f" bands% {bands} | centroid {r['cent']}Hz r85 {r['r85']} r99 {r['r99']} tilt {r['tilt']}dB/oct")
    print(f" stereo corr {r['corr']} side {r['side_dB']}dB width low/mid/hi {r['w_low']}/{r['w_mid']}/{r['w_hi']}dB | movement centroidCV {r['cent_var']} AMdepth {r['am_pct']}% | pitch classes {notes} | partials/cluster {r['peaks_per_cluster']}")
json.dump(R,open(os.environ.get('AOUT','refs.json'),'w'),indent=1,default=float)
