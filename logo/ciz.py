# AXG amblemi: akrit süvarisinin mızrağı ve üç dilli flaması (flamulon). Gravür çizgileri hesapla üretilir.
import math, sys
GUMUS, GOLGE, ALTIN, SIYAH = '#eceff1', '#8f979e', '#c2a162', '#000'
def pol(p, f, ek=''): return f'<path d="M' + 'L'.join(f'{x:.1f},{y:.1f}' for x, y in p) + f'Z" fill="{f}" {ek}/>'

def amblem(kucuk=False, flama=GUMUS):
    B, T = (478, 915), (724, 118); dx, dy = T[0]-B[0], T[1]-B[1]; U = math.hypot(dx, dy); d = (dx/U, dy/U); n = (-d[1], d[0])  # n: sağa
    S = lambda t: (B[0]+dx*t, B[1]+dy*t); o = []
    a, b = (.785, .37) if not kucuk else (.80, .33); P1, P2 = S(a), S(b)
    # bayrak yüzeyi: u direkten geriye, v yukarıdan aşağı
    def nokta(u, v):
        x = P1[0] + (P2[0]-P1[0])*v; y = P1[1] + (P2[1]-P1[1])*v; g = min(1, u/210); g = g*g*(3-2*g)
        return x - u, y + (40 if not kucuk else 22)*g*math.sin(u/100 + .35 - v*.55) + u*.05
    egim = lambda u, v: math.cos(u/100 + .35 - v*.55)          # kıvrımın ışığa dönüklüğü
    alan = 165 if not kucuk else 120
    diller = [(0, .275, 590), (.3625, .6375, 520), (.725, 1, 440)] if not kucuk else [(0, .245, 590), (.3775, .6225, 510), (.755, 1, 430)]
    def dil(v0, v1, L):
        N = 90; ust, alt = [], []; vm = (v0+v1)/2
        for i in range(N+1):
            u = L*i/N; q = max(0, (u-L*.52)/(L*.48)); w = 1 - q**1.7
            ust.append(nokta(u, vm+(v0-vm)*w)); alt.append(nokta(u, vm+(v1-vm)*w))
        return ust + alt[::-1]
    # alan: dillerin arasındaki yırtmaçlar yuvarlak biter
    ust = [nokta(alan*i/30, 0) for i in range(31)]; alt = [nokta(alan*i/30, 1) for i in range(31)]
    kenar = []
    for (x0, x1) in ((diller[0][1], diller[1][0]), (diller[1][1], diller[2][0])):
        for k in range(13): f = k/12; kenar.append(nokta(alan - (46 if not kucuk else 30)*math.sin(math.pi*f), x0+(x1-x0)*f))
    o.append(pol(ust + [nokta(alan, diller[0][1])] + kenar + [nokta(alan, 1)] + alt[::-1], flama))
    for v0, v1, L in diller: o.append(pol(dil(v0, v1, L), flama))
    if not kucuk:
        # gravür: akış yönünde, kıvrım gölgesinde kalınlaşan çizgiler
        for v0, v1, L in diller:
            vm = (v0+v1)/2; M = 8
            for k in range(1, M):
                v = v0 + (v1-v0)*k/M; seg = []; N = 160
                for i in range(N+1):
                    u = 14 + (L-14)*i/N; q = max(0, (u-L*.52)/(L*.48)); w = 1 - q**1.7; vv = vm + (v-vm)*w
                    kal = max(0, .40 - .62*egim(u, v) + .26*(k/M-.5)) * 10.5 * w * min(1, (L-u)/70, .25 + u/110); seg.append((nokta(u, vv), kal))
                parca = []
                for (p, kal) in seg + [((0, 0), 0)]:
                    if kal > .5: parca.append((p, kal))
                    elif len(parca) > 3:
                        m = len(parca); W = [min(t, .9*min(i, m-1-i)+.3) for i, (_, t) in enumerate(parca)]
                        o.append(pol([(p[0], p[1]-t/2) for (p, _), t in zip(parca, W)] + [(p[0], p[1]+t/2) for (p, _), t in zip(parca[::-1], W[::-1])], SIYAH)); parca = []
                    else: parca = []
    # mızrak sapı
    k = 11 if not kucuk else 25
    def ser(t0, t1, g0, g1, f, kay=0): A, C = S(t0), S(t1); o.append(pol([(A[0]-n[0]*g0+n[0]*kay, A[1]-n[1]*g0+n[1]*kay), (C[0]-n[0]*g1+n[0]*kay, C[1]-n[1]*g1+n[1]*kay), (C[0]+n[0]*g1+n[0]*kay, C[1]+n[1]*g1+n[1]*kay), (A[0]+n[0]*g0+n[0]*kay, A[1]+n[1]*g0+n[1]*kay)], f))
    ser(.0, .87, k+9, k+9, SIYAH); ser(.0, .87, k, k, GUMUS)
    if not kucuk: ser(.0, .86, 1.5, 1.5, SIYAH, k*.25)
    # demir uç: uzun yaprak, ortasında sırt; gölgede kalan yarısı gravür taramalı
    t0, t1, gen = (.862, 1.045, 33) if not kucuk else (.80, 1.05, 62)
    def en(f): return gen*math.sin(math.pi*f**.58)**1.15*(1-.12*f) + (k*.75)*(1-f)**5 if 0 < f < 1 else (k*.75 if f <= 0 else 0)
    def uc(yon): return [(S(t0+(t1-t0)*i/60)[0]+n[0]*en(i/60)*yon, S(t0+(t1-t0)*i/60)[1]+n[1]*en(i/60)*yon) for i in range(61)] + [S(t1), S(t0)]
    for y in (-1, 1): o.append(pol(uc(y), SIYAH, f'stroke="{SIYAH}" stroke-width="{16 if not kucuk else 22}" stroke-linejoin="round"'))
    o.append(pol(uc(-1), GUMUS)); o.append(pol(uc(1), GUMUS if not kucuk else '#aab2b9'))
    if not kucuk:
        for q in range(2, 27):
            f0 = q/28; f1 = f0+.10; c0, c1 = S(t0+(t1-t0)*f0), S(t0+(t1-t0)*min(1, f1)); g = en(min(.999, f1))-3
            if g < 4: continue
            p0, p1 = (c0[0]+n[0]*2, c0[1]+n[1]*2), (c1[0]+n[0]*g, c1[1]+n[1]*g); w0, w1 = 3.6, 1.2
            o.append(pol([(p0[0]-d[0]*w0/2, p0[1]-d[1]*w0/2), (p1[0]-d[0]*w1/2, p1[1]-d[1]*w1/2), (p1[0]+d[0]*w1/2, p1[1]+d[1]*w1/2), (p0[0]+d[0]*w0/2, p0[1]+d[1]*w0/2)], SIYAH))
        A, C = S(t0+.004), S(t1-.012); o.append(f'<path d="M{A[0]:.1f},{A[1]:.1f}L{C[0]:.1f},{C[1]:.1f}" stroke="{SIYAH}" stroke-width="2.6"/>')
    if not kucuk:
        for t, g in ((.822, 19), (.850, 22)): ser(t-.004, t+.013, g+2, g+2, SIYAH); ser(t, t+.009, g, g, ALTIN)
        for t in (a+.012, (a+b)/2, b-.012): ser(t-.004, t+.004, 17, 17, SIYAH); ser(t-.0025, t+.0025, 16, 16, ALTIN)
        ser(-.012, .0, 15, 15, ALTIN)
    return ''.join(o)

def svg(tur, host=False):
    F = '#cfae6c' if host else GUMUS   # AXG Host: komutanın altın flaması
    if tur == 'kucuk': ic = f'<circle cx="512" cy="512" r="512" fill="{SIYAH}"/><g transform="translate(512 512) scale(1.10) translate(-474 -462)">{amblem(True, F)}</g>'
    elif tur == 'yalin': ic = f'<g transform="translate(512 512) scale(1.12) translate(-462 -500)">{amblem(False, F)}</g>'
    else: ic = f'<circle cx="512" cy="512" r="508" fill="{SIYAH}"/><circle cx="512" cy="512" r="494" fill="none" stroke="{GUMUS}" stroke-width="13"/><circle cx="512" cy="512" r="474" fill="none" stroke="{ALTIN}" stroke-width="4"/><g transform="translate(512 512) scale(.905) translate(-448 -500)">{amblem(False, F)}</g>'
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1024 1024">{ic}</svg>'
if __name__ == '__main__':
    import pathlib; K = pathlib.Path(__file__).parent
    for t in ('muhur', 'yalin', 'kucuk'):
        for h in (False, True): (K/f'axg-{t}{"-host" if h else ""}.svg').write_text(svg(t, h))
