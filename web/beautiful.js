/* BEAUTIFUL bank (bank 7): procedural chord/pad families whose parameter RANGES come from measurements of reference samples
   (data/references/refs.json, tools/ref_analyze.py). Deterministic: (family, seed) -> same patch. Not auditioned by ear. */
(function(G){
const FAMS=[
 {n:'Dreamy Chord Pad',w:[['sawtooth','sawtooth','triangle'],['sawtooth','triangle','sine']],uv:[4,6],ud:[9,16],sp:[.72,.9],g:.9,cut:[.3,.4],res:[.05,.18],a:[.05,.15],d:[.75,1],s:[.25,.4],r:[.55,.85],fe:[.15,.35],lfo:[.15,.45],ld:[.18,.32],sub:[0,.15],rev:[.55,.8],ch:[.35,.5],oct:[0,0],C:[[0,4,7,11],[0,3,7,10,14],[0,4,7,14],[0,2,7,12],[0,5,7,12,16]],ref:'expectation / smooth pad chords'},
 {n:'Slow Bloom Drone Pad',w:[['sawtooth','sawtooth','sine'],['triangle','sawtooth','sine']],uv:[3,5],ud:[8,14],sp:[.7,.88],g:.7,cut:[.22,.32],res:[.05,.15],a:[.3,.45],d:[.9,1],s:[.5,.7],r:[.8,1],fe:[.1,.25],lfo:[.08,.25],ld:[.2,.35],sub:[.25,.4],rev:[.55,.75],ch:[.3,.45],oct:[-1,-1],C:[[0,7,12,15],[0,5,7,12],[0,3,7,12,15],[0,7,10,14]],ref:'insomnia full-decay pad'},
 {n:'Bright Ambient Rise',w:[['sawtooth','square','sawtooth'],['sawtooth','sawtooth','triangle']],uv:[3,5],ud:[10,18],sp:[.72,.9],g:.95,cut:[.5,.65],res:[.15,.3],a:[.35,.5],d:[.7,1],s:[.1,.25],r:[.6,.9],fe:[.3,.5],lfo:[.2,.5],ld:[.15,.3],sub:[0,.1],rev:[.6,.85],ch:[.3,.5],oct:[0,0],C:[[0,4,7,11,14],[0,7,12,16],[0,2,7,9,14],[0,5,9,14]],ref:'magical rise bright ambient'},
 {n:'Warm Retro Sustain',w:[['sawtooth','square','triangle'],['square','sawtooth','sine']],uv:[2,4],ud:[6,12],sp:[.68,.85],g:.45,cut:[.33,.42],res:[.05,.15],a:[.03,.08],d:[.3,.6],s:[.8,.95],r:[.5,.8],fe:[.05,.2],lfo:[.05,.15],ld:[.05,.12],sub:[.05,.2],rev:[.4,.6],ch:[.25,.4],oct:[0,0],C:[[0,4,7,12],[0,5,9,12],[0,4,9,14],[0,3,7,12]],ref:'soft retro synth chord'},
 {n:'Warm Low Chord',w:[['sawtooth','triangle','sine'],['sawtooth','sawtooth','sine']],uv:[3,5],ud:[7,13],sp:[.65,.85],g:.95,cut:[.26,.34],res:[.05,.15],a:[.02,.06],d:[.55,.8],s:[.1,.25],r:[.5,.8],fe:[.15,.3],lfo:[.1,.3],ld:[.1,.2],sub:[.1,.2],rev:[.4,.6],ch:[.25,.45],oct:[-1,-1],C:[[0,3,7,10],[0,3,7,10,14],[0,7,10,15],[0,4,7,10]],ref:'warm jungle synth chord'},
 {n:'Polychord Sub Drone',w:[['sawtooth','sine','sine'],['triangle','sawtooth','sine']],uv:[2,3],ud:[5,10],sp:[0,.06],g:.6,cut:[.2,.28],res:[.05,.12],a:[.03,.06],d:[.9,1],s:[.3,.5],r:[.7,.95],fe:[.1,.2],lfo:[.05,.15],ld:[.08,.18],sub:[.5,.7],rev:[.3,.5],ch:[.1,.25],oct:[-1,-1],C:[[0,7,10,15,19],[0,7,12,15,19],[0,5,10,15,19],[0,7,11,14,19]],ref:'warm polychord (sub heavy, near-mono)'}];
const PER=500000,ADJ=['Velvet','Amber','Silent','Gilded','Hollow','Lunar','Faded','Tidal','Ivory','Cobalt','Distant','Gentle','Rising','Opal','Quiet','Coral','Smoked','Pale','Warm','Slow','Open','Soft','Deep','Clear'],
 NOU=['Expectation','Lantern','Afterglow','Harbor','Meadow','Horizon','Embers','Window','Drift','Orchard','Shoreline','Lullaby','Memory','Canopy','Evening','Threshold','Reverie','Daybreak','Tide','Glow','Passage','Haven','Echo','Bloom'],
 CN=['Maj7','Min9','Add9','Sus2','Maj9','Min7','m11','6/9'];
const cl=(v,a,b)=>Math.max(a,Math.min(b,v));
function rng(seed){let a=(seed^0x9E3779B9)>>>0;return()=>{a=(a+0x6D2B79F5)>>>0;let t=a;t=Math.imul(t^t>>>15,t|1);t^=t+Math.imul(t^t>>>7,t|61);return((t^t>>>14)>>>0)/4294967296}}
const lerp=(r,x)=>x[0]+(x[1]-x[0])*r();
function nameOf(f,k){const F=FAMS[f];const i=k%24,j=Math.floor(k/24)%24,c=Math.floor(k/576)%F.C.length;return ADJ[i]+' '+NOU[j]+' '+F.n.split(' ')[0]+(k>=576*F.C.length?' #'+k:'')}
function build(f,k){const F=FAMS[f],r=rng((f+1)*7919+k*104729+11),FXL=(0,eval)('FXL'),FXS=(0,eval)('FXS');
 const w=F.w[Math.floor(r()*F.w.length)],ch=F.C[Math.floor(r()*F.C.length)],sub=lerp(r,F.sub);
 const spread=lerp(r,F.ud),p=lerp;
 const g=F.g,o=[{t:w[0],oct:F.oct[0],det:0,cents:0,l:.8*g},{t:w[1],oct:F.oct[0],det:0,cents:(r()<.5?-1:1)*(3+r()*7),l:(.5+r()*.25)*g},{t:w[2],oct:F.oct[0]+(r()<.5?1:0),det:0,cents:0,l:(.25+r()*.2)*g}];
 const P={name:nameOf(f,k),o,sub:sub*g,cut:lerp(r,F.cut),res:lerp(r,F.res),a:lerp(r,F.a),d:lerp(r,F.d),s:lerp(r,F.s),r:lerp(r,F.r),fe:lerp(r,F.fe),
  ftype:'lowpass',lt:'cut',ld:lerp(r,F.ld),lfo:lerp(r,F.lfo),rev:lerp(r,F.rev),del:0,fb:.3,uv:Math.round(lerp(r,F.uv)),ud:spread,sp:lerp(r,F.sp),chord:ch.slice(),
  home:[r(),r()],seed:r()*1e3,on:{},mix:{},vol:.5};
 P.fp={};FXL.forEach(n=>{P.on[n]=false;P.mix[n]=.4;P.fp[n]={};(FXS[n]||[]).forEach(a=>{P.fp[n][a[0]]=a[5]})});
 P.on.Reverb=true;P.mix.Reverb=.5+r()*.3;P.on.Chorus=true;P.mix.Chorus=lerp(r,F.ch);
 P.beau={v:1,fam:F.n,idx:k,chord:ch,ref:F.ref,status:'NOT YET VERIFIED'};
 return P}
G.BEAU={FAMS,PER,cats:()=>FAMS.map(f=>f.n),nameOf,build,apply:(f,k)=>build(cl(f|0,0,FAMS.length-1),Math.max(0,k|0)),TOTAL:FAMS.length*PER};
if(typeof module!=='undefined')module.exports=G.BEAU;
function ready(fn){document.readyState==='loading'?document.addEventListener('DOMContentLoaded',fn):fn()}
if(typeof document!=='undefined')ready(()=>{const sel=document.getElementById('bank');if(sel&&!sel.querySelector('option[value="7"]')){const o=document.createElement('option');o.value='7';o.textContent='Beautiful · reference-designed chord pads ('+(FAMS.length*PER).toLocaleString()+' ids)';sel.appendChild(o)}});
})(typeof window!=='undefined'?window:globalThis);
