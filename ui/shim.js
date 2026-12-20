(function(){
if(window.__trShim)return;window.__trShim=1;
/* running inside the plugin: all sound comes from the C++ engine, the page is only an interface */
window.__TRANCE_HOST=1;
const post=o=>{try{window.chrome.webview.postMessage(JSON.stringify(o))}catch(e){}};
/* page audio is never started: contexts stay suspended so the page never grabs an audio device */
const AC=window.AudioContext||window.webkitAudioContext;
if(AC){class Silent extends AC{constructor(...a){super(...a);try{super.suspend()}catch(e){}}
 get destination(){if(!this._d)this._d=this.createGain();return this._d}
 resume(){return Promise.resolve()}}
 window.AudioContext=Silent;window.webkitAudioContext=Silent}
/* interface keys / arp / sequencer -> plugin engine (core.js calls these for every note) */
window.__hostNote=n=>post({t:'on',n:n|0});window.__hostOff=n=>post({t:'off',n:n|0});

/* ---- parameter bridge: interface controls -> engine parameters ---- */
let base=null;
function snap(){const PR=window.TS&&window.TS.PR;if(!PR)return null;const c={};for(const id in PR){const p=PR[id];if(p&&p.w){let v=p.get();if(typeof v=='boolean')v=v?1:0;v=+v;if(isFinite(v))c[id]=v}}return c}
setInterval(()=>{
 const c=snap();if(!c)return;
 if(!base){post({t:'full',vals:c});base=c;return}
 for(const id in c)if(c[id]!==base[id])post({t:'p',id,v:c[id]});
 base=c},100);

/* ---- window zoom bar (top) + resize grip (bottom right) ---- */
const MINZ=30,MAXZ=200;
let zbar,zr,zv;
function setUi(z){const p=Math.round(z*100);if(zr)zr.value=p;if(zv)zv.textContent=p+'%'}
window.__zoomUI=setUi;                       /* C++ calls this whenever the window size changes */
function build(){
 if(!document.body||document.getElementById('trzb'))return;
 const st=document.createElement('style');
 st.textContent='html,body{overflow:hidden!important;background:#07061a}'+
 '#suite{top:22px!important;height:auto!important;bottom:0!important}'+
 '#plc-btn{bottom:24px!important;right:14px!important}'+
 '#trzb{position:fixed;top:0;left:0;right:0;height:22px;z-index:100000;display:flex;align-items:center;justify-content:center;gap:8px;background:linear-gradient(#171040,#0d0a28);border-bottom:1px solid #4b32a8;font:600 11px system-ui,Segoe UI,sans-serif;color:#c9b8ff;user-select:none}'+
 '#trzb b{letter-spacing:.18em;color:#9d86ff;font-weight:700}'+
 '#trzb button{all:unset;cursor:pointer;width:18px;height:16px;text-align:center;line-height:16px;border:1px solid #6b4fe0;border-radius:4px;background:#241a5c;color:#e8deff}'+
 '#trzb button:hover{background:#3b2a8f}'+
 '#trzb input{width:220px;height:14px;margin:0;accent-color:#9d6bff}'+
 '#trzv{width:38px;text-align:right;color:#fff}'+
 '#trgrip{position:fixed;right:0;bottom:0;width:20px;height:20px;z-index:100001;cursor:nwse-resize;touch-action:none;'+
 'background:linear-gradient(135deg,transparent 0 45%,#9d86ff 45% 52%,transparent 52% 63%,#9d86ff 63% 70%,transparent 70% 81%,#9d86ff 81% 88%,transparent 88%)}';
 document.head.appendChild(st);
 zbar=document.createElement('div');zbar.id='trzb';
 zbar.innerHTML='<b>ZOOM</b><button id="trzm" title="Smaller">\u2212</button><input id="trzr" type="range" min="'+MINZ+'" max="'+MAXZ+'" step="1" value="60"><button id="trzp" title="Larger">+</button><span id="trzv">60%</span><button id="trz0" title="Back to start size" style="width:auto;padding:0 6px">Reset</button>';
 document.body.appendChild(zbar);
 zr=document.getElementById('trzr');zv=document.getElementById('trzv');
 let pend=0;const send=()=>{pend=0;post({t:'zoom',z:(+zr.value)/100})};
 const go=v=>{zr.value=Math.max(MINZ,Math.min(MAXZ,v));zv.textContent=zr.value+'%';if(!pend){pend=1;requestAnimationFrame(send)}};
 zr.addEventListener('input',()=>go(+zr.value));
 document.getElementById('trzm').onclick=()=>go(+zr.value-10);
 document.getElementById('trzp').onclick=()=>go(+zr.value+10);
 document.getElementById('trz0').onclick=()=>post({t:'zoomReset'});
 const g=document.createElement('div');g.id='trgrip';g.title='Drag to resize';document.body.appendChild(g);
 g.addEventListener('pointerdown',e=>{e.preventDefault();try{g.setPointerCapture(e.pointerId)}catch(x){}post({t:'rsStart'})});
 const end=()=>post({t:'rsEnd'});g.addEventListener('pointerup',end);g.addEventListener('pointercancel',end);
 /* the raw engine page is not useful inside the plugin */
 const hide=()=>document.querySelectorAll('button').forEach(b=>{if(/^\s*Engine view\s*$/.test(b.textContent))b.style.display='none'});
 hide();setTimeout(hide,400);setTimeout(hide,1500);
 post({t:'ready'});
}
if(document.readyState==='loading')document.addEventListener('DOMContentLoaded',build);else build();
})();
