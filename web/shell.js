/* TRANCE SUITE shell: navigation, stage scaling, displays, library, preset helpers, render loop. */
(()=>{
'use strict';
const TS=window.TS,{S,PR,LS,gv,sv,nv,paint,paintAll,reg,say,K,F,B,SL,T,PN,WH,KB,el,D,clamp,ACT,FMT}=TS;
const $=id=>D.getElementById(id),IFS={},DR=[],NAMES=[];
TS.IFS=IFS;TS.DR=DR;TS.NAMES=NAMES;
let stage,sw,vp,fd=new Uint8Array(128),td=new Uint8Array(256),LV=0,bg=[];
S.reduce=matchMedia('(prefers-reduced-motion:reduce)').matches;
/* ---------- canvas helper + displays ---------- */
function CV(par,x,y,w,h,draw,cls){const c=el('canvas','cv '+(cls||''),par);Object.assign(c.style,{left:x+'px',top:y+'px',width:w+'px',height:h+'px'});c.width=w*2;c.height=h*2;const g=c.getContext('2d');g.scale(2,2);DR.push(t=>{g.clearRect(0,0,w,h);draw(g,w,h,t,c)});return c}
const wf={sawtooth:u=>2*u-1,square:u=>u<.5?1:-1,triangle:u=>u<.5?4*u-1:3-4*u,sine:u=>Math.sin(u*6.2832)};
const glow=(g,c,b)=>{g.strokeStyle=c;g.shadowColor=c;g.shadowBlur=b||8};
TS.dWave=(i,col)=>(g,w,h)=>{glow(g,col);g.lineWidth=2.5;g.beginPath();const f=wf[P.o[i].t]||wf.sine;for(let x=0;x<=w;x+=2){const y=h/2-f((x/w*2.3)%1)*h*.38*(.4+P.o[i].l);x?g.lineTo(x,y):g.moveTo(x,y)}g.stroke()};
function envPts(w,h,ids){const a=gv(ids[0]),d=gv(ids[1]),s=gv(ids[2]),r=gv(ids[3]),xa=(.02+.22*a)*w,xd=xa+(.04+.26*d)*w,xh=xd+.12*w,xr=xh+(.04+.26*r)*w,pad=10,H=h-pad*2;
 return[[.02*w,h-pad],[xa,pad],[xd,pad+H*(1-s)],[xh,pad+H*(1-s)],[xr,h-pad]]}
TS.dEnv=(ids,col,edit)=>(g,w,h)=>{const p=envPts(w,h,ids);g.strokeStyle='rgba(120,160,255,.15)';g.lineWidth=1;for(let i=1;i<6;i++){g.beginPath();g.moveTo(i*w/6,0);g.lineTo(i*w/6,h);g.stroke()}
 glow(g,col,10);g.lineWidth=2.5;g.fillStyle=col+'22';g.beginPath();p.forEach((q,i)=>i?g.lineTo(q[0],q[1]):g.moveTo(q[0],q[1]));g.stroke();g.shadowBlur=0;g.lineTo(p[4][0],h);g.lineTo(p[0][0],h);g.fill();
 if(edit){g.fillStyle='#fff';g.shadowColor=col;g.shadowBlur=8;[1,2,4].forEach(i=>{g.beginPath();g.arc(p[i][0],p[i][1],5,0,7);g.fill()})}};
function envEdit(c,ids,w,h){let n=-1;const mp=e=>{const r=c.getBoundingClientRect();return[(e.clientX-r.left)/r.width*w,(e.clientY-r.top)/r.height*h]};
 c.style.touchAction='none';c.style.cursor='pointer';c.onpointerdown=e=>{const [x,y]=mp(e),p=envPts(w,h,ids);let b=1e9;[1,2,4].forEach(i=>{const dd=Math.hypot(p[i][0]-x,p[i][1]-y);if(dd<b){b=dd;n=i}});if(b>40)n=-1;if(n>=0){c.setPointerCapture(e.pointerId);c.onpointermove(e)}};
 c.onpointermove=e=>{if(n<0)return;const [x,y]=mp(e),p=envPts(w,h,ids),xa=p[1][0],xh=p[3][0];
  if(n==1)sv(ids[0],(x/w-.02)/.22*(PR[ids[0]].max-PR[ids[0]].min)+PR[ids[0]].min);
  if(n==2){sv(ids[1],(x-xa)/w/.26-.04/.26);sv(ids[2],1-(y-10)/(h-20))}
  if(n==4)sv(ids[3],(x-xh)/w/.26-.04/.26)};c.onpointerup=c.onpointercancel=()=>n=-1}
TS.envEdit=envEdit;
function mag(type,f,fc,q){const s=f/fc,a=1-s*s,b=s/q,den=Math.hypot(a,b)||1e-6;return type==0?1/den:type==1?s*s/den:type==2?(b)/den:Math.hypot(a,0)/den}
TS.dFilt=(cutId,resId,typeId,col,sig)=>(g,w,h)=>{const cut=sig?40*Math.pow(2,gv(cutId)*8.2):80*Math.pow(2,gv(cutId)*7),q=.5+gv(resId)*(sig?3:12),ty=typeId?gv(typeId):0;
 g.strokeStyle='rgba(120,160,255,.15)';for(let i=1;i<5;i++){g.beginPath();g.moveTo(0,i*h/5);g.lineTo(w,i*h/5);g.stroke()}
 glow(g,col,10);g.lineWidth=2.5;g.fillStyle=col+'22';g.beginPath();for(let x=0;x<=w;x+=2){const f=20*Math.pow(1000,x/w),m=mag(ty,f,cut,q),y=h-clamp(Math.log10(m*3+.01)/1.6+.35,0,1)*h*.9-4;x?g.lineTo(x,y):g.moveTo(x,y)}g.stroke();
 g.shadowBlur=0;g.lineTo(w,h);g.lineTo(0,h);g.fill();const cx=Math.log(cut/20)/Math.log(1000)*w;g.fillStyle='#fff';g.beginPath();g.arc(cx,h*.45,5,0,7);g.fill()};
function peaks(buf,n){const d=buf.getChannelData(0),st=Math.floor(d.length/n),o=new Float32Array(n);for(let i=0;i<n;i++){let m=0;for(let j=0;j<st;j+=Math.max(1,st>>5)){const v=Math.abs(d[i*st+j]||0);if(v>m)m=v}o[i]=m}return o}
let pk=null,pkb=null;
TS.dSmp=(stereo)=>(g,w,h)=>{if(typeof sample!=='undefined'&&sample){if(pkb!==sample){pkb=sample;pk=peaks(sample,Math.floor(w))}
 const gr=g.createLinearGradient(0,0,w,0);gr.addColorStop(0,'#ff3fe0');gr.addColorStop(.5,'#8a5bff');gr.addColorStop(1,'#38e1ff');g.fillStyle=gr;g.shadowColor='#b45bff';g.shadowBlur=6;
 const rows=stereo?2:1;for(let r=0;r<rows;r++){const cy=h*(r+.5)/rows,hh=h/rows*.46;for(let i=0;i<pk.length;i++){const a=pk[i]*hh;g.fillRect(i,cy-a,1,a*2||1)}}
 g.shadowBlur=0;const act=Object.keys(voices).length;if(act&&S.t0){const rate=Math.pow(2,(lastN-60)/12),pos=(performance.now()-S.t0)/1000*rate/sample.duration;let u=$('loop').checked?pos%1:pos;if(u<1){g.fillStyle='#fff';g.fillRect(u*w,0,2,h)}}
 g.fillStyle='#fff';g.font='700 13px system-ui';g.fillText($('smp').textContent,10,h-8)}
 else{g.fillStyle='rgba(220,210,255,.8)';g.font='700 18px system-ui';g.textAlign='center';g.fillText('Click or drop an audio file here (.wav .ogg .mp3)',w/2,h/2-4);g.font='13px system-ui';g.fillText('Library > Samples can also link a whole folder of one-shots',w/2,h/2+20);g.textAlign='left'}};
TS.dWT=()=>(g,w,h,t)=>{const rows=20;for(let r=rows-1;r>=0;r--){const k=r/rows,col='hsl('+(300-k*110)+',100%,'+(55+k*10)+'%)',y0=h*.78-k*h*.5;g.lineWidth=1.4;glow(g,col,6);g.beginPath();
 for(let x=0;x<=w;x+=4){const u=x/w,e=(fd[Math.min(127,(u*60+r)|0)]||0)/255,y=y0-(Math.sin(u*9+t/900+r*.35)*.5+.5)*h*.18*(.45+e*1.6)*Math.sin(u*3.14)-Math.exp(-Math.pow((u-.5-Math.sin(t/2500+r*.1)*.2)*5,2))*h*.22*(.6+e);x?g.lineTo(x,y):g.moveTo(x,y)}g.stroke()}};
TS.dScope=()=>(g,w,h)=>{const m=S.scope||0;glow(g,'#38e1ff',9);g.lineWidth=2;g.beginPath();if(m==0){for(let i=0;i<256;i++){const x=i/255*w,y=h/2+(td[i]-128)/128*h*.45;i?g.lineTo(x,y):g.moveTo(x,y)}}else if(m==1){for(let i=0;i<240;i++){const x=w/2+(td[i]-128)/128*w*.4,y=h/2+(td[i+12]-128)/128*h*.42;i?g.lineTo(x,y):g.moveTo(x,y)}}g.stroke();
 if(m==2){g.shadowBlur=0;g.fillStyle='#e6dcff';g.font='600 15px system-ui';['Engine: Web Audio (browser)','Voices: '+Object.keys(voices).length+' / '+TIER[PERF].v,'Sample rate: '+(ctx?ctx.sampleRate:'-')+' Hz','Latency mode: '+TIER[PERF].lat,'Unison voices: '+P.uv].forEach((l,i)=>g.fillText(l,16,32+i*24))}};
TS.dMeter=(n,hz)=>(g,w,h)=>{const bw=w/ (hz?1:1),segs=14,sh=(h-2)/segs;for(let i=0;i<segs;i++){const on=LV*segs*1.25>i,c=i>11?'#ff3f5f':i>8?'#ffd23f':'#38e1ff';g.fillStyle=on?c:'rgba(255,255,255,.1)';if(on){g.shadowColor=c;g.shadowBlur=5}else g.shadowBlur=0;g.fillRect(0,h-(i+1)*sh+1,w,sh-2)}};
TS.dLfo=(shapeId,hzId,col)=>(g,w,h,t)=>{const sh=shapeId==null?0:gv(shapeId),f=['sine','triangle','square','sawtooth'][sh]||'sine';glow(g,col,8);g.lineWidth=2.2;g.beginPath();for(let x=0;x<=w;x+=2){const y=h/2-wf[f]((x/w*1.5)%1)*h*.32;x?g.lineTo(x,y):g.moveTo(x,y)}g.stroke()};
TS.dXY=()=>(g,w,h)=>{for(let j=0;j<22;j++){g.strokeStyle='hsla('+(190+j*5)+',85%,60%,.45)';g.lineWidth=1;g.beginPath();for(let x=0;x<=60;x++){const u=x/60,y=j/22+.04*Math.sin(u*9+j*.4+P.seed)+.05*(terr(j%8,u,j/22)-.5);x?g.lineTo(u*w,y*h):g.moveTo(u*w,y*h)}g.stroke()}
 glow(g,'#fff',14);g.fillStyle='#38e1ff';g.beginPath();g.arc(hx*w,hy*h,9,0,7);g.fill()};
TS.xyEdit=(c,w,h)=>{c.style.touchAction='none';const mv=e=>{const r=c.getBoundingClientRect();hx=clamp((e.clientX-r.left)/r.width,0,1);hy=clamp((e.clientY-r.top)/r.height,0,1);field();paint('macro')};let on=0;c.onpointerdown=e=>{on=1;c.setPointerCapture(e.pointerId);mv(e)};c.onpointermove=e=>on&&mv(e);c.onpointerup=c.onpointercancel=()=>on=0};
TS.dOrb=()=>(g,w,h,t)=>{const cx=w/2,cy=h/2,A=1+LV*.35,r=w*.46*A;let gr=g.createRadialGradient(cx,cy,2,cx,cy,r);gr.addColorStop(0,'#fff');gr.addColorStop(.12,'#d8a8ff');gr.addColorStop(.4,'#6a2cff');gr.addColorStop(.8,'#150a5a');gr.addColorStop(1,'#050220');g.fillStyle=gr;g.beginPath();g.arc(cx,cy,w/2,0,7);g.fill();
 g.globalCompositeOperation='lighter';for(let k=0;k<6;k++){const col=k%2?'#38e1ff':'#ff4fe0';glow(g,col,12);g.lineWidth=3-k*.3;g.beginPath();for(let i=0;i<=80;i++){const u=i/80,a=u*6.283+t/1800*(k%2?1:-1)+k,rr=r*(.15+.75*Math.abs(Math.sin(u*3.14+k*.5+t/2600)));const x=cx+Math.cos(a)*rr,y=cy+Math.sin(a*(1+k*.04))*rr*.8;i?g.lineTo(x,y):g.moveTo(x,y)}g.stroke()}
 g.globalCompositeOperation='source-over'};
/* ---------- misc helpers ---------- */
const fav=()=>{try{return JSON.parse(localStorage['trance.fav']||'[]')}catch(e){return[]}};
ACT.prev=()=>step(-1);ACT.next=()=>step(1);ACT.dice=()=>{$('seed').value=(Math.random()*5e5)|0;gen()};ACT.undo=()=>TS.undo();ACT.redo=()=>TS.redo();ACT.panic=()=>TS.panic();
ACT.lib=()=>openLib();ACT.fav=()=>{let f=fav();const i=f.indexOf(P.name);i<0?f.push(P.name):f.splice(i,1);try{localStorage['trance.fav']=JSON.stringify(f)}catch(e){}syncNames();say(i<0?'Added to favorites':'Removed from favorites')};
ACT.zoom=()=>sv('zoom',(gv('zoom')+1)%5);ACT.sphere=()=>{S.sph=!S.sph;say(S.sph?'Sphere: audio-reactive':'Sphere: calm');LV=0};
ACT.store=()=>modal('TRANCE STORE','<p>The preset/sound store is not built yet. This button is the reserved place for it (planned).</p><p>For now, sounds come from the procedural banks, your own samples and your saved presets (Library).</p>');
ACT.about=()=>modal('ABOUT TRANCE','<p><b>TRANCE</b> by <b>Hazel Bandz</b> &middot; S1gns Of L1fe</p><p>Browser build: Web Audio engine with 5 interfaces (Zensphere, Nexus 5, Custom Tone, Tranquility, Traveler). Orange dots on controls mark prototype controls that are not connected to the sound engine yet.</p><p>Keyboard: A W S E D F T G Y H U J K O L P play notes, Z / X change octave. MIDI keyboards work in Chrome/Edge.</p>');
ACT.loadsmp=()=>{const i=D.createElement('input');i.type='file';i.accept='audio/*,.wav,.ogg,.mp3,.flac,.m4a';i.onchange=()=>i.files[0]&&loadFile(i.files[0]);i.click()};
ACT.rec=e=>{if(S.rec){S.rec.stop();return}if(!ctx||!window.MediaRecorder){if(!ctx)TS.pnote&&say('Play a note first so audio starts, then press record');else say('Recording is not supported in this browser');return}
 const dst=ctx.createMediaStreamDestination();master.connect(dst);const mr=new MediaRecorder(dst.stream),ch=[];mr.ondataavailable=x=>ch.push(x.data);e.classList.add('on');
 mr.onstop=async()=>{e.classList.remove('on');S.rec=null;try{master.disconnect(dst)}catch(_){}try{const b=await new Blob(ch).arrayBuffer();sample=await ctx.decodeAudioData(b);$('smp').textContent='OSC 2: recording';say('Recording loaded as sample ('+sample.duration.toFixed(1)+' s)')}catch(err){say('Could not decode the recording')}};mr.start();S.rec=mr;say('Recording the master output... press again to stop')};
ACT.play=()=>{if(typeof sample==='undefined'||!sample){say('Load a sample first');return}TS.pnote(60);setTimeout(()=>TS.poff(60),$('loop').checked?1500:Math.min(4000,sample.duration*1000))};
ACT.stop=()=>TS.panic();
ACT.loop=e=>{const l=$('loop');l.checked=!l.checked;e.classList.toggle('on',l.checked)};
ACT.solo=e=>{if(!S.solo){S.solo=[P.o[0].l,P.o[2].l,P.sub];P.o[0].l=0;P.o[2].l=0;P.sub=0;e.classList.add('on');say('Sample-only: other oscillators muted')}else{[P.o[0].l,P.o[2].l,P.sub]=S.solo;S.solo=null;e.classList.remove('on')}paintAll();fx()};
async function loadFile(f){if(!/\.(wav|ogg|mp3|flac|m4a|aac)$/i.test(f.name)){say('Unsupported file type: '+f.name);return}
 if(SH.c)SH.u.push(SH.c);SH.r=[];SH.c={f,lp:$('loop').checked};await loadS(f);if(/^OSC 2/.test($('smp').textContent)){say('Loaded '+f.name);pk=null;pkb=null}else say('Could not decode '+f.name)}
TS.loadFile=loadFile;
function modal(t,h,cb){const m=el('div','mdl',D.body);const b=el('div',0,m);b.innerHTML='<h2>'+t+'</h2>'+h+'<div class="row"><button class="cl">Close</button></div>';const c=()=>{m.remove();D.removeEventListener('keydown',k)},k=e=>e.key=='Escape'&&c();D.addEventListener('keydown',k);b.querySelector('.cl').onclick=c;m.onclick=e=>e.target==m&&c();if(cb)cb(b);return b}
TS.modal=modal;
/* ---------- library / presets ---------- */
const UP=()=>{try{return JSON.parse(localStorage['trance.presets']||'{}')}catch(e){return{}}},UPS=o=>{try{localStorage['trance.presets']=JSON.stringify(o);return true}catch(e){return false}};
function snap(){return JSON.parse(JSON.stringify(P))}
function loadSnap(o){P=Object.assign(JSON.parse(JSON.stringify(P)),o);$('pname').textContent=P.name;syncUI();hx=P.home?P.home[0]:.5;hy=P.home?P.home[1]:.5;field();fx();fxui();syncNames();paintAll()}
TS.libUI=function(c){c.innerHTML='';const sec=t=>{const h=el('h2',0,c);h.textContent=t;h.style.cssText='font-size:14px;margin:12px 0 4px;color:#c8a8ff'};
 sec('Sound banks');const r=el('div','row',c);const bk=el('select',0,r);[...$('bank').options].forEach(o=>{const x=el('option',0,bk);x.value=o.value;x.textContent=o.textContent});bk.value=$('bank').value;
 const ct=el('select',0,r),fill=()=>{$('bank').value=bk.value;fillCat(+bk.value);ct.innerHTML=$('fcat').innerHTML;ct.value=$('fcat').value};fill();bk.onchange=fill;
 const sd=el('input',0,r);sd.type='number';sd.min=0;sd.value=$('seed').value;sd.style.width='90px';const go=el('button',0,r);go.textContent='Load';go.onclick=()=>{$('bank').value=bk.value;fillCat(+bk.value);$('fcat').value=ct.value;$('seed').value=sd.value;gen();say('Loaded '+P.name)};
 const rn=el('button',0,r);rn.textContent='Random';rn.onclick=()=>{sd.value=(Math.random()*5e5)|0;go.onclick()};
 sec('My presets');const r2=el('div','row',c),nm=el('input',0,r2);nm.placeholder='Preset name';nm.value=P.name;const sb=el('button',0,r2);sb.textContent='Save';const ib=el('button',0,r2);ib.textContent='Import .json';const ls=el('div',0,c);
 const draw=()=>{ls.innerHTML='';const u=UP(),ks=Object.keys(u);if(!ks.length)ls.innerHTML='<div class="item" style="opacity:.6;cursor:default">No saved presets yet</div>';ks.forEach(k=>{const it=el('div','item',ls);it.innerHTML='<span>'+(fav().includes(k)?'&#9733; ':'')+k.replace(/</g,'&lt;')+'</span> ';const ex=el('button',0,it),dl=el('button',0,it);ex.textContent='Export';dl.textContent='Delete';ex.style.marginLeft=dl.style.marginLeft='8px';
  it.onclick=e=>{if(e.target==ex||e.target==dl)return;loadSnap(u[k]);say('Loaded preset '+k)};ex.onclick=()=>dl2(k+'.trance-preset.json',JSON.stringify(u[k]));dl.onclick=()=>{delete u[k];UPS(u);draw()}})};
 sb.onclick=()=>{const n=nm.value.trim();if(!n)return say('Enter a name first');const u=UP();u[n]=snap();u[n].name=n;if(UPS(u)){say('Saved preset '+n);draw()}else say('Could not save (browser storage unavailable)')};
 ib.onclick=()=>{const i=D.createElement('input');i.type='file';i.accept='.json';i.onchange=async()=>{try{const o=JSON.parse(await i.files[0].text());if(!o||!Array.isArray(o.o)||!o.on)throw 0;const u=UP();u[o.name||i.files[0].name]=o;UPS(u);draw();say('Imported '+(o.name||'preset'))}catch(e){say('Not a valid TRANCE preset file')}};i.click()};draw();
 sec('Samples & one-shots');const r3=el('div','row',c);const a=el('button',0,r3);a.textContent='Load sample...';a.onclick=ACT.loadsmp;const f=el('button',0,r3);f.textContent='Link a folder...';f.onclick=()=>{$('add').click();setTimeout(sl,1500)};const lp=el('label',0,r3);lp.innerHTML='<input type="checkbox"> loop';lp.firstChild.checked=$('loop').checked;lp.firstChild.onchange=e=>$('loop').checked=e.target.checked;
 const dz=el('div','item',c);dz.textContent='Drop audio files here';dz.style.cssText='border:1px dashed #8a4dff;text-align:center;cursor:default';dz.ondragover=e=>e.preventDefault();dz.ondrop=e=>{e.preventDefault();const fs=[...e.dataTransfer.files];addFiles(fs);if(fs[0])loadFile(fs[0]);sl()};
 const sls=el('div',0,c);const sl=()=>{sls.innerHTML='';Object.keys(folders).forEach(k=>{const h=el('div','item',sls);h.innerHTML='<b>'+k.replace(/</g,'&lt;')+'</b> ('+folders[k].length+')';h.onclick=()=>{[...sls.querySelectorAll('.sf')].forEach(x=>x.remove());folders[k].slice(0,200).forEach(fl=>{const i=el('div','item sf',sls);i.textContent='  '+fl.name;i.onclick=e=>{e.stopPropagation();loadFile(fl)}})}})};sl();
 const hint=el('p',0,c);hint.style.opacity='.7';hint.textContent='Skins (looks) are separate from presets (sounds). Presets are stored in this browser; use Export to keep a file.'};
function dl2(name,txt){const a=D.createElement('a');a.href=URL.createObjectURL(new Blob([txt],{type:'application/json'}));a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),4000)}
function openLib(){modal('LIBRARY','<div id="libc"></div>',b=>TS.libUI(b.querySelector('#libc')))}
/* ---------- preset header widgets ---------- */
TS.pname=(par,x,y,w,h,o={})=>{const e=el('div','pill',par);Object.assign(e.style,{left:x+'px',top:y+'px',width:w+'px',height:h+'px',font:'700 '+(o.fs||24)+'px system-ui'});const n=el('span',0,e);n.style.cssText='overflow:hidden;text-overflow:ellipsis;white-space:nowrap';NAMES.push(n);
 const pr=B(par,x-w/2+26,y,40,h-12,'&#8249;','@prev',{c:'ic'}),nx=B(par,x+w/2-26,y,40,h-12,'&#8250;','@next',{c:'ic'});pr.title='Previous preset';nx.title='Next preset';pr.setAttribute('aria-label','Previous preset');nx.setAttribute('aria-label','Next preset');
 if(o.star){const s=B(par,x+w/2-70,y,36,h-12,'&#9734;','@fav',{c:'ic'});s.title='Favorite';NAMES.push({set textContent(v){s.innerHTML=fav().includes(P.name)?'&#9733;':'&#9734;'}})}};
