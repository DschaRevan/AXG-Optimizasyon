import base64,re,sys,pathlib
k=pathlib.Path(__file__).parent; f=k/'font'
U={'latin':'U+0000-00FF,U+0131,U+0152-0153,U+02BB-02BC,U+02C6,U+02DA,U+02DC,U+2000-206F,U+20AC,U+2122,U+2191,U+2193,U+2212','latin-ext':'U+0100-02BA,U+02BD-02C5,U+02C7-02CC,U+1E00-1E9F,U+1EF2-1EFF,U+20A0-20AB,U+2C60-2C7F'}
c=''.join(f"@font-face{{font-family:'{a}';font-weight:{w};src:url(data:font/woff2;base64,{base64.b64encode((f/f'{d}-{s}-wght-normal.woff2').read_bytes()).decode()}) format('woff2');unicode-range:{U[s]}}}\n" for a,d,w in(('Sofia Sans','sofia-sans','1 1000'),('Besley','besley','400 900')) for s in U)
kaynak=(k/'index.src.html').read_text('utf-8').replace('/*FONTLAR*/',c).replace('/*PUAN*/',(k/'puan.js').read_text('utf-8')).replace('/*EMIR*/',(k/'emir.js').read_text('utf-8'))
for dosya,ad,host,l in (('index.html','AXG Optimizasyon','false','kucuk'),('index-host.html','AXG Host','true','kucuk-host')):
    logo=(k.parent/f'logo/axg-{l}.svg').read_text('utf-8').replace('<svg ','<svg aria-hidden="true" ',1)
    M=lambda f:(k.parent/f'logo/{f}.svg').read_text('utf-8').replace('<svg ','<svg aria-hidden="true" ',1)
    h=kaynak.replace('<!--LOGO-->',logo).replace('<!--MUHUR-->',M('axg-muhur-host' if host=='true' else 'axg-muhur')).replace('/*AD*/',ad).replace('/*SURUM*/',re.search(r'SURUM L"([^"]+)"',(k.parent/'src/main.cpp').read_text('utf-8'))[1]).replace('/*HOST*/false',host); (k/dosya).write_text(h,'utf-8'); print(dosya,len(h))
