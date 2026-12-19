import json,sys
R=json.load(open('refs.json')); C=json.load(open(sys.argv[1] if len(sys.argv)>1 else 'cap_b.json'))
pads=[k for k in R if 'snare' not in k and 'polychord' not in k]; poly=[k for k in R if 'polychord' in k]
M=['cent','r85','tilt','corr','side_dB','att_s','am_pct','cent_var','rms','peak']
def rng(keys,m):
    v=[R[k][m] for k in keys if R[k][m] is not None]; return min(v),max(v)
print("REF RANGE (8 pads/chords): "+" | ".join(f"{m} {rng(pads,m)[0]:.2f}..{rng(pads,m)[1]:.2f}" for m in M))
tot=ok=0
for name,c in C.items():
    keys=(pads+poly) if name.startswith('b5') else pads; row=[];bad=[]
    for m in M:
        lo,hi=rng(keys,m); v=c[m]; tol=.15*(hi-lo)+ (0.05 if m=='corr' else 0)
        p=lo-tol<=v<=hi+tol; tot+=1; ok+=p; row.append(f"{m}={v:.2f}{'' if p else '!'}"); 
        if not p: bad.append(m)
    print(f"{name:11s} t20={c['t20']} "+" ".join(row))
print(f"\nwithin reference range (+15% tolerance): {ok}/{tot} = {100*ok/tot:.0f}%")
