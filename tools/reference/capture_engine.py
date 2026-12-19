import base64, subprocess, os, sys, json, numpy as np
from playwright.sync_api import sync_playwright
HOOK="""const oc=AudioContext.prototype.createDynamicsCompressor;AudioContext.prototype.createDynamicsCompressor=function(){const c=oc.call(this);const sp=this.createScriptProcessor(4096,2,2);window.__rec=[];window.__on=false;window.__sr=this.sampleRate;sp.onaudioprocess=e=>{if(window.__on){window.__rec.push([new Float32Array(e.inputBuffer.getChannelData(0)),new Float32Array(e.inputBuffer.getChannelData(1))])}};c.connect(sp);sp.connect(this.destination);return c}"""
REC="""async (a)=>{const [setup,keys,hold,tail]=a;init();if(ctx.state!='running')await ctx.resume();eval(setup);window.__rec.length=0;window.__on=true;keys.forEach(k=>{window.__k('down',k)});await new Promise(r=>setTimeout(r,hold*1000));keys.forEach(k=>window.__k('up',k));await new Promise(r=>setTimeout(r,tail*1000));window.__on=false;
 const R=window.__rec,n=R.length*4096,out=new Float32Array(n*2);R.forEach((b,i)=>{for(let j=0;j<4096;j++){out[(i*4096+j)*2]=b[0][j];out[(i*4096+j)*2+1]=b[1][j]}});
 const u8=new Uint8Array(out.buffer);let s='';for(let i=0;i<u8.length;i+=32768)s+=String.fromCharCode.apply(null,u8.subarray(i,i+32768));return {sr:window.__sr,b64:btoa(s)}}"""
KEYJS="window.__k=(t,k)=>{const c={a:'KeyA',g:'KeyG',d:'KeyD',h:'KeyH'}[k]||'KeyA';for(const tg of [document,window])tg.dispatchEvent(new KeyboardEvent('key'+t,{key:k,code:c,bubbles:true}))}"
def run(jobs,outdir):
    os.makedirs(outdir,exist_ok=True)
    with sync_playwright() as p:
        b=p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required"]); pg=b.new_page(viewport={"width":1400,"height":900}); pg.set_default_timeout(90000)
        pg.add_init_script(HOOK); pg.goto("file:///home/claude/w/trance/trance/trance-preview.html"); pg.wait_for_timeout(1200); pg.mouse.click(300,300); pg.evaluate(KEYJS)
        for name,setup,keys,hold,tail in jobs:
            r=pg.evaluate(REC,[setup,keys,hold,tail]); raw=base64.b64decode(r['b64']); sr=int(r['sr'])
            open(f'/tmp/{name}.raw','wb').write(raw)
            subprocess.run(['ffmpeg','-v','error','-y','-f','f32le','-ar',str(sr),'-ac','2','-i',f'/tmp/{name}.raw','-f','f32le','-ar','44100','-ac','2',f'{outdir}/{name}.f32'],check=True)
            print('captured',name,len(raw)//8/sr,'s @',sr)
        b.close()
if __name__=='__main__':
    SET="document.getElementById('bank').value=4;fillCat(4);gen();P.o[0].t='sawtooth';P.o[1].t='sawtooth';P.o[0].l=.8;P.o[1].l=.6;P.o[2].l=0;P.uv=5;P.ud=14;P.cut=.45;P.res=.1;P.a=.1;P.d=.5;P.s=.8;P.r=.6;P.fe=0;P.lt='cut';P.ld=0;P.sub=0;P.on.Reverb=false;P.on.Delay=false;FXL.forEach(n=>P.on[n]=false);"
    jobs=[('ab_mono',SET+"P.sp=0;P.chord=null;",['a'],2.5,.8),('ab_spread',SET+"P.sp=1;P.chord=null;",['a'],2.5,.8),('ab_spread_chord',SET+"P.sp=1;P.chord=[0,4,7,11];",['a'],2.5,.8)]
    run(jobs,'cap')
