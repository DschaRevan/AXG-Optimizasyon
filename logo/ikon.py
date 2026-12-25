# SVG -> PNG'ler ve axg.ico (16-48 sade çizim, 64+ gravürlü mühür)
from playwright.sync_api import sync_playwright; import pathlib, base64, struct
K=pathlib.Path(__file__).parent
def png(b,t,n):
    g=b.new_page(viewport=dict(width=n,height=n)); s=(K/f'axg-{t}.svg').read_text(); g.set_content(f'<body style="margin:0;background:transparent">{s.replace("<svg ",f"<svg style=display:block width={n} height={n} ",1)}'); r=g.screenshot(omit_background=True); g.close(); return r
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome'); B=[(16,'kucuk'),(20,'kucuk'),(24,'kucuk'),(32,'kucuk'),(40,'kucuk'),(48,'kucuk'),(64,'kucuk'),(96,'muhur'),(128,'muhur'),(256,'muhur')]
    for e in ('','-host'):
        P=[png(b,t+e,n) for n,t in B]; (K/f'axg-logo{e}-1024.png').write_bytes(png(b,'muhur'+e,1024))
        o=struct.pack('<HHH',0,1,len(B)); y=6+16*len(B)
        for (n,_),d in zip(B,P): o+=struct.pack('<BBBBHHII',n%256,n%256,0,0,1,32,len(d),y); y+=len(d)
        (K.parent/f'src/axg{e}.ico').write_bytes(o+b''.join(P)); [pathlib.Path(f'/tmp/ik{e}{n}.png').write_bytes(d) for (n,_),d in zip(B,P)]