function syncNames(){NAMES.forEach(n=>n.textContent=P.name)}TS.syncNames=syncNames;
const g0=window.gen;window.gen=function(){g0();syncNames();paintAll();if(S.afterGen)S.afterGen()};
TS.topbar=(par,o)=>{const t=(b,ti)=>{b.title=ti;b.setAttribute('aria-label',ti)};
 if(o.dice)t(B(par,o.dice[0],o.dice[1],o.dice[2]||52,o.dice[3]||40,'&#127922;','@dice',{c:'ic sq'}),'Random preset');
 if(o.undo){t(B(par,o.undo[0],o.undo[1],46,38,'&#8630;','@undo',{c:'ic sq'}),'Undo');t(B(par,o.undo[0]+52,o.undo[1],46,38,'&#8631;','@redo',{c:'ic sq'}),'Redo')}
 if(o.lib)B(par,o.lib[0],o.lib[1],o.lib[2]||120,40,'&#128193; LIBRARY','@lib',{c:'sq'});if(o.store)B(par,o.store[0],o.store[1],o.store[2]||110,40,'&#128722; STORE','@store',{c:'sq'})};
/* ---------- layout host ---------- */
function fit(){if(!sw)return;const W=vp.clientWidth,Hh=vp.clientHeight,z=[0,.75,1,1.25,1.5][S.zoom],sc=z||Math.min(W/1672,Hh/941);sw.style.width=1672*sc+'px';sw.style.height=941*sc+'px';stage.style.transform='scale('+sc+')'}
TS.fit=fit;
function render(){DR.length=0;NAMES.length=0;for(const k in TS.BIND||{})delete TS.BIND[k];stage.querySelectorAll(':scope>:not(#bgc)').forEach(x=>x.remove());S.afterGen=null;const d=IFS[S.cur];stage.className=(d.skin=='silver'?'sk-silver':'sk-neon')+(S.proto?' showpr':'');d.build(stage);syncNames();paintAll();
 D.querySelectorAll('#sbar [data-if]').forEach(b=>b.classList.toggle('on',b.dataset.if==S.cur));$('ctsk').style.display=S.cur=='ct'?'':'none';$('ctsk').textContent='Skin '+S.ct;try{localStorage['trance.if']=S.cur+S.ct}catch(e){}}
