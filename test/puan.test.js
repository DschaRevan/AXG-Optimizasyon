const a = require('assert'), P = require('../ui/puan.js');
const n = (x = {}) => ({ wifi: false, vpn: false, arkaIn: 0, arkaOut: 0, modemVar: true, modem: { p99: 1 }, dis: { kayip: 0, dalga: 1, ortalama: 20 }, indirme: 100, yukleme: 20, doluIndirme: 22, doluYukleme: 23, ...x });
a.equal(P.netHarf(n()), 'S'); a.equal(P.netHarf(null), null);
const harf = (x, i) => P.netSatirlar(n(x))[i].harf;
for (const [v, h] of [[0, 'S'], [.1, 'A'], [.2, 'B'], [.5, 'B'], [1, 'C'], [1.1, 'D']]) a.equal(harf({ dis: { kayip: v, dalga: 1, ortalama: 20 } }, 0), h);
for (const [v, h] of [[24, 'S'], [49, 'A'], [50, 'B'], [80, 'C'], [220, 'D'], [10, 'S']]) a.equal(harf({ doluYukleme: v, doluIndirme: 5 }, 3), h, v);
for (const [v, h] of [[25, 'S'], [10, 'A'], [5, 'B'], [3, 'C'], [2.9, 'D']]) a.equal(harf({ indirme: v }, 4), h);
a.equal(harf({ indirme: -1 }, 4), null); a.equal(P.netHarf(n({ indirme: -1 })), null, 'ölçülemeyen iyi sayılmaz');
a.equal(P.netHarf(n({ modemVar: false })), 'S'); a.equal(P.netHarf(n({ dis: { kayip: 2, dalga: 1, ortalama: 20 } })), 'D');
// belgedeki 20 kişilik rehost tablosu
for (const [y, sn, h] of [[50, 26, 'S'], [30, 43, 'A'], [18, 71, 'B'], [10, 128, 'C'], [5, 256, 'D']]) { const k = P.hostluk(n({ yukleme: y }), 20); a.equal(Math.round(k.sn), sn); a.equal(k.harf, h); }
a.equal(P.hostluk(n({ yukleme: 50, wifi: true }), 20).harf, 'B'); a.equal(P.hostluk(n({ yukleme: 5, wifi: true }), 20).harf, 'D');
const o = (hiz, x = {}) => ({ hiz, tekli: true, bas: '1936.02.01', kur: { msaa: '8', vsync: 'yes', hafif: 'no' }, mod: '', enAzMB: 5000, saatOran: 99, arkaCpu: 2, cpuListe: [], ...x });
a.equal(P.hizOzet([], 60), null); a.equal(P.hizOzet([o(60)], 60).harf, 'A'); a.equal(P.hizOzet([o(60)], 0).harf, null);
for (const [h, b] of [[66, 'S'], [59, 'B'], [45, 'C'], [44, 'D']]) a.equal(P.hizOzet([o(h)], 60).harf, b);
a.equal(P.hizOzet([o(60), o(70)], 60).kararsiz, true); a.equal(P.hizOzet([o(60), o(70)], 60).harf, null);
a.equal(P.hizOzet([o(99, { tekli: false })], 60), null); a.equal(P.hizOzet([o(90, { bas: '1942.01.03' }), o(60)], 60).hiz, 60);
a.deepEqual([60, 40, 25, 10].map(h => P.hizOzet([o(h)], 0).kaldirir), [4, 3, 2, 1]); a.equal(P.hizSiniri(50.5), 4); a.equal(P.hizSiniri(60), 0);
const g = P.grafikBedeli([o(60), o(66, { kur: { msaa: '2', vsync: 'yes', hafif: 'no' } })]); a.equal(Math.round(g.kazanc), 10); a.equal(P.grafikBedeli([o(60)]), null);
const s = { ramGB: 32, moduller: [{ mb: 16384, tur: 'DDR4', nominal: 3200, calisan: 3200 }, { mb: 16384, tur: 'DDR4', nominal: 3200, calisan: 3200 }], dizustu: false, pilde: false, gucTur: 'dengeli', gucAd: 'Dengeli', diskler: [{ ne: 'HOI4', harf: 'D:', ssd: 1, bosGB: 200 }], kur: { msaa: '8', vsync: 'yes', hafif: 'no' }, cozunurluk: '2560x1440', arkaCpu: 1, cpuListe: [], bellekListe: [] };
const d = (x, oy = []) => Object.fromEntries(P.gostergeler({ ...s, ...x }, oy).map(q => [q.ad.split(' ')[0] + q.ad.split(' ')[1], q.durum]));
a.equal(d({})['RAMhızı'], 0); a.equal(d({ moduller: [{ ...s.moduller[0], calisan: 2400 }] })['RAMhızı'], 2); a.equal(d({ moduller: [s.moduller[0]] })['RAMhızı'], 1); a.equal(d({ moduller: [] })['RAMhızı'], null);
a.equal(d({})['Testteen'], null); a.equal(d({}, [o(60, { enAzMB: 500 })])['Testteen'], 2); a.equal(d({})['Kenaryumuşatma'], 1); a.equal(P.gostergeler(null).length, 0); a.equal(P.gostergeler({ ...s, diskler: [], kur: { msaa: '' } }, []).length, 7);
a.equal(P.netSebepler(n()).length, 0); a.equal(P.netSebepler(n({ modem: { p99: 80 }, wifi: true, dis: { kayip: 2, dalga: 40, ortalama: 20 } }))[0].ad, 'Wi-Fi dalgalı');
a.equal(P.netSebepler(n({ modem: { p99: 80 }, wifi: true, dis: { kayip: 2, dalga: 40, ortalama: 20 } })).length, 1, 'Wi-Fi varken operatör suçlanmaz');

