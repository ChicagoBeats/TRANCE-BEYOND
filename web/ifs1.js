/* Interfaces 01 Zensphere, 02 Nexus 5, 03 Custom Tone (skins A/B). Coordinates are in the 1672x941 reference space. */
(()=>{
'use strict';
const TS=window.TS,{S,PR,gv,sv,K,F,B,SL,T,PN,WH,KB,el,D,ACT,say}=TS,$=id=>D.getElementById(id);
const title=(s,x,y,t,sub,sy)=>{const e=el('div','title',s);e.style.left=x+'px';e.style.top=y+'px';e.textContent=t;if(sub){const q=el('div','subt',s);q.style.left=x+'px';q.style.top=sy+'px';q.textContent=sub}};
const hid=()=>{let i=D.getElementById('fin2');if(!i){i=D.createElement('input');i.type='file';i.id='fin2';i.accept='audio/*';i.hidden=true;D.body.appendChild(i);i.onchange=()=>{i.files[0]&&TS.loadFile(i.files[0]);i.value=''}}return i};
const sampleBox=(s,x,y,w,h,st)=>{const c=el('canvas','cv',s);c.style.cursor='pointer';c.title='Click to load a sample, or drop a file';const cc=TS.DR;
 const cv=s.lastChild;cv.remove();const cc2=makeCv(s,x,y,w,h,TS.dSmp(st));cc2.title='Click to load a sample, or drop a file here';cc2.style.cursor='pointer';cc2.onclick=()=>hid().click();cc2.ondragover=e=>e.preventDefault();cc2.ondrop=e=>{e.preventDefault();e.stopPropagation();const f=e.dataTransfer.files[0];f&&TS.loadFile(f)};return cc2};
function makeCv(par,x,y,w,h,draw,cls){const c=el('canvas','cv '+(cls||''),par);Object.assign(c.style,{left:x+'px',top:y+'px',width:w+'px',height:h+'px'});c.width=w*2;c.height=h*2;const g=c.getContext('2d');g.scale(2,2);TS.DR.push(t=>{g.clearRect(0,0,w,h);draw(g,w,h,t,c)});return c}
TS.CV=makeCv;TS.title=title;TS.sampleBox=sampleBox;
TS.wheels=(s,x1,x2,y,h)=>{WH(s,x1,y,h,'Pitch','bend');WH(s,x2,y,h,'Mod','modw')};
/* ===== 01 ZENSPHERE (silver) ===== */
TS.regIf('zen','ZENSPHERE','silver',s=>{
 title(s,836,-6,'TRANCE','Z E N S P H E R E',100);
 [[20,55,238,270],[258,55,102,270],[360,55,88,270],[448,55,272,270],[960,80,322,548],[1283,40,367,315],[1285,360,365,268],[20,330,275,290],[297,330,353,290],[20,632,1630,38],[20,676,432,214]].forEach(a=>PN(s,...a));
 /* saturation */
 B(s,83,86,70,30,'On/Off','on:Distortion');T(s,208,75,'Saturation','h');
 K(s,82,187,42,'Wet','mix:Distortion');K(s,82,272,42,'Gain','fp:Distortion:drive');F(s,147,145,160,'Tone','fp:Distortion:tone');F(s,206,145,160,'Shape','fp:Distortion:mode');
 T(s,322,75,'HPF','h');F(s,306,145,165,'Pre','mhp');T(s,400,75,'Lim','h');F(s,395,145,165,'Level','lim');
 F(s,483,145,165,'Freq','fp:EQ:midf');F(s,540,145,165,'Q',null,{p:{def:.5}});F(s,597,145,165,'Gain','fp:EQ:mid');K(s,668,163,44,'5dB','fp:EQ:high');
 /* orb + lcd */
 TS.CV(s,656,128,380,380,TS.dOrb(),'orb');const l=el('div','lcd',s);Object.assign(l.style,{left:'672px',top:'522px',width:'353px',height:'44px',fontSize:'22px'});TS.NAMES.push(l);
 B(s,708,606,66,30,'About','@about');B(s,776,606,66,30,'Load','@lib');B(s,844,606,66,30,'Zoom','@zoom');B(s,913,606,66,30,'Sphere','@sphere');
 B(s,977,606,34,30,'&#8630;','@undo',{c:'ic'}).title='Undo';B(s,1016,606,34,30,'&#8631;','@redo',{c:'ic'}).title='Redo';
 /* reverb + chorus */
 B(s,1017,124,70,30,'On/Off','on:Reverb');T(s,1168,112,'Reverb & Chorus','h');K(s,1053,198,40,'Wet','rev');
 F(s,1111,170,150,'Size','rdecay');F(s,1171,170,150,'Width','fp:Chorus:delay');F(s,1234,170,150,'Damping','fp:Reverb:tone');
 K(s,1127,390,40,'Depth','fp:Chorus:depth');K(s,1210,390,40,'Rate','fp:Chorus:rate');
 F(s,1086,465,150,'Chorus','mix:Chorus');F(s,1158,465,150,'HPF',null);F(s,1227,465,150,'LPF','fp:Reverb:tone');
 B(s,1068,426,56,24,'Ch On','on:Chorus',{c:'sq'});
 /* delay */
 T(s,1607,75,'Delay','h');B(s,1328,86,66,26,'On/Off','on:Delay',{c:'sq'});K(s,1318,200,40,'Synced',null);K(s,1318,282,40,'Feedback','fp:Delay:fb');
 F(s,1365,160,170,'Time','fp:Delay:time');['1/32','1/16','1/8','1/4','1/2','1','2','4','8','16'].forEach((t,i)=>{T(s,1396,150+i*18,t,'xs l')});
 F(s,1444,170,160,'Mix','del');F(s,1502,170,160,'Tone',null);F(s,1557,170,160,'L/R',null);F(s,1612,170,160,'L/R',null);
 /* arpeggiator */
 B(s,1328,385,66,28,'On/Off','arpOn');B(s,1402,385,56,28,'Held','arpHold');B(s,1590,384,104,28,'Mono/Unison',null);
 F(s,1325,440,150,'Oct','arpOct');F(s,1405,440,150,'Gate','arpGate');
 ['1/4','1/8','1/16','1/32'].forEach((t,i)=>{const b=B(s,1470,458+i*30,60,24,t,()=>sv('arpRate',i),{c:'sq'});TS.reg('arpRate',()=>b.classList.toggle('on',gv('arpRate')==i))});
 ['Chrom','Reverse','Ping Pong','Linear','Sin'].forEach((t,i)=>{const b=B(s,1580,452+i*28,100,24,t,()=>sv('arpPat',[0,1,2,3,4][i]),{c:'sq'});TS.reg('arpPat',()=>b.classList.toggle('on',gv('arpPat')==i))});
 /* envelopes */
 T(s,94,358,'Amp ADSR','h');const e1=TS.CV(s,50,378,215,48,TS.dEnv(['a','d','s','r'],'#7a4bff',true));TS.envEdit(e1,['a','d','s','r'],215,48);
 ['A','D','S','R'].forEach((t,i)=>F(s,[73,133,191,250][i],458,140,t,'adsr'[i]));
 T(s,347,358,'VCF ADSR','h');B(s,606,365,70,28,'On/Off',()=>{const p=PR.fe;if(p.keep==null){p.keep=gv('fe');sv('fe',0)}else{sv('fe',p.keep);p.keep=null}},{c:'sq'});
 const e2=TS.CV(s,320,378,215,48,TS.dEnv(['p:vcf.a','p:vcf.d','p:vcf.s','p:vcf.r'],'#38c8ff',true));['p:vcf.a','p:vcf.d','p:vcf.s','p:vcf.r'].forEach(i=>TS.ensure(i,'VCF env',{def:.4}));TS.envEdit(e2,['p:vcf.a','p:vcf.d','p:vcf.s','p:vcf.r'],215,48);
 ['A','D','S','R'].forEach((t,i)=>F(s,[342,395,447,498][i],458,140,t,['p:vcf.a','p:vcf.d','p:vcf.s','p:vcf.r'][i]));
 F(s,555,458,140,'Attack level','fe');F(s,613,458,140,'Freq int','cut');
 /* strip */
 B(s,92,651,120,28,'Sidechain lock',null,{proto:1});B(s,228,651,130,28,'Sidechain curve',null,{proto:1});B(s,461,651,110,28,'Mono legato','mono');B(s,1581,651,120,28,'Velocity curve',null,{proto:1});
 /* performance */
 TS.wheels(s,86,183,730,150);F(s,262,740,140,'Vintage','det');F(s,340,740,140,'Sampler pitch',null);F(s,418,740,140,'Glide time',null);
 KB(s,455,678,1195,208,36,35,false)});
/* ===== 02 NEXUS 5 ===== */
const NXC=[['Bass',1],['Lead',2],['Pad',0],['Pluck',3],['Keys',4],['Arp',9],['Sequence',3],['FX',8],['Synth',10],['User',-1]];
let NXB=null;const nxBanks=()=>NXB||(NXB=[{b:4,t:'ORIGINAL FANTASY',n:CAT},{b:0,t:'ZENSPHERE',n:bcats(0)},{b:1,t:'TRANQUILLITY',n:bcats(1)},{b:3,t:'SPACE',n:bcats(3)}].concat(typeof PALACE!=='undefined'?[{b:5,t:'PALACE',n:PALACE.cats()}]:[]).concat(typeof TRI!=='undefined'?[{b:6,t:'TRINITY (seeds 0-24 = authored originals)',n:TRI.cats()}]:[]).concat(typeof BEAU!=='undefined'?[{b:7,t:'BEAUTIFUL (reference-designed chords)',n:BEAU.cats()}]:[]));
const PADN=['Dream Pad','Ethereal Strings','Future Pad','Glass Heaven','Lush Ambient','Metallic Pad','Mystic Atmosphere','Neo Dream','Space Pad','Trance Pad'];
const W1=['Neon','Glass','Cosmic','Velvet','Chrome','Lunar','Ember','Hyper','Crystal','Night'],W2=['Rush','Bite','Drive','Pulse','Voyage','Edge','Bloom','Signal','Wave','Drop'];
const nxName=(c,i)=>c==2?PADN[i]:W1[(c*3+i)%10]+' '+NXC[c][0]+' '+W2[(i*7+c)%10];
function nxLoad(c,i){if(NXC[c][1]<0)return;let b=$('bank').value;if(b=='2'||b=='4')b='1';$('bank').value=b;fillCat(+b);$('fcat').value=String(NXC[c][1]);$('seed').value=100+c*37+i;gen();P.name=nxName(c,i);$('pname').textContent=P.name;TS.syncNames();S.nx={c,i};}
TS.regIf('nx','NEXUS 5','neon',s=>{
 title(s,836,30,'TRANCE','N E X U S   5',92);const tab=S.tab.nx||'BROWSER';
 TS.pname(s,267,57,420,66,{star:1,fs:26});
 TS.topbar(s,{dice:[1207,57],undo:[1275,57]});SL(s,1447,57,110,'zoom',{});K(s,1565,55,52,'','vol');F(s,1643,20,90,'','vol');
 ['BROWSER','ARPEGGIO','MODULATION','EFFECTS','SEQUENCER','PRESETS'].forEach((t,i)=>{const b=B(s,[502,642,779,916,1048,1181][i],122,[140,130,140,130,130,120][i],32,t,()=>{S.tab.nx=t;TS.render()},{c:'sq'});b.classList.toggle('on',t==tab)});
 /* side modules always visible */
 PN(s,18,135,367,280);T(s,146,161,'Filter Modifier','h l');B(s,125,228,40,36,'','on:SigFilter',{c:'sq'}).title='Filter on';K(s,272,232,60,'env','fe');K(s,143,347,60,'cutoff','cut');K(s,287,347,60,'res','res');
 PN(s,18,435,377,240);T(s,66,458,'Amp Modifier','h l');B(s,107,520,40,36,'',null,{c:'sq',proto:1});K(s,249,520,60,'pan',null);[['atk','a'],['dec','d'],['sus','s'],['rel','r']].forEach(([l,p],i)=>K(s,[92,178,264,350][i],620,48,l,p));
 PN(s,1300,135,348,270);T(s,1415,161,'Master Filter','h l');B(s,1391,228,40,36,'','on:SigFilter',{c:'sq'});K(s,1540,232,66,'cutoff','fp:SigFilter:cutoff');K(s,1403,342,60,'res','fp:SigFilter:res');K(s,1543,342,60,'drive','fp:SigFilter:drive');
 PN(s,1300,420,348,125);T(s,1332,436,'Delay','h l');K(s,1372,488,50,'time','fp:Delay:time');K(s,1471,488,50,'f-back','fp:Delay:fb');K(s,1570,488,50,'mix','del');
 PN(s,1300,555,348,125);T(s,1332,570,'Reverb','h l');K(s,1377,620,50,'pre-dly',null);K(s,1473,620,50,'decay','rdecay');K(s,1570,620,50,'mix','rev');
 PN(s,1440,700,210,200);T(s,1500,722,'Output','h l');K(s,1537,815,100,'','vol');TS.CV(s,1612,730,16,150,TS.dMeter());
 /* centre */
 PN(s,415,160,855,490);
 if(tab=='BROWSER'){
  const cat=el('div','ls',s);Object.assign(cat.style,{left:'430px',top:'225px',width:'275px',height:'365px'});const pl=el('div','ls',s);Object.assign(pl.style,{left:'745px',top:'225px',width:'485px',height:'365px'});
  const hd=(x,w,t)=>{const h=el('div','lcd',s);Object.assign(h.style,{left:x+'px',top:'183px',width:w+'px',height:'34px',fontSize:'18px',fontStyle:'normal',justifyContent:'flex-start',padding:'0 16px',letterSpacing:'0'});h.textContent=t};hd(430,275,'Category');hd(745,285,'Preset');
  const q=el('input','sl',s);q.placeholder='Search...';Object.assign(q.style,{left:'1140px',top:'200px',width:'190px',transform:'translate(-50%,-50%)'});q.setAttribute('aria-label','Search presets');q.onkeydown=e=>e.stopPropagation();
  const st=S.nx||(S.nx={c:2,i:0});const draw=()=>{const sy=cat.scrollTop;cat.innerHTML='';NXC.forEach((c,i)=>{const p=el('p',i==st.c?'s':'',cat);p.innerHTML='&#128193; '+c[0];p.onclick=()=>{q.value='';st.c=i;st.i=0;st.br=null;draw()}});
   nxBanks().forEach(g=>{const h=el('p',0,cat);h.style.cssText='opacity:.7;font-size:13px;letter-spacing:1px;pointer-events:none';h.textContent='\u2014 '+g.t+' ('+g.n.length+') \u2014';g.n.forEach((nm,ci)=>{const p=el('p',st.br&&st.br.b==g.b&&st.br.cat==ci?'s':'',cat);p.innerHTML='&#128193; '+nm;p.onclick=()=>{q.value='';st.br={b:g.b,cat:ci,pg:0};st.c=-1;draw()}})});cat.scrollTop=sy;
   pl.innerHTML='';if(st.br){const{b,cat:ci}=st.br,tot=b==5?PALACE.FAMS[ci].size:b==6?TRI.SIZE:b==7?BEAU.PER:500000,PG=100,pages=Math.ceil(tot/PG),qn=q.value.trim(),nm=k=>b==4?nameOf(ci,k):b==5?PALACE.nameOf(PALACE.FAMS[ci],k):b==6?TRI.nameOf(ci,k):b==7?BEAU.nameOf(ci,k):nxBanks().find(g=>g.b==b).n[ci]+' #'+k;
    if(/^\d+$/.test(qn))st.br.pg=Math.min(pages-1,Math.floor(+qn/PG));const pg=st.br.pg;
    const nav=(t,d)=>{const p=el('p',0,pl);p.style.justifyContent='center';p.innerHTML=t;p.onclick=()=>{st.br.pg=Math.max(0,Math.min(pages-1,pg+d));draw();pl.scrollTop=0}};
    nav('&#9664; Prev 100',-1);const inf=el('p',0,pl);inf.style.cssText='font-size:13px;opacity:.7;pointer-events:none';inf.textContent='Page '+(pg+1)+' / '+pages+' \u00b7 '+tot.toLocaleString()+' presets \u00b7 type a number to jump';
    for(let k=pg*PG;k<Math.min(tot,pg*PG+PG);k++){const n=nm(k);if(qn&&!/^\d+$/.test(qn)&&!n.toLowerCase().includes(qn.toLowerCase()))continue;const p=el('p',st.br.sel==k?'s':'',pl);p.innerHTML='&#128193; '+n;p.onclick=()=>{$('bank').value=b;fillCat(b);$('fcat').value=String(ci);$('seed').value=k;st.br.sel=k;gen()}}
    nav('Next 100 &#9654;',1)}else if(NXC[st.c][1]<0){const u=JSON.parse(localStorage['trance.presets']||'{}');Object.keys(u).forEach(k=>{const p=el('p',0,pl);p.innerHTML='&#128193; '+k.replace(/</g,'&lt;');p.onclick=()=>{P=Object.assign(JSON.parse(JSON.stringify(P)),u[k]);syncUI();fx();TS.paintAll();TS.syncNames();say('Loaded '+k)}});if(!Object.keys(u).length)pl.innerHTML='<p style="opacity:.6">No user presets yet. Save one in PRESETS.</p>'}
   else for(let i=0;i<10;i++){const n=nxName(st.c,i);if(q.value&&!n.toLowerCase().includes(q.value.toLowerCase()))continue;const p=el('p',i==st.i&&P.name==n?'s':'',pl);p.innerHTML='&#128193; '+n;p.onclick=()=>{nxLoad(st.c,i);draw()}}};q.oninput=draw;draw();
  const ft=el('div','lcd',s);Object.assign(ft.style,{left:'430px',top:'596px',width:'800px',height:'40px',fontSize:'18px',fontStyle:'normal',justifyContent:'space-between',padding:'0 16px',letterSpacing:'0'});ft.innerHTML='<span></span><span><span id="nxc">CPU</span> &nbsp; <span id="nxv"></span></span>';TS.NAMES.push(ft.firstChild);
  TS.DR.push(()=>{const a=Object.keys(voices).length;$('nxv')&&($('nxv').textContent='Voices: '+a)});S.afterGen=()=>draw();
 }else if(tab=='ARPEGGIO'){T(s,842,200,'ARPEGGIATOR','h');B(s,560,260,90,36,'ARP ON','arpOn');B(s,680,260,90,36,'HOLD','arpHold');SL(s,860,260,130,'arpRate',{opts:['1/4','1/8','1/16','1/32']});SL(s,1010,260,150,'arpPat',{});K(s,570,390,80,'octaves','arpOct');K(s,720,390,80,'gate','arpGate');K(s,870,390,80,'tempo','bpm');
  T(s,842,540,'Hold keys to arpeggiate. Notes play through the same engine and effects.','sm');
 }else if(tab=='MODULATION'){T(s,842,200,'MODULATION','h');K(s,540,300,76,'LFO rate','lfo');K(s,680,300,76,'LFO depth','ld');SL(s,840,300,120,'lshape',{});SL(s,990,300,120,'lt',{});T(s,990,350,'target','xs');K(s,540,470,76,'filter env','fe');K(s,680,470,76,'resonance','res');
  const x=TS.CV(s,830,400,360,200,TS.dXY(),'xy');TS.xyEdit(x,360,200);T(s,1010,620,'Macro field (drag): moves 8 live macros','xs')
 }else if(tab=='EFFECTS'){T(s,842,200,'EFFECTS: click to switch on, turn to set mix','h');const L=['Phaser','Flanger','Chorus','Ring','Crush','Distortion','Tremolo','AutoPan','Wah','Comb','EQ','MBComp','SigFilter','TapeEcho','Parallax Well','Airglow','Texture Loom','S1GNAL B1OME','Delay','Reverb'];
  L.forEach((k,i)=>{const x=480+(i%5)*160,y=275+Math.floor(i/5)*100;B(s,x,y-20,120,26,(FN[k]||k),'on:'+k,{c:'sq'});K(s,x,y+38,36,'','mix:'+k)})
 }else if(tab=='SEQUENCER'){T(s,842,200,'STEP SEQUENCER','h');TS.seqUI(s,450,240,780,330)}
 else{T(s,842,190,'PRESETS & SAMPLES','h');const h=el('div','hk',s);Object.assign(h.style,{left:'440px',top:'215px',width:'820px',height:'420px',overflow:'auto'});TS.libUI(h)}
 /* bottom row */
 B(s,333,716,92,32,'Add Layer',null,{c:'sq',proto:1});B(s,465,716,110,32,'Remove Layer',null,{c:'sq',proto:1});SL(s,630,716,140,null,{opts:['Layer 1'],l:'Layer'});B(s,885,716,110,32,'Split',null,{c:'sq',proto:1});T(s,1008,716,'Polyphony','sm');SL(s,1100,716,80,'poly',{});T(s,1203,716,'Glide','sm');K(s,1267,716,34,'',null);
 TS.wheels(s,84,181,745,150);KB(s,255,745,1190,165,48,28,false)});
const FN={AutoPan:'Auto-Pan',EQ:'Graphic EQ',MBComp:'Multiband',SigFilter:'Sig Filter',TapeEcho:'Tape Echo',Crush:'Bitcrusher',Ring:'Ring Mod','Parallax Well':'Parallax','Texture Loom':'Tex Loom','S1GNAL B1OME':'S1GNAL'};TS.FN=FN;
/* ===== 03 CUSTOM TONE (skin A + skin B share the layout) ===== */
TS.regIf('ct','CUSTOM TONE','neon',s=>{const B2=S.ct=='B',dy=B2?5:0;
 if(!B2){title(s,255,22,'TRANCE','C U S T O M T O N E',84);s.firstChild&&0;TS.pname(s,808,43,410,56,{fs:24});TS.topbar(s,{lib:[1102,43,120],store:[1240,43,112],dice:[1345,43,50,46],undo:[1450,43]});TS.CV(s,1535,20,115,50,TS.dMeter());}
 else{title(s,237,26,'TRANCE','BY HAZEL BANDZ',84);TS.topbar(s,{store:[548,45,120],lib:[1196,45,130],undo:[1435,45],dice:[1560,45,56,46]});TS.pname(s,868,45,410,56,{fs:26})}
 const y0=B2?100:95,h1=B2?315:290;PN(s,18,y0,449,h1);PN(s,480,y0,717,h1+5);PN(s,1208,y0,447,h1);
 T(s,157,y0+25,'REVERB','h');B(s,70,y0+25,34,34,'&#9211;','on:Reverb',{c:'ic'});K(s,250,y0+135,112,'MIX','rev');K(s,141,y0+215,80,'SIZE','rdecay');K(s,355,y0+215,80,'WIDTH','fp:Reverb:tone');
 T(s,835,y0+25,'MAIN','h');K(s,564,y0+118,66,'GAIN','vol');K(s,564,y0+225,66,'WIDTH','ud');['A','D','S','R'].forEach((t,i)=>F(s,[692,790,888,985][i],y0+60,200,t,'adsr'[i]));K(s,1110,y0+118,66,'TUNE','tune');K(s,1110,y0+225,66,'OCTAVE','oct');
 T(s,1428,y0+25,'CHORUS','h');B(s,1260,y0+25,34,34,'&#9211;','on:Chorus',{c:'ic'});K(s,1420,y0+135,112,'MIX','mix:Chorus');K(s,1318,y0+215,80,'WIDTH','fp:Chorus:depth');K(s,1534,y0+215,80,'RATE','fp:Chorus:rate');
 const y1=B2?425:405,h2=B2?340:345;PN(s,18,y1,225,h2);PN(s,255,y1,230,h2);PN(s,498,y1,680,h2);PN(s,1188,y1,232,h2);PN(s,1437,y1,215,h2);
 T(s,141,y1+22,'PHASER','h');B(s,40,y1+22,30,30,'&#9211;','on:Phaser',{c:'ic'});K(s,128,y1+85,60,'MIX','mix:Phaser');K(s,128,y1+180,60,'FREQ','fp:Phaser:center');K(s,128,y1+272,60,'FEED','fp:Phaser:depth');
 T(s,383,y1+22,'FILTER','h');B(s,280,y1+22,30,30,'&#9211;',()=>{},{c:'ic',proto:1}).title='Filter is always in the signal path';K(s,370,y1+85,60,'Q','res');K(s,370,y1+185,60,'FREQ','cut');SL(s,370,y1+275,185,'ftype',{pre:'Biquad ',opts:['LP','HP','BP','Notch']});T(s,370,y1+316,'TYPE','xs');
 const sx=515,sy=B2?y1+40:y1+62;B(s,560,y1+34,44,34,'&#9654;','@play',{c:'ic'}).title='Play sample (middle C)';B(s,614,y1+34,44,34,'&#9632;','@stop',{c:'ic'}).title='Stop / all notes off';
 if(B2)B(s,685,y1+34,44,34,'&#8635;','@loop',{c:'ic'}).title='Loop sample';else{B(s,668,y1+34,44,34,'&#9679;','@rec',{c:'ic'}).title='Record master output into the sample';B(s,730,y1+34,50,34,'&#8635;','@loop',{c:'ic'}).title='Loop sample';T(s,1105,y1+34,'ONE-SHOT / SAMPLE','sm')}
 B(s,B2?785:845,y1+34,120,34,'SAMPLE ONLY','@solo',{c:'sq'}).title='Mute the other oscillators so only the sample plays';B(s,B2?915:960,y1+34,70,34,'LOAD','@loadsmp',{c:'sq'});if(B2)B(s,1000,y1+34,60,34,'&#9679; REC','@rec',{c:'sq'});
 TS.sampleBox(s,515,y1+68,645,h2-100,B2);
 T(s,1304,y1+22,'LFO MOD','h');B(s,1235,y1+22,32,32,'&#9211;',()=>{},{c:'ic',proto:1});K(s,1304,y1+85,60,'RATE','lfo');K(s,1304,y1+185,60,'DEPTH','ld');SL(s,1304,y1+275,185,'lshape',{});T(s,1304,y1+316,'SHAPE','xs');
 T(s,1560,y1+22,'DELAY','h');B(s,1480,y1+22,32,32,'&#9211;','on:Delay',{c:'ic'});K(s,1547,y1+85,60,'MIX','del');K(s,1547,y1+180,60,'TIME','fp:Delay:time');K(s,1547,y1+272,60,'FEED','fp:Delay:fb');
 B(s,B2?44:65,B2?880:845,B2?56:70,B2?44:56,'&#8734;','hold',{c:'ic sq'}).title='Hold: latch notes';B(s,B2?1655:1608,B2?850:838,B2?36:70,B2?44:52,'&#127929;',()=>{S.KO=S.KO>=2?-2:S.KO+1;window.KO=S.KO;TS.render()},{c:'ic sq'}).title='Shift keyboard octave';
 if(B2){TS.wheels(s,125,205,812,100);KB(s,285,790,1350,132,24,38,true)}else KB(s,130,770,1420,155,36,36,false)});
/* ---- step sequencer UI (shared) ---- */
TS.seqUI=(s,x,y,w,h)=>{const c=el('div','hk',s);Object.assign(c.style,{left:x+'px',top:y+'px',width:w+'px'});const g=el('div','seqg',c);const {SEQ,nname}=TS;
 SEQ.steps.forEach((st,i)=>{const b=el('div','seqc'+(st.on?' on':''),g);b.textContent=nname(st.n);b.tabIndex=0;b.title='Click: on/off. Drag or wheel: pitch';let y0,n0,mv=0;
  b.onpointerdown=e=>{y0=e.clientY;n0=st.n;mv=0;b.setPointerCapture(e.pointerId)};b.onpointermove=e=>{if(y0==null)return;const d=Math.round((y0-e.clientY)/8);if(d){mv=1;st.n=TS.clamp(n0+d,24,96);b.textContent=nname(st.n)}};
  b.onpointerup=()=>{if(!mv){st.on=!st.on;b.classList.toggle('on',st.on)}y0=null};b.onwheel=e=>{e.preventDefault();st.n=TS.clamp(st.n-Math.sign(e.deltaY),24,96);b.textContent=nname(st.n)}});
 const r=el('div','hk',s);r.style.cssText='left:'+x+'px;top:'+(y+130)+'px';const bp=PR.bpm;TS.B(s,x+60,y+160,100,36,'PLAY / STOP','seqRun',{c:'sq'});TS.K(s,x+190,y+165,46,'tempo','bpm');
 TS.B(s,x+290,y+160,90,36,'RANDOM',()=>{SEQ.steps.forEach(t=>{t.on=Math.random()<.6;t.n=48+[0,3,5,7,10,12][(Math.random()*6)|0]});TS.render()},{c:'sq'});TS.B(s,x+390,y+160,80,36,'CLEAR',()=>{SEQ.steps.forEach(t=>t.on=false);TS.render()},{c:'sq'});
 T(s,x+w/2,y+215,'Sixteenth-note steps play through the current sound.','xs')};
})();
