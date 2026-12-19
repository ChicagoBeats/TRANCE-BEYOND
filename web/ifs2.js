/* Interfaces 04 Tranquility and 05 Traveler. */
(()=>{
'use strict';
const TS=window.TS,{S,PR,gv,sv,mk,K,F,B,SL,T,PN,WH,KB,el,D,ACT,say,FMT}=TS,$=id=>D.getElementById(id);
mk('sigtype',{type:'e',opts:['LP','HP','BP','Notch'],min:0,max:3,step:1,get:()=>P.fp.SigFilter.type,set:v=>{P.fp.SigFilter.type=v}});
mk('mtune',{type:'e',opts:['440 Hz','432 Hz','442 Hz','415 Hz'],min:0,max:3,step:1,get:()=>{const c=gv('tune'),l=[0,-31.77,7.85,-99.6];let b=0;l.forEach((x,i)=>{if(Math.abs(x-c)<Math.abs(l[b]-c))b=i});return b},set:v=>sv('tune',[0,-31.77,7.85,-99.6][v])});
ACT.qsave=()=>{try{const u=JSON.parse(localStorage['trance.presets']||'{}');u[P.name]=JSON.parse(JSON.stringify(P));localStorage['trance.presets']=JSON.stringify(u);say('Saved preset '+P.name)}catch(e){say('Could not save (storage unavailable)')}};
const pwr=id=>()=>{const p=PR[id];if(p.keep==null){p.keep=gv(id);sv(id,p.min)}else{sv(id,p.keep);p.keep=null}};TS.pwr=pwr;
const led=(s,x,y,id)=>{const b=B(s,x,y,16,16,'',()=>{const p=PR[id];if(p.keep==null){p.keep=gv(id);sv(id,0)}else{sv(id,p.keep);p.keep=null}},{c:'ic'});b.style.padding='0';b.style.background='#222';TS.reg(id,()=>{const on=gv(id)>.01;b.style.background=on?'#ff3b3b':'#222';b.style.boxShadow=on?'0 0 8px #f33':'none'});b.title='Mute / unmute';b.setAttribute('aria-label','Mute '+id)};
const hdr=(s,t,sub)=>{TS.title(s,836,14,'TRANCE',sub,70);const a=s.querySelectorAll('.title'),b=s.querySelectorAll('.subt');a[a.length-1].style.fontSize='52px';b[b.length-1].style.fontSize='12px'};
const FXL2=['Phaser','Flanger','Chorus','Ring','Crush','Distortion','Tremolo','AutoPan','Wah','Comb','EQ','MBComp','SigFilter','TapeEcho','Parallax Well','Airglow','Texture Loom','S1GNAL B1OME','Delay','Reverb'];
const fxGrid=(s,x,y,dx,dy)=>FXL2.forEach((k,i)=>{const px=x+(i%5)*dx,py=y+Math.floor(i/5)*dy;B(s,px,py-20,dx*.75,26,(TS.FN[k]||k),'on:'+k,{c:'sq'});K(s,px,py+36,38,'','mix:'+k)});
/* ===== 04 TRANQUILITY ===== */
TS.regIf('tq','TRANQUILITY','neon',s=>{const tab=S.tab.tq||'MOTION',Q=S.tq||(S.tq={env:0,lfo:0,rnd:0,col:0});
 hdr(s,'TRANCE','T R A N Q U I L I T Y');PN(s,30,18,417,72);TS.pname(s,238,54,390,56,{star:1,fs:22});
 [['QUALITY',1224,'quality',116],['VOICES',1318,'poly',92],['MASTER TUNE',1420,'mtune',112],['VIEW',1594,'zoom',84]].forEach(([l,x,id,w])=>{T(s,x,26,l,'xs');SL(s,x,52,w,id,{})});T(s,1515,22,'VOLUME','xs');K(s,1515,56,44,'','vol');TS.CV(s,1646,20,10,80,TS.dMeter());
 ['PLAY','BUILD','MOTION','SEQUENCE','FX','LIBRARY'].forEach((t,i)=>{const b=B(s,[540,657,777,898,1014,1131][i],105,112,30,t,()=>{S.tab.tq=t;TS.render()},{c:'sq'});b.classList.toggle('on',t==tab)});
 B(s,1594,86,80,22,'INFO','@about',{c:'sq'});
 B(s,185,885,56,40,'&#8734;','hold',{c:'ic sq'}).title='Hold: latch notes';PN(s,22,830,205,100);T(s,125,842,'TRANCE KEYBOARD','xs');TS.wheels(s,60,112,868,56);
 KB(s,232,838,1405,88,36,36,false);
 if(tab=='MOTION'){
  T(s,35,136,'MOD SOURCES','xs l');B(s,1593,137,90,22,Q.col?'EXPAND':'COLLAPSE',()=>{Q.col=!Q.col;TS.render()},{c:'sq'});
  if(!Q.col){[['Envelope 1',92,()=>{Q.env=0}],['Envelope 2',222,()=>{Q.env=1}],['Envelope 3',352,()=>{Q.env=2}],['Envelope 4',482,()=>{Q.env=3}],['LFO 1',592,()=>{Q.lfo=0}],['LFO 2',704,()=>{Q.lfo=1}],['LFO 3',816,()=>{Q.lfo=2}],['LFO 4',928,()=>{Q.lfo=3}],['Random 1',1050,()=>{Q.rnd=0}],['Random 2',1162,()=>{Q.rnd=1}],['Random 3',1274,()=>{Q.rnd=2}]].forEach(([t,x,f])=>B(s,x,165,104,30,t,()=>{f();TS.render()},{c:'sq chip'}));
   B(s,1400,165,90,30,'MATRIX',()=>TS.modal('MOD MATRIX','<p>The modulation matrix is planned. Right now the live modulation is: LFO 1 (rate, depth, shape, target), the macro field (PLAY tab) and the mod wheel. Other sources are prototype controls.</p>'),{c:'sq'});
   B(s,1501,165,90,30,'MACROS',()=>{S.tab.tq='PLAY';TS.render()},{c:'sq'});B(s,1597,165,60,30,'MPE',()=>say('MPE is planned; standard MIDI works'),{c:'sq'})}
  const eid=n=>['a','d','s','r'].map(k=>n?'p:tq.env'+n+'.'+k:k);const ids=eid(Q.env);PN(s,22,200,545,290);T(s,35,216,'ENVELOPES','h l');
  ['ENV 1 / AMP','ENV 2','ENV 3','ENV 4'].forEach((t,i)=>{B(s,[90,201,325,448][i],251,[120,100,110,110][i],28,t,()=>{Q.env=i;TS.render()},{c:'sq'}).classList.toggle('on',i==Q.env)});
  ids.forEach(i=>TS.ensure(i,'env',{def:.4}));const ev=TS.CV(s,35,272,520,128,TS.dEnv(ids,'#38e1ff',true));TS.envEdit(ev,ids,520,128);
  ['ATTACK','DECAY','SUSTAIN','RELEASE'].forEach((t,i)=>K(s,[118,242,366,489][i],443,46,t,ids[i]));
  PN(s,578,200,548,290);T(s,592,216,'LFOs','h l');['LFO 1','LFO 2','LFO 3','LFO 4'].forEach((t,i)=>B(s,[643,775,903,1030][i],251,120,28,t,()=>{Q.lfo=i;TS.render()},{c:'sq'}).classList.toggle('on',i==Q.lfo));
  for(let i=0;i<4;i++){const sid=i?'p:tq.lfo'+i+'.sh':'lshape';if(i)TS.ensure(sid,'shape',{type:'e',opts:['Sine','Triangle','Square','Saw'],min:0,max:3,step:1,def:[0,1,0,2][i]});const c=TS.CV(s,595+i*130,272,120,125,TS.dLfo(sid,null,['#38e1ff','#38e1ff','#38e1ff','#9a8bff'][i]));c.style.cursor='pointer';c.onclick=()=>{Q.lfo=i;TS.render()};if(i==Q.lfo)c.style.borderColor='#fff'}
  const L=Q.lfo,lp=L?['p:tq.lfo'+L+'.rate','p:tq.lfo'+L+'.depth']:['lfo','ld'];K(s,668,443,46,'RATE',lp[0],{p:{def:.3}});K(s,790,443,46,'DEPTH',lp[1],{p:{def:.5}});K(s,913,443,46,'PHASE','p:tq.lfo'+L+'.ph');K(s,1036,443,46,'LEVEL','p:tq.lfo'+L+'.lv',{p:{def:.8}});
  PN(s,1135,200,515,290);T(s,1148,216,'RANDOM','h l');['RND 1','RND 2','RND 3','RND 4'].forEach((t,i)=>B(s,[1203,1330,1456,1580][i],251,110,28,t,()=>{Q.rnd=i;TS.render()},{c:'sq',proto:1}).classList.toggle('on',i==Q.rnd));
  for(let i=0;i<4;i++)TS.CV(s,1150+i*127,272,112,125,(g,w,h)=>{g.strokeStyle='#b45bff';g.lineWidth=2;g.beginPath();g.moveTo(8,h/2);g.lineTo(w-8,h/2);g.stroke()});
  ['RATE','DEPTH','LEVEL','PHASE'].forEach((t,i)=>K(s,[1213,1331,1449,1567][i],443,46,t,'p:tq.rnd'+Q.rnd+'.'+t));
  PN(s,22,505,730,95);B(s,47,527,32,32,'&#9211;',pwr('sub'),{c:'ic'});T(s,84,527,'SUB','h l');T(s,187,527,'SHAPE','xs');SL(s,187,557,110,'p:tq.sub.shape',{opts:['SINE','TRI','SAW','SQR']});
  [['OCT',365],['SEMI',496],['FINE',628]].forEach(([t,x])=>K(s,x,557,36,t,'p:tq.sub.'+t));
  PN(s,760,505,890,95);T(s,851,522,'PHASE','xs');K(s,851,560,34,'','p:tq.uph');T(s,970,522,'MODE','xs');SL(s,970,557,100,'p:tq.mode',{opts:['CLSC','SPEC','FM']});T(s,1090,522,'STACK','xs');SL(s,1090,557,100,'p:tq.stack',{opts:['UNI','OCT','5TH']});
  K(s,1233,557,36,'DETUNE','det');K(s,1367,557,36,'SPREAD','ud');K(s,1488,557,36,'VOICES','uv');K(s,1598,557,36,'U PHASE','p:tq.up');
  PN(s,22,612,690,208);B(s,47,636,32,32,'&#9211;',()=>{},{c:'ic',proto:1});T(s,127,636,'FILTER 1','h');SL(s,245,636,120,'ftype',{});['1','2','3','SUB'].forEach((t,i)=>B(s,[350,406,462,518][i],636,50,26,t,null,{c:'sq'}));
  TS.CV(s,35,662,410,148,TS.dFilt('cut','res','ftype','#38e1ff'));K(s,508,700,56,'CUTOFF','cut');K(s,637,700,56,'RESONANCE','res');K(s,490,785,36,'DRIVE','p:tq.f1d');K(s,575,785,36,'ENV 2 MOD','fe');K(s,665,785,36,'STEREO OFFSET','p:tq.f1s');
  PN(s,722,612,742,208);B(s,747,636,32,32,'&#9211;','on:SigFilter',{c:'ic'});T(s,827,636,'FILTER 2','h');SL(s,950,636,110,'sigtype',{});['1','2','3','SUB'].forEach((t,i)=>B(s,[1075,1131,1187,1243][i],636,50,26,t,null,{c:'sq'}));
  TS.CV(s,735,662,450,148,TS.dFilt('fp:SigFilter:cutoff','fp:SigFilter:res','sigtype','#b45bff',true));K(s,1253,700,56,'CUTOFF','fp:SigFilter:cutoff');K(s,1387,700,56,'RESONANCE','fp:SigFilter:res');K(s,1235,785,36,'DRIVE','fp:SigFilter:drive');K(s,1325,785,36,'ENV 2 MOD','p:tq.f2m');K(s,1420,785,36,'STEREO OFFSET','p:tq.f2s');
  PN(s,1470,612,180,208);T(s,1558,632,'MASTER','h');K(s,1558,705,66,'VOLUME','vol');T(s,1558,762,'LIMITER','xs');TS.CV(s,1500,780,120,10,(g,w,h)=>{g.fillStyle='rgba(255,255,255,.12)';g.fillRect(0,0,w,h);g.fillStyle='#38e1ff';g.fillRect(0,0,w*(.15+(1-gv('lim'))*.0),h)});
 }else if(tab=='PLAY'){T(s,836,150,'PLAY: macro field','h');const x=TS.CV(s,40,180,930,500,TS.dXY(),'xy');TS.xyEdit(x,930,500);
  TS.CV(s,1000,180,640,500,(g,w,h)=>{const MN=['OPEN','CLOSE','DISTANCE','MOTION','FOG','WIDTH','SPACE','MEMORY'];g.font='700 15px system-ui';M.forEach((v,i)=>{const y=20+i*58;g.fillStyle='#e8e0ff';g.fillText('M'+(i+1)+'  '+MN[i]+'  '+Math.round(v*100)+'%',10,y);g.fillStyle='rgba(255,255,255,.12)';g.fillRect(10,y+8,w-30,14);const gr=g.createLinearGradient(0,0,w,0);gr.addColorStop(0,'#b45bff');gr.addColorStop(1,'#38e1ff');g.fillStyle=gr;g.fillRect(10,y+8,(w-30)*v,14)})});
  B(s,160,720,160,34,'WANDER',e=>{wan=!wan;e.target.classList.toggle('on',wan)},{c:'sq'});T(s,520,720,'Drag the orb: eight macros follow it and shape the sound live.','sm')
 }else if(tab=='BUILD'){T(s,836,150,'BUILD: oscillators','h');for(let i=0;i<3;i++){const x=40+i*540;PN(s,x,180,500,330);T(s,x+250,205,'OSCILLATOR '+(i+1)+(i==1?' (sample if loaded)':''),'h');SL(s,x+130,260,170,'o'+i+'t',{});TS.CV(s,x+250,235,230,110,TS.dWave(i,['#46ff9a','#38e1ff','#ff4f9a'][i]));K(s,x+80,420,58,'OCTAVE','o'+i+'oct');K(s,x+210,420,58,'DETUNE','o'+i+'det');K(s,x+340,420,58,'LEVEL','o'+i+'l')}
  PN(s,40,540,1600,150);T(s,836,562,'SUB / UNISON','h');K(s,400,630,56,'SUB','sub');K(s,620,630,56,'VOICES','uv');K(s,840,630,56,'SPREAD','ud');K(s,1060,630,56,'DETUNE','det');
 }else if(tab=='FX'){T(s,836,150,'FX: switch on, set mix; open the engine view for every parameter','h');fxGrid(s,250,240,290,130)}
 else if(tab=='SEQUENCE'){T(s,836,160,'SEQUENCE','h');TS.seqUI(s,200,220,1270,330)}
 else{T(s,836,150,'LIBRARY','h');const h=el('div','hk',s);Object.assign(h.style,{left:'200px',top:'180px',width:'1270px',height:'620px',overflow:'auto'});TS.libUI(h)}});
/* ===== 05 TRAVELER ===== */
TS.regIf('tr','TRAVELER','neon',s=>{
 TS.title(s,836,18,'TRANCE','T R A V E L E R',92);PN(s,35,22,490,75);TS.pname(s,280,60,430,60,{star:1,fs:26});
 TS.topbar(s,{lib:[1190,57,122],store:[1312,57,112],dice:[1406,57,50,46],undo:[1462,57]});K(s,1596,55,52,'','vol');TS.CV(s,1640,20,10,80,TS.dMeter());
 [[38,'OSCILLATOR 1',0,'#46ff9a'],[225,'OSCILLATOR 2',1,'#38e1ff'],[415,'OSCILLATOR 3',2,'#ff4f9a']].forEach(([x,t,i,col])=>{const w=i==2?176:178;PN(s,x,128,w,418);T(s,x+w/2,142,t,'sm');const cx=x+w/2;SL(s,cx,186,w-36,'o'+i+'t',{});K(s,cx,258,66,'FREQ','o'+i+'oct');if(i==2)SL(s,cx,332,w-30,'p:tr.wt',{opts:['EPiano Tines','Glass Pad','Saw Stack','Choir Air']});TS.CV(s,x+10,i==2?352:330,w-20,i==2?80:100,TS.dWave(i,col));K(s,cx-40,i==2?478:466,44,'WAVE','o'+i+'t');K(s,cx+44,i==2?478:466,44,'VOICES','uv')});
 PN(s,600,108,495,44);T(s,636,130,'NEW','sm');B(s,684,130,30,28,'&#9825;','@fav',{c:'ic'});const nm=el('div','tx',s);Object.assign(nm.style,{left:'848px',top:'118px',fontSize:'22px',color:'#38e1ff'});TS.NAMES.push(nm);B(s,1000,130,30,28,'&#9650;','@next',{c:'ic'});B(s,1034,130,30,28,'&#9660;','@prev',{c:'ic'});B(s,1070,130,34,28,'&#128190;','@qsave',{c:'ic'}).title='Save preset';
 PN(s,610,160,475,420);T(s,686,186,'WAVETABLE','sm l').style.transform='translateX(-50%)';const vc=T(s,1013,186,'0 VOICES','sm');TS.DR.push(()=>{vc.textContent=Object.keys(voices).length+' VOICES'});
 const wt=TS.dWT(),sc=TS.dScope();TS.CV(s,628,198,432,200,(g,w,h,t)=>{(S.scope||0)==0?wt(g,w,h,t):sc(g,w,h,t)});
 ['SCOPE','X-Y','SETTINGS'].forEach((t,i)=>{const b=B(s,[700,842,984][i],416,136,26,t,()=>{S.scope=i;TS.render()},{c:'sq'});b.classList.toggle('on',(S.scope||0)==i)});
 T(s,842,452,'PERFORMANCE','h');K(s,692,497,44,'GLIDE','p:tr.glide');K(s,790,497,44,'DETUNE','det');K(s,888,497,44,'BEND+','bup');K(s,987,497,44,'BEND-','bdn');
 [['MONO',695,1],['LEGATO',840,2],['POLY',985,0]].forEach(([t,x,v])=>{const b=B(s,x,552,130,24,t,()=>sv('mono',v),{c:'sq'});TS.reg('mono',()=>b.classList.toggle('on',gv('mono')==v))});
 PN(s,1090,125,100,470);[['OSC 1',183,'o0l'],['OSC 2',251,'o1l'],['OSC 3',320,'o2l'],['SUB',387,'sub'],['NOISE',458,'p:tr.noise'],['DELAY',512,'del'],['DRIVE',564,'fp:Distortion:drive']].forEach(([t,y,id],i)=>{K(s,1123,y,36,'',id);T(s,1123,y+24,t,'xs');if(i<4)led(s,1167,y-6,id)});
 T(s,1222,141,'MIXER','sm');T(s,1378,141,'FILTERS','sm');T(s,1541,141,'AMP','sm');
 PN(s,1195,160,237,265);SL(s,1311,186,200,'ftype',{pre:'',opts:['Low Pass 24','High Pass 24','Band Pass','Notch']});K(s,1312,270,110,'CUTOFF','cut');K(s,1257,372,48,'WIDTH','res');K(s,1368,372,48,'RATE','lfo');
 PN(s,1440,160,205,265);['A','D','S','R'].forEach((t,i)=>F(s,[1468,1516,1565,1612][i],195,180,t,'adsr'[i]));
 PN(s,1195,435,225,160);T(s,1305,453,'FILTER ENV','sm');['A','D','S','R'].forEach((t,i)=>F(s,[1232,1280,1329,1376][i],480,92,t,'p:tr.fe'+t,{p:{def:.4}}));
 PN(s,1428,435,215,160);T(s,1535,453,'VCA ENV','sm');['A','D','S','R'].forEach((t,i)=>F(s,[1462,1510,1558,1605][i],480,92,t,'adsr'[i]));
 PN(s,18,560,197,200);B(s,55,584,30,30,'&#9211;',TS.pwr('sub'),{c:'ic'});T(s,105,584,'SUB','h');K(s,52,670,38,'MIX','sub');K(s,116,670,38,'FREQ','p:tr.sf');K(s,180,670,38,'FEED','p:tr.sfd');
 PN(s,225,560,195,200);B(s,252,584,30,30,'&#9211;',null,{c:'ic',proto:1});T(s,325,584,'FILTER 1','sm');K(s,277,640,44,'Q','res');K(s,365,640,44,'FREQ','cut');SL(s,322,727,150,'ftype',{pre:'Biquad ',opts:['LP','HP','BP','Notch']});
 PN(s,430,560,180,200);B(s,457,584,30,30,'&#9211;','on:SigFilter',{c:'ic'});T(s,530,584,'FILTER 2','sm');K(s,473,640,44,'Q','fp:SigFilter:res');K(s,560,640,44,'FREQ','fp:SigFilter:cutoff');SL(s,520,727,140,'sigtype',{});
 ['1','2','3','SUB','1>2'].forEach((t,i)=>B(s,[800,833,866,910,970][i]-30,598,i==3?50:i==4?56:30,26,t,null,{c:'sq'}));
 const fi=['a','d','s','r'].map(k=>'p:tr.fe'+k.toUpperCase());const ec=TS.CV(s,630,618,440,135,TS.dEnv(fi,'#38e1ff',true));TS.envEdit(ec,fi,440,135);
 PN(s,1095,605,395,160);[['DETUNE',1149,'det'],['SPREAD',1246,'ud'],['VOICES',1341,'uv'],['U PHASE',1434,'p:tr.up']].forEach(([t,x,id])=>{T(s,x,632,t,'sm');K(s,x,690,46,'',id);const r=T(s,x,732,'','xs');TS.reg(id,()=>r.textContent=FMT(PR[id],gv(id)))});
 PN(s,1500,598,150,200);T(s,1562,616,'MASTER','sm');T(s,1562,634,'VOLUME','xs');K(s,1560,705,64,'','vol');const lm=T(s,1562,762,'LIMITER','xs');TS.CV(s,1628,650,12,100,TS.dMeter());
 B(s,45,880,70,50,'&#8734;','hold',{c:'ic sq'}).title='Hold: latch notes';TS.wheels(s,165,235,822,100);KB(s,290,792,1270,132,36,31,false)});
})();