TS.render=render;TS.go=k=>{if(!IFS[k])return;S.cur=k;render()};
TS.regIf=(k,name,skin,build)=>IFS[k]={name,skin,build};
function bgloop(t){const c=$('bgc');if(!c||S.reduce||S.cur=='zen')return;const g=c.getContext('2d');g.clearRect(0,0,1672,941);if(!bg.length)for(let i=0;i<90;i++)bg.push([Math.random()*1672,Math.random()*941,Math.random()*1.8+.4,Math.random()*.25+.05,Math.random()*6]);
 g.fillStyle='#cdbbff';bg.forEach(p=>{p[1]-=p[3];if(p[1]<0)p[1]=941;g.globalAlpha=.35+.35*Math.sin(t/700+p[4]);g.beginPath();g.arc(p[0],p[1],p[2],0,7);g.fill()});g.globalAlpha=1}
function loop(t){requestAnimationFrame(loop);if(!S.open||D.hidden)return;
 if(window.__TRANCE_HOST){if(t-(loop.l||0)<30)return;loop.l=t}   /* plugin: 30 fps is plenty and halves idle CPU */
 if(typeof an!=='undefined'&&an){an.getByteFrequencyData(fd);an.getByteTimeDomainData(td);let m=0;for(let i=0;i<256;i+=2)m=Math.max(m,Math.abs(td[i]-128));LV+=((m/128*1.6)-LV)*(m/128*1.6>LV?.5:.08)}else{LV*=.9}
 LV=clamp(LV,0,1);bgloop(t);DR.forEach(f=>f(t));const c=$('cpuv');if(c&&t-(loop.t||0)>500){loop.t=t;c.textContent=Object.keys(voices).length+' voices'}}
