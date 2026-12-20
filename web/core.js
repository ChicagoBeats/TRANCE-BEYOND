/* TRANCE SUITE core: parameter registry -> engine, performance (keys/wheels/arp/seq), UI factories. */
(()=>{
'use strict';
const D=document,clamp=(v,a,b)=>Math.max(a,Math.min(b,v)),el=(t,c,p)=>{const e=D.createElement(t);if(c)e.className=c;if(p)p.appendChild(e);return e};
const TYN=['sawtooth','square','triangle','sine'],FTN=['lowpass','highpass','bandpass','notch'],LTN=['cut','pitch','amp'];
const NN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'],nname=n=>NN[n%12]+(Math.floor(n/12)-1);
const S={cur:'zen',ct:'A',tab:{},open:true,zoom:0,proto:true,hold:0,KO:0,bend:0,modw:0};window.TSU=S;
const PR={},LS={},BIND={};let HIS={u:[],r:[]};
function say(m){const t=$('toast');t.textContent=m;t.style.display='block';clearTimeout(say.t);say.t=setTimeout(()=>t.style.display='none',2600)}
const $=id=>D.getElementById(id);
/* ---------- parameter registry ---------- */
function mk(id,o){o=Object.assign({min:0,max:1,w:1,step:0,type:'c',fmt:null,def:null},o);o.id=id;
 if(!o.w){LS[id]=o.def==null?o.min:o.def;o.get=()=>LS[id];o.set=v=>{LS[id]=v}}
 PR[id]=o;return o}
const pct=v=>Math.round(v*100)+'%';
const P0=(id,key,o={})=>mk(id,Object.assign({get:()=>P[key],set:v=>{P[key]=v},fmt:pct},o));
P0('cut','cut',{fmt:v=>Math.round(80*Math.pow(2,v*7))+' Hz'});P0('res','res');P0('fe','fe');P0('a','a');P0('d','d');P0('s','s');P0('r','r');
P0('vol','vol',{fmt:v=>(v>0?(20*Math.log10(v)).toFixed(1):'-inf')+' dB'});P0('fb','fb');P0('sub','sub');P0('ld','ld');
P0('lfo','lfo',{min:.05,max:8,fmt:v=>v.toFixed(2)+' Hz'});P0('uv','uv',{min:1,max:7,step:1,fmt:v=>''+v});P0('ud','ud',{max:50,fmt:v=>v.toFixed(1)+' ct'});
mk('rev',{get:()=>P.rev,set:v=>{P.rev=v;P.on.Reverb=v>.005},fmt:pct});
mk('del',{max:.5,get:()=>P.del,set:v=>{P.del=v;P.on.Delay=v>.005},fmt:v=>pct(v*2)});
for(let i=0;i<3;i++){
 mk('o'+i+'t',{type:'e',opts:['Saw','Square','Triangle','Sine'],min:0,max:3,step:1,get:()=>Math.max(0,TYN.indexOf(P.o[i].t)),set:v=>{P.o[i].t=TYN[v]}});
 mk('o'+i+'oct',{min:-2,max:2,step:1,get:()=>P.o[i].oct,set:v=>{P.o[i].oct=v},fmt:v=>(v>0?'+':'')+v+' oct'});
 mk('o'+i+'det',{max:40,get:()=>P.o[i].det,set:v=>{P.o[i].det=v},fmt:v=>v.toFixed(1)+' ct'});
 mk('o'+i+'l',{get:()=>P.o[i].l,set:v=>{P.o[i].l=v},fmt:pct})}
mk('det',{max:40,get:()=>P.o.reduce((a,o)=>a+o.det,0)/3,set:v=>P.o.forEach((o,i)=>o.det=v*(i?1:.5)),fmt:v=>v.toFixed(1)+' ct'});
mk('oct',{min:-2,max:2,step:1,get:()=>P.o[0].oct,set:v=>P.o.forEach(o=>o.oct=v)});
mk('ftype',{type:'e',opts:['Low Pass','High Pass','Band Pass','Notch'],min:0,max:3,step:1,get:()=>Math.max(0,FTN.indexOf(P.ftype)),set:v=>{P.ftype=FTN[v]}});
mk('lt',{type:'e',opts:['Cutoff','Pitch','Amp'],min:0,max:2,step:1,get:()=>Math.max(0,LTN.indexOf(P.lt)),set:v=>{P.lt=LTN[v]}});
mk('lshape',{type:'e',opts:['Sine','Triangle','Square','Saw'],min:0,max:3,step:1,get:()=>['sine','triangle','square','sawtooth'].indexOf(P.lshape||'sine'),set:v=>{P.lshape=['sine','triangle','square','sawtooth'][v];if(lfoO)lfoO.type=P.lshape}});
/* every effect in the engine gets on / mix / parameter ids automatically */
FXL.forEach(k=>{mk('on:'+k,{type:'b',max:1,step:1,get:()=>P.on[k]?1:0,set:v=>{P.on[k]=!!v}});mk('mix:'+k,{get:()=>P.mix[k],set:v=>{P.mix[k]=v},fmt:pct});
 (FXS[k]||[]).forEach(([key,lab,mn,mx,st])=>mk('fp:'+k+':'+key,{min:mn,max:mx,step:st>=1?st:0,get:()=>P.fp[k][key],set:v=>{P.fp[k][key]=v},fmt:v=>(+v).toFixed(st>=1?0:2),auto:k}))});
/* master section: real nodes created in init() */
mk('mhp',{def:0,w:1,get:()=>LS.mhp,set:v=>{LS.mhp=v},fmt:v=>Math.round(10*Math.pow(200,v))+' Hz'});LS.mhp=0;
mk('lim',{def:.6,get:()=>LS.lim,set:v=>{LS.lim=v},fmt:v=>(-40+v*40).toFixed(1)+' dB thr'});LS.lim=.4;
function am(){if(typeof MHP!=='undefined'&&MHP){MHP.frequency.value=10*Math.pow(200,LS.mhp);MCP.threshold.value=-40+LS.lim*40}}
mk('tune',{min:-100,max:100,def:0,get:()=>LS.tune,set:v=>{LS.tune=v;pbOff()},fmt:v=>v.toFixed(0)+' ct'});LS.tune=0;
mk('bup',{min:1,max:12,step:1,get:()=>LS.bup,set:v=>{LS.bup=v},fmt:v=>v+' st'});LS.bup=2;
mk('bdn',{min:1,max:12,step:1,get:()=>LS.bdn,set:v=>{LS.bdn=v},fmt:v=>v+' st'});LS.bdn=2;
mk('bpm',{min:40,max:220,step:1,get:()=>LS.bpm,set:v=>{LS.bpm=v;arpRe();seqRe()},fmt:v=>v+' BPM'});LS.bpm=120;
mk('rdecay',{min:.4,max:6,get:()=>LS.rdecay,set:v=>{LS.rdecay=v;clearTimeout(am.t);am.t=setTimeout(()=>{if(ctx&&rev)rev.buffer=ir(v,2.5)},150)},fmt:v=>v.toFixed(1)+' s'});LS.rdecay=1.5;
mk('quality',{type:'e',opts:['ECO','LOW','BALANCED','ULTRA'],min:0,max:3,step:1,get:()=>PERF,set:v=>{PERF=v;$('tier').value=v;applyTier()}});
mk('poly',{type:'e',opts:['4','8','12','16','24','32'],min:0,max:5,step:1,get:()=>{const l=[4,8,12,16,24,32];let b=0;l.forEach((x,i)=>{if(Math.abs(x-TIER[PERF].v)<Math.abs(l[b]-TIER[PERF].v))b=i});return b},set:v=>{TIER[PERF].v=[4,8,12,16,24,32][v]}});
mk('mono',{type:'e',opts:['Poly','Mono','Legato'],min:0,max:2,step:1,def:0});LS.mono=0;PR.mono.get=()=>LS.mono;PR.mono.set=v=>{LS.mono=v};
mk('hold',{type:'b',max:1,step:1,get:()=>S.hold,set:v=>{S.hold=v;if(!v)releaseHold()}});
mk('zoom',{type:'e',opts:['Fit','75%','100%','125%','150%'],min:0,max:4,step:1,get:()=>S.zoom,set:v=>{S.zoom=v;TS.fit&&TS.fit()}});
mk('arpOn',{type:'b',max:1,step:1,get:()=>ARP.on?1:0,set:v=>{ARP.on=!!v;if(!v)arpStop();else if(ARP.held.length)arpStart()}});
mk('arpHold',{type:'b',max:1,step:1,get:()=>ARP.hold?1:0,set:v=>{ARP.hold=!!v;if(!v&&!DOWN.size)arpStop(true)}});
mk('arpRate',{type:'e',opts:['1/4','1/8','1/16','1/32'],min:0,max:3,step:1,get:()=>ARP.rate,set:v=>{ARP.rate=v;arpRe()}});
mk('arpPat',{type:'e',opts:['Up','Down','Ping Pong','As Played','Sin'],min:0,max:4,step:1,get:()=>ARP.pat,set:v=>{ARP.pat=v}});
mk('arpOct',{min:1,max:3,step:1,get:()=>ARP.oct,set:v=>{ARP.oct=v},fmt:v=>v+' oct'});
mk('arpGate',{min:.1,max:1,get:()=>ARP.gate,set:v=>{ARP.gate=v},fmt:pct});
mk('seqRun',{type:'b',max:1,step:1,get:()=>SEQ.run?1:0,set:v=>v?seqStart():seqStop()});
mk('bend',{min:-1,max:1,get:()=>S.bend,set:v=>{S.bend=v;pbOff()},fmt:v=>v.toFixed(2)});mk('modw',{get:()=>S.modw,set:v=>{S.modw=v;pbOff()},fmt:pct});
/* prototype (not yet wired to DSP) params are created on demand by px() */
let pxn=0;function px(label,o={}){const id='x'+(pxn++)+':'+label;mk(id,Object.assign({w:0,fmt:pct},o));return id}
const FMT=(p,v)=>p.type=='e'?p.opts[v]:p.type=='b'?(v?'On':'Off'):p.fmt?p.fmt(v):(+v).toFixed(2);
function gv(id){const p=PR[id];return p?p.get():0}
function nv(id){const p=PR[id];if(!p)return 0;const v=p.get();return p.type=='b'?(v?1:0):clamp((v-p.min)/(p.max-p.min||1),0,1)}
function sv(id,v,silent){const p=PR[id];if(!p)return;v=clamp(+v,p.min,p.max);if(p.step)v=Math.round(v/p.step)*p.step;
 const old=p.get();if(old===v)return;if(!silent&&!sv.nohist)hpush(id,old);p.set(v);if(p.w){am();try{if(ctx)fx()}catch(e){}}paint(id)}
function hpush(id,old){const l=HIS.u[HIS.u.length-1];if(l&&l[0]==id&&Date.now()-l[2]<700){l[2]=Date.now();return}HIS.u.push([id,old,Date.now()]);HIS.r=[];if(HIS.u.length>300)HIS.u.shift()}
function undo(){const h=HIS.u.pop();if(!h)return say('Nothing to undo');HIS.r.push([h[0],gv(h[0]),0]);sv(h[0],h[1],true);say('Undo '+h[0].replace(/^x\d+:/,''))}
function redo(){const h=HIS.r.pop();if(!h)return say('Nothing to redo');HIS.u.push([h[0],gv(h[0]),0]);sv(h[0],h[1],true)}
/* ---------- performance: keys, wheels, hold, mono, arp, sequencer ---------- */
const DOWN=new Set(),SUST=new Set(),_rn0=window.note,_ro0=window.off,
// every engine note (keys, computer keyboard, arp, sequencer) is forwarded to the plugin host when running inside the DAW; the page's own audio is then skipped
rawNote=n=>{if(window.__hostNote)window.__hostNote(n);if(!window.__TRANCE_HOST)_rn0(n)},rawOff=n=>{if(window.__hostOff)window.__hostOff(n);if(!window.__TRANCE_HOST)_ro0(n)};let pbs=null,mws=null;
function mkSrc(){if(!ctx||pbs)return;pbs=ctx.createConstantSource();pbs.offset.value=0;pbs.start();mws=ctx.createConstantSource();mws.offset.value=0;mws.start();pbOff()}
function pbOff(){if(!pbs)return;const t=ctx.currentTime,b=S.bend*(S.bend>=0?LS.bup:LS.bdn)*100+(LS.tune||0);pbs.offset.setTargetAtTime(b,t,.01);mws.offset.setTargetAtTime(S.modw*2400,t,.02)}
function attach(n){if(!ctx)return;mkSrc();am();const v=voices[n];if(!v||v.__m)return;v.__m=1;v.nodes.forEach(x=>{try{if(x.detune)pbs.connect(x.detune)}catch(e){}});try{mws.connect(v.f.detune)}catch(e){}v.__w=v.nodes.slice();v.__f=v.f}
function detach(v){if(!v||!v.__m)return;setTimeout(()=>{try{v.__w.forEach(x=>{try{if(x.detune)pbs.disconnect(x.detune)}catch(e){}});mws.disconnect(v.__f.detune)}catch(e){}},9000)}
function lit(n,on,c){c=c||'d';D.querySelectorAll('.k[data-n="'+n+'"]').forEach(k=>k.classList.toggle(c,!!on))}
function litAll(){D.querySelectorAll('.k.d,.k.a,.k.s').forEach(k=>k.classList.remove('d','a','s'))}
function playOn(n){if(n<0||n>127)return;if(LS.mono){for(const k in voices)if(+k!==n){rawOff(+k);lit(+k,0)}}
 if(SUST.has(n)){SUST.delete(n);const v=voices[n];rawOff(n);detach(v)}rawNote(n);attach(n)}
function pnote(n){DOWN.add(n);lit(n,1);
 if(ARP.on){if(ARP.hold&&DOWN.size==1&&!ARP.fresh){ARP.held=[]}ARP.fresh=0;if(!ARP.held.includes(n))ARP.held.push(n);arpStart();return}
 playOn(n)}
function poff(n){DOWN.delete(n);
 if(ARP.on){if(!ARP.hold){ARP.held=ARP.held.filter(x=>x!==n);if(!ARP.held.length)arpStop(true)}lit(n,0);return}
 if(S.hold){SUST.add(n);return}
 const v=voices[n];rawOff(n);detach(v);lit(n,0)}
function releaseHold(){SUST.forEach(n=>{if(!DOWN.has(n)){const v=voices[n];rawOff(n);detach(v);lit(n,0)}});SUST.clear()}
window.note=pnote;window.off=poff;
const ARP={on:false,hold:false,held:[],rate:2,pat:0,oct:1,gate:.6,i:0,timer:0,cur:null};
const stepMs=()=>240000/(LS.bpm*[4,8,16,32][ARP.rate]);
function arpTick(){if(ARP.cur!=null){rawOff(ARP.cur);lit(ARP.cur,0,'a');ARP.cur=null}
 if(!ARP.held.length)return;let b=ARP.held.slice();if(ARP.pat!=3)b.sort((x,y)=>x-y);let q=[];for(let o=0;o<ARP.oct;o++)b.forEach(n=>q.push(n+12*o));const L=q.length,i=ARP.i++;let k;
 if(ARP.pat==0||ARP.pat==3)k=i%L;else if(ARP.pat==1)k=L-1-i%L;else if(ARP.pat==2){const p=Math.max(1,2*L-2),m=i%p;k=m<L?m:p-m}else k=Math.round((Math.sin(i*.55)+1)/2*(L-1));
 const n=q[clamp(k,0,L-1)];if(LS.mono)for(const x in voices)rawOff(+x);rawNote(n);attach(n);lit(n,1,'a');ARP.cur=n;clearTimeout(ARP.gt);ARP.gt=setTimeout(()=>{if(ARP.cur===n){rawOff(n);lit(n,0,'a');ARP.cur=null}},stepMs()*ARP.gate)}
function arpStart(){if(ARP.timer)return;ARP.i=0;arpTick();ARP.timer=setInterval(arpTick,stepMs())}
function arpStop(clr){clearInterval(ARP.timer);ARP.timer=0;clearTimeout(ARP.gt);if(ARP.cur!=null){rawOff(ARP.cur);lit(ARP.cur,0,'a');ARP.cur=null}if(clr)ARP.held=[]}
function arpRe(){if(ARP.timer){clearInterval(ARP.timer);ARP.timer=setInterval(arpTick,stepMs())}}
const SEQ={run:false,steps:Array.from({length:16},(_,i)=>({on:[0,3,6,8,10,12,14].includes(i),n:[48,51,55,58,53,60,55,58][i%8]})),i:0,t:0,cur:null};
function seqTick(){if(SEQ.cur!=null){rawOff(SEQ.cur);lit(SEQ.cur,0,'s');SEQ.cur=null}const st=SEQ.steps[SEQ.i%16];D.querySelectorAll('.seqc').forEach((c,j)=>c.classList.toggle('cur',j==SEQ.i%16));
 if(st.on){rawNote(st.n);attach(st.n);lit(st.n,1,'s');SEQ.cur=st.n;const n=st.n;setTimeout(()=>{if(SEQ.cur===n){rawOff(n);lit(n,0,'s');SEQ.cur=null}},60000/LS.bpm/4*.8)}SEQ.i++}
function seqStart(){if(SEQ.t)return;SEQ.run=true;SEQ.i=0;seqTick();SEQ.t=setInterval(seqTick,60000/LS.bpm/4);paint('seqRun')}
function seqStop(){SEQ.run=false;clearInterval(SEQ.t);SEQ.t=0;if(SEQ.cur!=null){rawOff(SEQ.cur);lit(SEQ.cur,0,'s');SEQ.cur=null}D.querySelectorAll('.seqc.cur').forEach(c=>c.classList.remove('cur'));paint('seqRun')}
function seqRe(){if(SEQ.t){clearInterval(SEQ.t);SEQ.t=setInterval(seqTick,60000/LS.bpm/4)}}
function panic(){arpStop(true);seqStop();SUST.clear();DOWN.clear();for(const k in voices)rawOff(+k);litAll();say('All notes off')}
/* ---------- control factories ---------- */
const tip=el('div');tip.id='tip';D.body.appendChild(tip);
function showTip(e,id){const p=PR[id];tip.style.display='block';tip.textContent=(p.label||id.replace(/^x\d+:/,''))+': '+FMT(p,p.get())+(p.w?'':'  (prototype)');tip.style.left=e.clientX+14+'px';tip.style.top=e.clientY-30+'px'}
const hideTip=()=>tip.style.display='none';
function reg(id,fn){(BIND[id]=BIND[id]||[]).push(fn);fn()}
function paint(id){(BIND[id]||[]).forEach(f=>f())}
function paintAll(){for(const id in BIND)paint(id)}
function ensure(id,label,o){if(!id)id=px(label||'ctl',o);else if(!PR[id])mk(id,Object.assign({w:0,fmt:pct,label:label},o));else if(!PR[id].w&&label&&!PR[id].label)PR[id].label=label;return id}
function mark(e,id){if(!PR[id].w)e.classList.add('pr');e.title=(PR[id].w?'':'Prototype control: not yet connected to the sound engine. ')+(PR[id].note||'')}
function dragV(e,node,id,len,rev){const p=PR[id];e.preventDefault();node.setPointerCapture(e.pointerId);const y0=e.clientY,v0=nv(id),fine=e.shiftKey;let moved=0;
 const mv=ev=>{const f=ev.shiftKey||fine?.25:1;let n=clamp(v0-(ev.clientY-y0)/len*f*(rev||1),0,1);sv(id,p.min+n*(p.max-p.min));moved=1;showTip(ev,id)};
 const up=()=>{node.removeEventListener('pointermove',mv);node.removeEventListener('pointerup',up);node.removeEventListener('pointercancel',up);hideTip()};
 node.addEventListener('pointermove',mv);node.addEventListener('pointerup',up);node.addEventListener('pointercancel',up)}
function setN(id,n){const p=PR[id];sv(id,p.min+clamp(n,0,1)*(p.max-p.min))}
function stepKey(e,id){const p=PR[id],st=p.step||(p.max-p.min)/50,d={ArrowUp:1,ArrowRight:1,ArrowDown:-1,ArrowLeft:-1,PageUp:5,PageDown:-5}[e.key];if(d){e.preventDefault();e.stopPropagation();sv(id,gv(id)+d*st*(e.shiftKey?.2:1));}else if(e.key=='Home'){sv(id,p.min)}else if(e.key=='End'){sv(id,p.max)}}
function aria(e,id){const p=PR[id];e.setAttribute('aria-valuenow',FMT(p,p.get()));e.setAttribute('aria-valuemin',p.min);e.setAttribute('aria-valuemax',p.max)}
function K(par,x,y,s,label,id,o={}){id=ensure(id,label,o.p);const e=el('div','kn',par);Object.assign(e.style,{left:x+'px',top:y+'px',width:s+'px',height:s+'px'});e.tabIndex=0;e.setAttribute('role','slider');e.setAttribute('aria-label',label||id);
 e.innerHTML='<i class="ring"></i><i class="body"><i class="ind"></i></i>'+(label?'<span class="lb">'+label+'</span>':'');mark(e,id);
 e.onpointerdown=ev=>dragV(ev,e,id,200);e.onwheel=ev=>{ev.preventDefault();const p=PR[id];sv(id,gv(id)-Math.sign(ev.deltaY)*(p.step||(p.max-p.min)/40))};
 e.ondblclick=()=>{const p=PR[id];sv(id,p.dflt!=null?p.dflt:(p.min<0?0:p.min+(p.max-p.min)*.5))};e.onkeydown=ev=>stepKey(ev,id);
 e.onpointerenter=ev=>showTip(ev,id);e.onpointerleave=hideTip;
 reg(id,()=>{e.style.setProperty('--v',nv(id));aria(e,id)});return e}
function F(par,x,y,h,label,id,o={}){id=ensure(id,label,o.p);const e=el('div','fd',par);Object.assign(e.style,{left:x+'px',top:y+'px',height:h+'px'});e.tabIndex=0;e.setAttribute('role','slider');e.setAttribute('aria-label',label||id);
 e.innerHTML='<i class="tr"></i><i class="fl"></i><i class="hd"></i>'+(label?'<span class="lb">'+label+'</span>':'');mark(e,id);
 e.onpointerdown=ev=>{const r=e.getBoundingClientRect();if(!ev.target.classList.contains('hd'))setN(id,1-(ev.clientY-r.top-10*r.height/h)/(r.height-20*r.height/h));dragV(ev,e,id,r.height-20*r.height/h)};
 e.onwheel=ev=>{ev.preventDefault();const p=PR[id];sv(id,gv(id)-Math.sign(ev.deltaY)*(p.step||(p.max-p.min)/40))};e.onkeydown=ev=>stepKey(ev,id);e.onpointerenter=ev=>showTip(ev,id);e.onpointerleave=hideTip;
 reg(id,()=>{e.style.setProperty('--v',nv(id));aria(e,id)});return e}
function B(par,x,y,w,h,label,act,o={}){if(act==null)act='p:btn.'+(S.cur||'')+'.'+label.replace(/<[^>]*>/g,'')+x+'_'+y;const e=el('button','bt'+(o.c?' '+o.c:''),par);Object.assign(e.style,{left:x+'px',top:y+'px',width:w+'px',height:h+'px'});e.innerHTML=label;
 if(typeof act=='string'&&!act.startsWith('@')){const id=ensure(act,o.l||label.replace(/<[^>]*>/g,''),{type:'b',max:1,step:1});e.setAttribute('role','switch');mark(e,id);
  e.onclick=()=>{sv(id,gv(id)?0:1)};reg(id,()=>{e.classList.toggle('on',!!gv(id));e.setAttribute('aria-pressed',!!gv(id))})}
 else{if(o.proto){e.classList.add('pr');e.title='Prototype control: not yet connected.'}e.onclick=typeof act=='function'?act:()=>ACT[act.slice(1)]&&ACT[act.slice(1)](e)}return e}
function SL(par,x,y,w,id,o={}){id=ensure(id,o.l||'select',{type:'e',opts:o.opts||['A','B'],min:0,max:(o.opts||['A','B']).length-1,step:1});const p=PR[id],e=el('select','sl',par);Object.assign(e.style,{left:x+'px',top:y+'px',width:w+'px'});
 p.opts.forEach((t,i)=>{const op=el('option',0,e);op.value=i;op.textContent=(o.pre||'')+t});mark(e,id);e.onchange=()=>sv(id,+e.value);e.setAttribute('aria-label',o.l||id);reg(id,()=>e.value=gv(id));return e}
function T(par,x,y,t,c){const e=el('div','tx '+(c||''),par);e.style.left=x+'px';e.style.top=y+'px';e.innerHTML=t;return e}
function PN(par,x,y,w,h,title,pw){const e=el('div','pn',par);Object.assign(e.style,{left:x+'px',top:y+'px',width:w+'px',height:h+'px'});return e}
function WH(par,x,y,h,label,id){const e=el('div','whl',par);Object.assign(e.style,{left:x+'px',top:y+'px',height:h+'px'});e.innerHTML='<i></i><span class="lb">'+label+'</span>';e.setAttribute('role','slider');e.setAttribute('aria-label',label);e.tabIndex=0;
 const p=PR[id];e.onpointerdown=ev=>{ev.preventDefault();e.setPointerCapture(ev.pointerId);const mv=v=>{const r=e.getBoundingClientRect();setN(id,1-(v.clientY-r.top)/r.height)};mv(ev);e.onpointermove=mv;
  e.onpointerup=e.onpointercancel=()=>{e.onpointermove=null;if(id=='bend')sv('bend',0,true)}};e.onkeydown=ev=>stepKey(ev,id);reg(id,()=>e.style.setProperty('--v',(gv(id)-p.min)/(p.max-p.min)));return e}
function KB(par,x,y,w,h,start,whites,lab){start+=12*S.KO;while([1,3,6,8,10].includes(start%12))start--;const e=el('div','kbd',par);Object.assign(e.style,{left:x+'px',top:y+'px',width:w+'px',height:h+'px'});e.setAttribute('role','group');e.setAttribute('aria-label','Keyboard');
 const kw=w/whites,bw=kw*.62;let wi=0,n=start;while(wi<whites){const bl=[1,3,6,8,10].includes(n%12),k=el('div','k'+(bl?' b':''),e);k.dataset.n=n;
  if(bl){k.style.left=(wi*kw-bw/2)+'px';k.style.width=bw+'px'}else{k.style.left=wi*kw+'px';k.style.width=kw+'px';if(n%12==0&&lab)k.textContent='C'+(Math.floor(n/12)-1);wi++}n++}
 const cur={};const hit=ev=>{const t=D.elementFromPoint(ev.clientX,ev.clientY);return t&&t.classList.contains('k')&&e.contains(t)?+t.dataset.n:null};
 e.onpointerdown=ev=>{ev.preventDefault();e.setPointerCapture(ev.pointerId);const n=hit(ev);if(n!=null){cur[ev.pointerId]=n;note(n)}};
 e.onpointermove=ev=>{if(!(ev.pointerId in cur))return;const n=hit(ev),o=cur[ev.pointerId];if(n!=null&&n!==o){off(o);cur[ev.pointerId]=n;note(n)}};
 const up=ev=>{if(ev.pointerId in cur){off(cur[ev.pointerId]);delete cur[ev.pointerId]}};e.onpointerup=e.onpointercancel=up;e.onlostpointercapture=up;
 DOWN.forEach(n=>lit(n,1));return e}
const ACT={};
Object.assign(window,{TS:{BIND,S,PR,LS,mk,px,gv,sv,nv,paint,paintAll,reg,say,K,F,B,SL,T,PN,WH,KB,el,D,clamp,ACT,undo,redo,panic,FMT,nname,ensure,HIS,ARP,SEQ,lit,litAll,am,DOWN,releaseHold,seqStart,seqStop,arpStop,TYN,FTN,pnote,poff}});
})();
