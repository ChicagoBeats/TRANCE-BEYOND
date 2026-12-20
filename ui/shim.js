(function(){
if(window.__trShim)return;window.__trShim=1;
const post=o=>{try{window.chrome.webview.postMessage(JSON.stringify(o))}catch(e){}};
const AC=window.AudioContext||window.webkitAudioContext;
if(AC){class Silent extends AC{get destination(){if(!this._d)this._d=this.createGain();return this._d}}window.AudioContext=Silent;window.webkitAudioContext=Silent}
window.__hostNote=n=>post({t:'on',n:n|0});window.__hostOff=n=>post({t:'off',n:n|0});
let base=null;
function snap(){const PR=window.TSU&&window.TSU.PR;if(!PR)return null;const c={};for(const id in PR){const p=PR[id];if(p&&p.w){let v=p.get();if(typeof v=='boolean')v=v?1:0;v=+v;if(isFinite(v))c[id]=v}}return c}
setInterval(()=>{
 const c=snap();if(!c)return;
 if(!base){post({t:'full',vals:c});base=c;return}
 for(const id in c)if(c[id]!==base[id])post({t:'p',id,v:c[id]});
 base=c},100);
})();
