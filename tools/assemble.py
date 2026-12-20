#!/usr/bin/env python3
"""Rebuild trance-preview.html: injects web/suite.css and web/*.js (core, shell, ifs1, ifs2, boot) into the page."""
import re,os
root=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
p=os.path.join(root,'trance-preview.html');h=open(p).read()
css=open(os.path.join(root,'web/suite.css')).read()
js=''.join(open(os.path.join(root,'web',f)).read()+'\n' for f in ['core.js','shell.js','ifs1.js','ifs2.js','palace.js','trinity.js','beautiful.js','boot.js'])
h=re.sub(r'<style id="suite-css">.*?</style>','<style id="suite-css">\n'+css.replace('\\','\\\\')+'</style>',h,flags=re.S)
h=re.sub(r'<script id="suite-js">.*?</script>',lambda m:'<script id="suite-js">\n'+js+'</script>',h,flags=re.S)
open(p,'w').write(h)
# the plugin embeds ui/ui.html (see CMakeLists binary data) - keep it identical to the preview
open(os.path.join(root,'ui/ui.html'),'w').write(h);print('ok',len(h))
