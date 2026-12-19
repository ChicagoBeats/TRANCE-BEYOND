// Structural tests for the Trinity bank (not audio tests).
const fs=require('fs');const src=fs.readFileSync(__dirname+'/../web/trinity.js','utf8');
global.FXL=['Chorus','Delay','Reverb','EQ','Phaser'];global.FXS={EQ:[['low','Low',-15,15,.1,0],['mid','Mid',-15,15,.1,0],['midf','f',200,5000,1,1000],['high','High',-15,15,.1,0]],Chorus:[['rate','Rate',0,1,.01,.3]]};
const T=new Function('window','module',src+';return globalThis.TRI')(undefined,undefined);
let bad=0,E=(m)=>{bad++;if(bad<8)console.log('FAIL',m)};
console.log('authored',T.B.length,'depts',T.DEPTS.length,'per-dept variants',T.SIZE,'TOTAL',T.TOTAL.toLocaleString(),'modifiers',T.M.length);
// 1) authored presets (seeds 0..24 of each dept) == JSON params exactly
for(let d=0;d<20;d++)for(let k=0;k<25;k++){const P=T.toP(d,k);const base=d*25+k;if(P.tri.variant!==0||P.tri.mods.length)E('authored has mods '+d+'/'+k);
 if(JSON.stringify(T.params(base,[]))!==JSON.stringify(T.B[base][6]))E('authored params changed '+d+'/'+k)}
// 2) validity over stratified sample of variants
const fin=v=>Number.isFinite(v);let n=0,names=new Set(),dup=0,close=0,tot=0,approx={};
const nd=T.dist;
for(let d=0;d<20;d++)for(let i=0;i<3000;i++){const k=i<25?i:Math.floor((i*2654435761+d*40503)%T.SIZE);const P=T.toP(d,k);n++;
 const chk=[P.cut,P.res,P.a,P.d,P.s,P.r,P.fe,P.ld,P.lfo,P.rev,P.del,P.fb];if(chk.some(v=>!fin(v)))E('NaN '+d+'/'+k);
 if(P.cut<0||P.cut>1||P.res<0||P.res>1||P.a<0||P.a>1||P.r<0||P.r>1||P.s<0||P.s>1)E('range '+d+'/'+k);
 if(P.o.some(o=>!fin(o.cents)||!fin(o.l)||o.l<0||o.l>1))E('osc '+d+'/'+k);
 if(!['sine','sawtooth','square','triangle'].includes(P.o[0].t))E('wave');
 if(!P.o.some(o=>o.l>.05))E('silent osc '+d+'/'+k);
 const nm=P.name;if(names.has(d+nm))dup++;names.add(d+nm);P.tri.approx.forEach(a=>approx[a]=(approx[a]||0)+1);
 const L=T.loc(d,k);if(L.mods.length){tot++;const base=d*25+(k%25);if(nd(T.params(base,L.mods),T.B[base][6])<.075)close++}}
console.log('variants sampled',n,'| invalid:',bad,'| duplicate names in sample:',dup);
console.log('variants within 0.075 normalized distance of their own base (Trinity metric):',close,'/',tot,'=',(100*close/tot).toFixed(1)+'%');
console.log('approximation flags:',approx);
// 2b) effective distinctness: greedy packing at the Trinity threshold (0.075), per base, at growing sample sizes
for(const base of [9*25+3,2*25+5,8*25+1]){const out=[];for(const N2 of [500,3000]){const keep=[];for(let i=0;i<N2;i++){const L=T.loc(Math.floor(base/25),base%25+25*(1+i*397));const v=T.params(base,L.mods);if(keep.every(u=>nd(u,v)>=.075))keep.push(v)}out.push(N2+' sampled -> '+keep.length+' mutually distinct')}
 console.log('base',T.B[base][1],'|',out.join(' | '))}
// 3) stability: same id -> same sound
const a=JSON.stringify(T.toP(9,123456)),b=JSON.stringify(T.toP(9,123456));console.log('deterministic:',a===b,'| sample:',T.toP(9,123456).name,'| id',T.toP(9,123456).tri.id);
process.exit(bad?1:0);