// v0.1 kayıtları (msaa alanı) okunabilmeli
a.equal(P.hizOzet([{ hiz: 60, tekli: true, bas: '1936.02.01', msaa: '8' }], 60).harf, 'A');
{ const k = P.kurulumlar([o(60), o(62), o(66, { mod: 'guc+oncelik' }), o(30, { bas: '1942.01.01' }), o(70, { kur: { msaa: '2', vsync: 'no', hafif: 'yes' } })]); a.equal(k.length, 3); a.equal(k[0].hiz, 61); a.equal(Math.round(k[1].fark), 8); a.ok(/güç planı \+ öncelik/.test(k[1].ad)); a.equal(k[2].ad, '2x yumuşatma, eşitleme kapalı, hafif harita'); }
a.equal(P.grafikBedeli([o(60), o(70, { kur: { msaa: '2', vsync: 'no', hafif: 'no' } })]), null, 'iki ayar birden değişince bedel msaa\'ya yazılmaz');
// kod gidip gelmeli
const sis = { ramGB: 31.9, surum: '1.20.2', saglama: '3e7a' }, oz = h => P.hizOzet([o(h)], 0), kod = (ad, h, y, x = {}, s2 = sis) => P.kodYap(ad, h ? oz(h) : null, n({ yukleme: y, ...x }), s2, '2026-12-25');
{ const k = kod('Şükrü "Ağa" 🙂', 58.4, 19), r = P.kodOku(`selam ${k} , bu da benim`); a.equal(r.bozuk, 0); a.equal(r.iyi.length, 1); const x = r.iyi[0]; a.equal(x.ad, 'Şükrü "Ağa" 🙂'); a.equal(x.hiz, 58.4); a.equal(x.surum, '1.20.2 3e7a'); a.equal(x.net.yukleme, 19); a.equal(P.netHarf(x.net), 'S'); a.ok(k.length < 260, 'uzunluk ' + k.length);
  a.equal(P.kodOku(k.slice(0, -9)).bozuk, 1); a.equal(P.kodOku(k.replace(/\.(.)/, (m, c) => '.' + (c === 'W' ? 'X' : 'W'))).bozuk, 1); a.equal(P.kodOku('').iyi.length, 0); a.equal(P.kodOku(k + '\n' + k).iyi.length, 2); }
{ const v = Buffer.from(JSON.stringify(['<img src=x onerror=1>', 'x', 1e99, '<b>', 0, 'net', {}, '<script>'])).toString('base64url'); let h = 2166136261; for (const c of v) { h ^= c.charCodeAt(0); h = Math.imul(h, 16777619) >>> 0; } const r = P.kodOku(`AXG1.${v}.${(h & 0xffff).toString(16).padStart(4, '0')}`).iyi[0]; a.ok(!/[<>]/.test(JSON.stringify(r))); a.equal(r.hiz, 5000); a.equal(r.net, null); }
{ const L = [kod('Host', 60, 50), kod('Hızlı', 70, 5), kod('Yavaş', 50, 10, { wifi: true }), kod('Sınırda', 57, 10), kod('Eski', 60, 10, {}, { ...sis, saglama: 'aaaa' }), kod('Ölçmemiş', 0, 10)].flatMap(k => P.kodOku(k).iyi), l = P.lobi(L, '', 20);
  a.equal(l.aday.ad, 'Host'); a.equal(l.host.ad, 'Host'); a.deepEqual(l.geride.map(x => x.ad), ['Yavaş']); a.deepEqual(l.yavas.map(x => x.ad), ['Sınırda']); a.deepEqual(l.dort.map(x => x.ad), ['Yavaş']); a.deepEqual(l.surum.map(x => x.ad), ['Eski']); a.deepEqual(l.eksik.map(x => x.ad), ['Ölçmemiş']); a.equal(P.lobi(L, 'Hızlı', 20).geride.length, 4); a.equal(P.lobi([], '', 20).host, null); }