/* ---------- build the shell ---------- */
function init(){const s=el('div',0,D.body);s.id='suite';s.innerHTML='<div id="sbar"><span class="brand">TRANCE</span></div><div id="vp"><div id="sw"><div id="stage"><canvas id="bgc" width="1672" height="941"></canvas></div></div></div>';
 const bar=s.firstChild;[['zen','01 Zensphere'],['nx','02 Nexus 5'],['ct','03 Custom Tone'],['tq','04 Tranquility'],['tr','05 Traveler']].forEach(([k,n],i)=>{const b=el('button',0,bar);b.textContent=n;b.dataset.if=k;b.title='Alt+'+(i+1);b.onclick=()=>TS.go(k)});
 const sk=el('button',0,bar);sk.id='ctsk';sk.title='Switch Custom Tone between its two skins';sk.onclick=()=>{S.ct=S.ct=='A'?'B':'A';render()};
 const sp=el('span','sp',bar);const mk2=(t,f,ti)=>{const b=el('button',0,bar);b.innerHTML=t;b.onclick=f;if(ti)b.title=ti;return b};
 mk2('&minus; Oct',()=>{S.KO=Math.max(-3,S.KO-1);window.KO=S.KO;render()},'Keyboard octave down (Z)');const od=el('small',0,bar);od.id='octd';mk2('Oct +',()=>{S.KO=Math.min(3,S.KO+1);window.KO=S.KO;render()},'Keyboard octave up (X)');
 mk2('Hold',e=>{sv('hold',gv('hold')?0:1);e.target.classList.toggle('on',gv('hold'))},'Sustain latch: keep notes ringing');mk2('Panic',()=>TS.panic(),'All notes off');
 const pm=mk2('Proto dots',()=>{S.proto=!S.proto;stage.classList.toggle('showpr',S.proto);pm.classList.toggle('on',S.proto)},'Orange dots mark controls not yet connected to the sound engine');pm.classList.add('on');
 mk2('Engine view',()=>{S.open=false;s.hidden=true;$('app').scrollIntoView();syncUI();},'The original engine page with all raw controls');
 el('small',0,bar).id='cpuv';const led=el('span','led',bar);led.id='aled';led.title='Audio engine state';
 setInterval(()=>{led.classList.toggle('on',typeof ctx!=='undefined'&&!!ctx&&ctx.state=='running');$('octd').textContent='Oct '+(S.KO>=0?'+':'')+S.KO},400);
 vp=$('vp');sw=$('sw');stage=$('stage');new ResizeObserver(fit).observe(vp);
 const back=D.createElement('button');back.textContent='Back to TRANCE interfaces';back.style.cssText='position:fixed;right:10px;top:10px;z-index:45;display:none;background:#7a3bff;color:#fff;border:1px solid #fff;border-radius:8px;padding:8px 12px';D.body.appendChild(back);
 back.onclick=()=>{S.open=true;s.hidden=false;back.style.display='none';render()};const eng=bar.querySelector('button:nth-last-of-type(1)');
 [...bar.querySelectorAll('button')].find(b=>b.textContent=='Engine view').addEventListener('click',()=>back.style.display='block');
 const t=el('div');t.id='toast';D.body.appendChild(t);
 D.addEventListener('keydown',e=>{if(e.target.tagName=='INPUT'||e.target.tagName=='SELECT'||!S.open)return;
  if(e.altKey&&e.key>='1'&&e.key<='5'){TS.go(['zen','nx','ct','tq','tr'][e.key-1]);e.preventDefault()}
  else if(e.key=='z'||e.key=='x'){S.KO=clamp(S.KO+(e.key=='x'?1:-1),-3,3);window.KO=S.KO;render()}
  else if((e.ctrlKey||e.metaKey)&&e.key=='z'){e.preventDefault();e.shiftKey?TS.redo():TS.undo()}else if(e.key=='Escape')TS.panic()});
 D.addEventListener('dragover',e=>{if(S.open)e.preventDefault()});D.addEventListener('drop',e=>{if(!S.open)return;e.preventDefault();const f=e.dataTransfer.files[0];if(f)loadFile(f)});
 S.KO=0;window.KO=0;try{const q=localStorage['trance.if']||'zen';if(IFS[q.slice(0,2)]||IFS[q.slice(0,3)]){S.cur=IFS[q.slice(0,2)]?q.slice(0,2):q.slice(0,3);S.ct=q.endsWith('B')?'B':'A'}}catch(e){}
 render();requestAnimationFrame(loop)}
TS.start=init;
})();
