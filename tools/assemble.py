#!/usr/bin/env python3
"""Rebuild trance-preview.html and ui/ui.html (the interface the plugin embeds): injects web/suite.css and web/*.js.
Both files are identical; the plugin adds its extras (zoom bar, resize grip, host note bridge) at runtime from ui/shim.js."""
import re,os
root=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
p=os.path.join(root,'trance-preview.html');h=open(p).read()
css=open(os.path.join(root,'web/suite.css')).read()
js=''.join(open(os.path.join(root,'web',f)).read()+'\n' for f in ['core.js','shell.js','ifs1.js','ifs2.js','palace.js','trinity.js','beautiful.js','boot.js'])
h=re.sub(r'<style id="suite-css">.*?</style>',lambda m:'<style id="suite-css">\n'+css+'</style>',h,flags=re.S)
h=re.sub(r'<script id="suite-js">.*?</script>',lambda m:'<script id="suite-js">\n'+js+'</script>',h,flags=re.S)
h=h.replace('<script type="text/plain" id="lazy-js">','<script type="text/plain" id="x">',0)
open(p,'w').write(h)
open(os.path.join(root,'ui/ui.html'),'w').write(h)
print('ok',len(h))