const rp = { pilde: false, wifi: false, modemVar: true, modemKayip: 0, modemP99: 2, disKayip: 0, disPing: 20, disDalga: 2, bosMB: 9000, arkaCpu: 2, cpuListe: [], inMbps: .1, outMbps: .1, hoi4Dk: 12 }; a.ok(P.rpDurum(rp).every(x => x.durum === 0)); a.equal(P.rpDurum({ ...rp, pilde: true })[0].durum, 2); a.equal(P.rpDurum({ ...rp, disPing: -1, disKayip: 100 }).find(x => x.ad === 'İnternet').durum, 2); a.equal(P.rpDurum({ ...rp, hoi4Dk: 300 }).pop().durum, 1);
a.equal(P.izOzet({ olaylar: [] }), 'Kayda değer bir olay yok.'); a.ok(/2 kez.*1 tanesinde/.test(P.izOzet({ olaylar: [{ tur: 'oyun', bas: 100, sure: 20 }, { tur: 'oyun', bas: 400, sure: 20 }, { tur: 'wifi', bas: 95, sure: 6 }] })));
a.equal(P.kiyasIyi({ kazanc: 8, belirsizlik: 2 }), true); a.equal(P.kiyasIyi({ kazanc: 2.5, belirsizlik: .1 }), false); a.equal(P.kiyasIyi({ kazanc: 4, belirsizlik: 5 }), false);
{ const p = { is: 310, ns: 95 }, n = (y, x = {}) => ({ wifi: false, modemVar: true, modem: { p99: 1 }, dis: { kayip: 0, dalga: 3, ortalama: 20 }, doluIndirme: 24, doluYukleme: 24, indirme: 100, yukleme: y, ...x }), s = { ramGB: 31.9, pilde: false, diskler: [] };
  const g = P.guvenilirlik(p, n(19), s); a.equal(g.satir.length, 8); a.ok(g.satir.every((x, i) => !i || x.genel <= g.satir[i - 1].genel), 'kişi arttıkça not yükselmez'); a.equal(g.sinir, 'yukleme'); a.ok(g.rahat >= 20 && g.idare >= g.rahat);
  a.ok(g.satir.every(x => x.genel <= (x.pc + x.net) / 2 + 1e-9)); const k = P.guvenilirlik(p, n(1), s); a.ok(k.satir[7].genel < 40, 'çok kötü internet kurtarılmaz'); a.equal(P.guvenilirlik(p, null, s).tam, false); a.equal(P.guvenilirlik(null, n(19), s).tam, false);
  a.equal(P.guvenilirlik({ is: 100, ns: 200 }, n(500), s).sinir, 'islemci'); a.equal(P.guvenilirlik(p, n(500), { ...s, ramGB: 7.9 }).sinir, 'ram'); a.equal(P.guvenilirlik(p, n(500, { wifi: true }), s).sinir, 'wifi'); a.equal(P.guvenilirlik(p, n(500, { dis: { kayip: 3, dalga: 3, ortalama: 20 } }), s).sinir, 'hat'); }
console.log('puan testleri geçti');
