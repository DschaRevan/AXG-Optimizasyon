from playwright.sync_api import sync_playwright; import pathlib
S={t:pathlib.Path(f'axg-{t}.svg').read_text() for t in('muhur','yalin','kucuk')}
import base64
u=lambda t:'data:image/svg+xml;base64,'+base64.b64encode(S[t].encode()).decode()
h='<body style="margin:0;background:#000;display:flex;flex-wrap:wrap;gap:16px;padding:16px;width:1180px">'+f'<img src="{u("muhur")}" width=560><img src="{u("yalin")}" width=560>'
for bg in('#202020','#f3f3f3'): h+=f'<div style="background:{bg};padding:14px;display:flex;gap:16px;align-items:center;width:560px;box-sizing:border-box">'+''.join(f'<img src="{u("kucuk" if n<=48 else "muhur")}" width={n}>' for n in(16,20,24,32,40,48,64,128))+'</div>'
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome'); g=b.new_page(viewport=dict(width=1212,height=800)); g.set_content(h); g.screenshot(path='/tmp/logo.png',full_page=True)
