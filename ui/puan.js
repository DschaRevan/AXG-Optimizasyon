// Puan kuralları: ölçülen değerden harf ve kişi sayısına göre host notu.
// Bu dosyada ekran kodu yoktur; test/puan.test.js Node ile sınar.
const HARFLER = ['S', 'A', 'B', 'C', 'D'];
const ANLAM = { S: 'Çok iyi', A: '5x hazır', B: 'İdare eder', C: 'Zorlanır', D: 'Düzeltilmeli' };
const enKotu = h => h.some(x => !x) ? null : h.reduce((a, b) => HARFLER.indexOf(a) > HARFLER.indexOf(b) ? a : b);
const altinda = (v, s) => HARFLER[[...s.map(x => v < x), true].indexOf(true)];      // küçük iyi: v < sınır
const enCok = (v, s) => HARFLER[[...s.map(x => v <= x + 1e-9), true].indexOf(true)]; // küçük iyi: v <= sınır
const enAz = (v, s) => HARFLER[[...s.map(x => v >= x), true].indexOf(true)];        // büyük iyi
const sayi = (v, b = 0) => v.toLocaleString('tr-TR', { minimumFractionDigits: b, maximumFractionDigits: b });
const yuz = v => '%' + sayi(v, v > 0.04 && v < 10 ? 1 : 0);
const varMi = v => typeof v === 'number' && isFinite(v) && v >= 0;

function netSatirlar(n) {
  if (!n) return [];
  const dolu = [n.doluIndirme, n.doluYukleme].filter(varMi), artis = dolu.length ? Math.max(0, Math.max(...dolu) - n.dis.ortalama) : null;
  const S = (ad, v, yaz, harf, sinir, ne) => ({ ad, deger: varMi(v) ? yaz(v) : 'ölçülemedi', harf: varMi(v) ? harf(v) : null, sinir, ne });
  return [
    S('Paket kaybı', n.dis.kayip, v => '%' + sayi(v, 1), v => enCok(v, [0, .1, .5, 1]), ['%0', '%0,1', '%0,5', '%1', 'üstü'], 'kayip'),
    S('Ping dalgalanması', n.dis.dalga, v => sayi(v, 1) + ' ms', v => altinda(v, [5, 10, 20, 30]), ['<5', '<10', '<20', '<30', '30+'], 'dalga'),
    S('Modeme ping, en kötü %1', n.modemVar ? n.modem.p99 : null, v => sayi(v, 1) + ' ms', v => altinda(v, [3, 5, 15, 50]), ['<3', '<5', '<15', '<50', '50+'], 'modem'),
    S('Hat doluyken ping artışı', artis, v => '+' + sayi(v) + ' ms', v => altinda(v, [5, 30, 60, 200]), ['<5', '<30', '<60', '<200', '200+'], 'dolu'),
    S('İndirme', n.indirme, v => sayi(v, v < 10 ? 1 : 0) + ' Mbps', v => enAz(v, [25, 10, 5, 3]), ['25+', '10+', '5+', '3+', '<3'], 'indirme'),
    S('Yükleme', n.yukleme, v => sayi(v, v < 10 ? 1 : 0) + ' Mbps', v => enAz(v, [5, 2, 1, .5]), ['5+', '2+', '1+', '0,5+', '<0,5'], 'yukleme')
  ];
}
// Modem ping'e cevap vermeyebilir; o satır tek başına genel puanı düşürmez ya da engellemez.
const netHarf = n => n ? enKotu(netSatirlar(n).filter(s => s.ne !== 'modem' || s.harf).map(s => s.harf)) : null;

const KAYIT_MB = 8;
function hostluk(n, kisi) {
  if (!n || !varMi(n.yukleme) || !n.yukleme) return null;
  const sn = kisi * KAYIT_MB * 8 / n.yukleme; let harf = altinda(sn, [30, 60, 120, 240]);
  const wifi = n.wifi && HARFLER.indexOf(harf) < 2; if (wifi) harf = 'B';
  return { sn, harf, wifi };
}

// ---- Genel güvenilirlik: bu bilgisayar ve hat kaç kişilik lobiyi taşır? (AXG Host) ----
// Puan 0-100. S 85+, A 70+, B 55+, C 40+. İşlemci 100 = Ryzen 5 5600 (GOZ değerleri tahmin, gerçek 5600 ölçümüyle düzeltilecek).
const GOZ = { is: 310, ns: 95 }, KISILER = [5, 10, 15, 20, 25, 30, 35, 40];
const kirp = v => Math.max(0, Math.min(100, v)), puanHarf = p => p === null ? null : enAz(Math.round(p), [85, 70, 55, 40]);
const islemciGucu = p => p && p.is > 0 && p.ns > 0 ? 100 * Math.sqrt(p.is / GOZ.is * GOZ.ns / p.ns) : null;
function guvenilirlik(p, n, s) {
  const guc = islemciGucu(p), gb = s ? Math.round(s.ramGB) : 0, ram = gb >= 24 ? 100 : gb >= 15 ? 85 : gb >= 11 ? 60 : gb >= 7 ? 40 : 15;
  const hdd = !!s && (s.diskler || []).some(x => x.ssd === 0), duz = n ? enKotu(netSatirlar(n).filter(x => ['kayip', 'dalga', 'modem', 'dolu'].includes(x.ne) && (x.ne !== 'modem' || x.harf)).map(x => x.harf)) : null;
  const hat = duz ? { S: 100, A: 80, B: 62, C: 47, D: 20 }[duz] : null, yuk = n && varMi(n.yukleme) && n.yukleme > 0 ? n.yukleme : 0;
  const satir = KISILER.map(kisi => {
    const cpu = guc === null ? null : kirp(75 * guc / (60 + kisi)), pc = cpu === null || !s ? null : kirp(Math.min(cpu, ram) - (s.pilde ? 20 : 0) - (hdd ? 10 : 0));   // 40 kişide 100 güç = 75 puan (tahmin)
    const sn = yuk ? kisi * KAYIT_MB * 8 / yuk : null, yp = sn === null ? null : kirp(85 - 15 * Math.log2(sn / 30));                                                    // 30 sn 85, 60 sn 70, 120 sn 55, 240 sn 40
    const net = yp === null || hat === null ? null : Math.min(yp, hat, n.wifi ? 69 : 100), genel = pc === null || net === null ? null : Math.min((pc + net) / 2, Math.min(pc, net) + 15);
    return { kisi, pc, net, genel, sn, cpu, yp };
  });
  const son = e => satir.filter(x => x.genel !== null && Math.round(x.genel) >= e).reduce((a, x) => Math.max(a, x.kisi), 0), rahat = son(70), idare = son(55), tam = satir[0].genel !== null;
  const bak = satir.find(x => x.kisi > rahat) || satir[satir.length - 1], sinir = !tam ? '' : bak.pc < bak.net ? (s.pilde ? 'pil' : ram < bak.cpu ? 'ram' : 'islemci') : hat <= bak.yp && (!n.wifi || hat < 69) ? 'hat' : n.wifi && bak.yp > 69 ? 'wifi' : 'yukleme';
  return { satir, guc, ram, gb, duz, yuk, rahat, idare, sinir, tam };
}

const ortanca = a => { const s = [...a].sort((x, y) => x - y), o = s.length >> 1; return s.length % 2 ? s[o] : (s[o - 1] + s[o]) / 2; };
const donem = o => o.bas.slice(0, 7);
const kurOf = o => ({ msaa: '', vsync: '', hafif: '', ...(o.kur || { msaa: o.msaa ?? '' }), mod: o.mod || '' });
const kurAnahtar = o => { const k = kurOf(o); return [k.msaa, k.vsync, k.hafif, k.mod].join('|'); };
const modAdi = m => m ? m.split('+').map(x => ({ guc: 'güç planı', oncelik: 'öncelik', onedrive: 'OneDrive kapalı' }[x] || x)).join(' + ') : '';
const kurAdi = o => { const k = kurOf(o), v = []; v.push(k.msaa === '' ? 'ayar okunamadı' : +k.msaa > 1 ? k.msaa + 'x yumuşatma' : 'yumuşatma yok'); if (k.vsync === 'no') v.push('eşitleme kapalı'); if (k.hafif === 'yes') v.push('hafif harita'); if (k.mod) v.push(modAdi(k.mod)); return v.join(', '); };
// Aynı ayda ve aynı ayarlarla başlayan son üç tur birlikte değerlendirilir.
function hizOzet(oyunlar, ref) {
  const g = (oyunlar || []).filter(o => o.tekli); if (!g.length) return null;
  const son = g[g.length - 1], ayni = g.filter(o => donem(o) === donem(son) && kurAnahtar(o) === kurAnahtar(son)).slice(-3), h = ayni.map(o => o.hiz), hiz = ortanca(h);
  const oynama = h.length > 1 ? (Math.max(...h) - Math.min(...h)) / hiz * 100 : 0, kararsiz = oynama > 5, r = ref > 0 ? Math.round(hiz / ref * 100) : null;
  return { hiz, tur: h.length, oynama, kararsiz, r, harf: r === null || kararsiz ? null : enAz(r, [110, 100, 90, 75]), kaldirir: hiz >= 55 ? 4 : hiz >= 31 ? 3 : hiz >= 23 ? 2 : 1, donem: donem(son), son };
}
const hizSiniri = h => Math.abs(h / 50 - 1) < .04 ? 4 : Math.abs(h / 27.8 - 1) < .04 ? 3 : 0;
// Aynı dönemde farklı ayarlarla yapılan turlar yan yana. İlk ölçülen ayar kıyasın tabanıdır.
function kurulumlar(oyunlar) {
  const g = (oyunlar || []).filter(o => o.tekli); if (!g.length) return []; const d = donem(g[g.length - 1]), m = new Map();
  g.filter(o => donem(o) === d).forEach(o => { const k = kurAnahtar(o); if (!m.has(k)) m.set(k, { ad: kurAdi(o), kur: kurOf(o), h: [] }); m.get(k).h.push(o.hiz); });
  const v = [...m.values()].map(x => ({ ad: x.ad, kur: x.kur, tur: x.h.length, hiz: ortanca(x.h.slice(-3)) })); v.forEach(x => x.fark = (x.hiz / v[0].hiz - 1) * 100); return v;
}
// Yalnız kenar yumuşatması farklı olan turlardan grafik bedeli.
function grafikBedeli(oyunlar) {
  const v = kurulumlar(oyunlar); if (v.length < 2) return null; const g = (oyunlar || []).filter(o => o.tekli), s = kurOf(g[g.length - 1]);
  const k = v.filter(x => x.kur.msaa !== '' && x.kur.vsync === s.vsync && x.kur.hafif === s.hafif && x.kur.mod === s.mod).sort((a, b) => a.kur.msaa - b.kur.msaa); if (k.length < 2) return null;
  const az = k[0], cok = k[k.length - 1]; return { az: +az.kur.msaa, cok: +cok.kur.msaa, kazanc: (az.hiz / cok.hiz - 1) * 100 };
}

// durum: 0 iyi, 1 dikkat, 2 sorun, null ölçülmedi
function gostergeler(s, oyunlar) {
  if (!s) return []; const o = (oyunlar || [])[(oyunlar || []).length - 1], G = [];
  const ekle = (ad, deger, durum, sinir, cozum, git) => G.push({ ad, deger, durum, sinir, cozum, git }), kur = kurOf(s);
  const top = (s.bellekListe || [])[0], bos = o ? o.enAzMB : null;
  ekle('Testte en düşük boş RAM', o && varMi(bos) ? sayi(bos / 1024, 1) + ' GB' : 'hız testinde ölçülür', o && varMi(bos) ? (bos < 1024 ? 2 : bos < 2048 ? 1 : 0) : null, ['2 GB+', '1–2 GB', '<1 GB'],
    `Oyundan önce çok bellek kullanan programları kapat${top ? ` (şu an en çok ${top.ad}, ${sayi(top.mb / 1024, 1)} GB)` : ''}.`, 'ac|gorev');
  ekle('İşlemci saati, testin sonu / başı', o && varMi(o.saatOran) ? '%' + sayi(o.saatOran) : 'hız testinde ölçülür', o && varMi(o.saatOran) ? (o.saatOran < 85 ? 2 : o.saatOran < 95 ? 1 : 0) : null, ['%95+', '%85–95', '<%85'],
    s.dizustu ? 'İşlemci ısındıkça yavaşlıyor. Laptopun altını yükselt, performans modunu aç, tozunu temizlet.' : 'İşlemci yük altında yavaşlıyor. Soğutucuyu, fanları ve tozu kontrol et.');
  ekle('Güç', (s.pilde ? 'pilde, ' : s.dizustu ? 'prizde, ' : '') + (s.gucAd || 'bilinmiyor'), s.pilde || s.gucTur === 'tasarruf' ? 2 : s.gucTur === 'dengeli' ? 1 : 0, ['prizde, tam performans', 'dengeli plan', 'pilde ya da tasarruf'],
    s.pilde ? 'Şarj aletini tak. Laptop pilde işlemciyi yavaşlatır.' : s.gucTur === 'tasarruf' ? 'Oyun modu, HOI4 açıkken yüksek performans planına geçer.' : 'Fark edip etmediğini Düzelt bölümündeki kıyas gösterir. Oyun modu planı yalnız HOI4 açıkken değiştirir.', s.pilde ? '' : 'duzelt');
  const ac = o && varMi(o.arkaCpu) ? o.arkaCpu : s.arkaCpu, l = (o && o.cpuListe && o.cpuListe.length ? o.cpuListe : s.cpuListe) || [];
  ekle('Arka plan işlemci yükü', '%' + sayi(ac, 1), ac > 15 ? 2 : ac > 5 ? 1 : 0, ['<%5', '%5–15', '>%15'], l.length ? `Oyundan önce kapat: ${l.slice(0, 3).map(x => x.ad).join(', ')}. Tanımadığın programı kapatma.` : 'Oyundan önce açık programları kapat.', 'ac|gorev');
  const b = grafikBedeli(oyunlar), m = +kur.msaa;
  ekle('Kenar yumuşatma', kur.msaa === '' ? 'ayar dosyası yok' : (m > 1 ? m + 'x' : 'kapalı') + (s.cozunurluk ? `, ${s.cozunurluk}` : '') + (b && m > b.az ? `; hıza bedeli %${sayi(Math.max(0, b.kazanc))}` : ''), kur.msaa === '' ? null : b && m <= b.az ? 0 : b ? (b.kazanc > 10 ? 2 : b.kazanc > 3 ? 1 : 0) : m >= 4 ? 1 : 0, ['bedeli <%3', '4x ve üstü ya da %3–10', 'bedeli >%10'],
    b ? `${b.az > 1 ? b.az + 'x seç' : 'Kapat'}: ölçümde ${b.cok}x'e göre %${sayi(b.kazanc)} hızlıydı.` : `Düzelt bölümünden ${m}x yerine 2x seç, aynı kayıtla hızı yeniden ölç. Program farkı kendisi hesaplar.`, 'duzelt');
  const r = s.moduller || [], cal = Math.min(...r.map(x => x.calisan || 1e9)), nom = Math.max(0, ...r.map(x => x.nominal)), tur = (r[0] || {}).tur || '';
  const dusuk = r.length && cal < 1e9 && (cal < nom - 50 || (!s.dizustu && ((tur === 'DDR4' && cal <= 2400) || (tur === 'DDR5' && cal <= 4800))));
  ekle('RAM hızı ve modül sayısı', r.length ? `${r.length} modül, ${tur} ${cal < 1e9 ? cal + ' MT/s' : 'hız okunamadı'}` : 'okunamadı', r.length ? (dusuk ? 2 : r.length === 1 ? 1 : 0) : null, ['2 modül, tam hız', 'tek modül', 'hızının altında'],
    dusuk ? 'RAM düşük hızda çalışıyor olabilir. BIOS\'ta XMP ya da EXPO açık mı bak. Açtıktan sonra çökme ya da OOS başlarsa kapat.' : 'Tek modül, belleğin bant genişliğini yarıya indirir. Aynısından ikinci bir modül takmak işlemciye bağlı oyunlarda fark eder.');
  const dk = s.diskler || [], hdd = dk.find(x => x.ssd === 0), dar = dk.reduce((a, x) => !a || x.bosGB < a.bosGB ? x : a, null);
  ekle('Disk', dk.length ? dk.map(x => `${x.ne} ${x.harf} ${x.ssd === 1 ? 'SSD' : x.ssd === 0 ? 'HDD' : 'disk'}, ${sayi(x.bosGB)} GB boş`).join('; ') : 'okunamadı', dk.length ? (hdd || dar.bosGB < 5 ? 2 : dar.bosGB < 20 ? 1 : 0) : null, ['SSD, 20 GB+ boş', '20 GB\'tan az boş', 'HDD ya da <5 GB'],
    hdd ? `${hdd.ne} klasörü mekanik diskte. SSD'ye taşımak yükleme ve otomatik kayıt beklemesini kısaltır.` : `${dar ? dar.harf + ' diskinde' : 'Diskte'} yer aç; Windows'un belleği diske taşırken yere ihtiyacı var.`, hdd ? '' : 'ac|depolama');
  return G;
}

function netSebepler(n) {
  if (!n) return []; const o = [], h = Object.fromEntries(netSatirlar(n).map(s => [s.ne, s.harf])), kotu = x => x && HARFLER.indexOf(x) >= 2, d = x => HARFLER.indexOf(x) >= 3 ? 2 : 1;
  const mesgul = Math.max(n.arkaIn || 0, 0) > 2 || Math.max(n.arkaOut || 0, 0) > 1;
  if (mesgul) o.push({ ad: 'Hattı kullanan başka bir program var', durum: 1, cozum: `Test başlamadan ${sayi(Math.max(n.arkaIn, 0), 1)} Mbps indirme, ${sayi(Math.max(n.arkaOut, 0), 1)} Mbps yükleme vardı. Steam, OneDrive ve tarayıcıyı durdurup yeniden ölç.` });
  if (n.modemVar && kotu(h.modem)) o.push({ ad: n.wifi ? 'Wi-Fi dalgalı' : 'Modeme giden yol dalgalı', durum: d(h.modem), cozum: n.wifi ? 'Kablo tak. Olmuyorsa 5 GHz ağa geç ya da modeme yaklaş.' : 'Kabloyu ve modemdeki girişi değiştirip yeniden ölç.' });
  if (kotu(h.dolu)) o.push({ ad: 'Hat dolunca ping yükseliyor', durum: d(h.dolu), cozum: 'Oyun sırasında evde büyük indirme ve yükleme yapılmasın. Modeminde QoS varsa hattın %85–90\'ına sınırla.' });
  const disKotu = kotu(h.kayip) || kotu(h.dalga); if (disKotu && !(n.modemVar && kotu(h.modem))) o.push({ ad: n.modemVar ? 'Sorun modemin dışında' : 'Bağlantı dalgalı', durum: d(enKotu([h.kayip, h.dalga])), cozum: 'Akşam ve sabah yeniden ölç. Sürüyorsa sonucu operatörüne göster.' + (n.vpn ? ' VPN\'i kapatıp bir kez daha ölç, hangisi iyiyse onu kullan.' : '') });
  return o;
}

// ---- Sonuç kodu: AXG1.<veri>.<sağlama>. Oyuncunun kendi beyanıdır, imzalı değildir. ----
const b64 = t => btoa(String.fromCharCode(...new TextEncoder().encode(t))).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
const b64coz = t => new TextDecoder('utf-8', { fatal: true }).decode(Uint8Array.from(atob(t.replace(/-/g, '+').replace(/_/g, '/')), c => c.charCodeAt(0)));
const ozetKod = t => { let h = 2166136261; for (const c of t) { h ^= c.charCodeAt(0); h = Math.imul(h, 16777619) >>> 0; } return (h & 0xffff).toString(16).padStart(4, '0'); };
const temizAd = a => String(a || '').replace(/[\u0000-\u001f\u007f<>]/g, '').trim().slice(0, 24);
const y1 = v => varMi(v) ? Math.round(v * 10) / 10 : -1;
function kodYap(ad, o, n, s, gun) {
  const net = n ? [Math.round(n.dis.kayip * 100) / 100, y1(n.dis.dalga), n.modemVar ? y1(n.modem.p99) : -1, y1(Math.max(0, Math.max(n.doluIndirme, n.doluYukleme) - n.dis.ortalama)), y1(n.indirme), y1(n.yukleme), n.wifi ? 1 : 0] : 0;
  const b = b64(JSON.stringify([temizAd(ad), gun, o ? y1(o.hiz) : -1, o ? o.donem : '', o && o.kararsiz ? 1 : 0, net, s ? Math.round(s.ramGB) : -1, s && s.surum ? s.surum + ' ' + s.saglama : ''])); return `AXG1.${b}.${ozetKod(b)}`;
}
function kodOku(metin) {
  const iyi = [], bul = String(metin).match(/AXG1\.[A-Za-z0-9_-]+(?:\.[0-9a-f]{0,4})?/g) || []; let bozuk = 0; const S = (v, a, u) => typeof v === 'number' && isFinite(v) ? Math.min(u, Math.max(a, v)) : -1;
  for (const k of bul) {
    try {
      const [, b, h] = k.split('.'); if (ozetKod(b) !== h) throw 0; const [ad, gun, hiz, dn, kar, net, ram, sur] = JSON.parse(b64coz(b));
      const x = { ad: temizAd(ad) || 'adsız', gun: /^\d{4}-\d\d-\d\d$/.test(gun) ? gun : '', hiz: S(hiz, -1, 5000), donem: /^\d{4}\.\d\d$/.test(dn) ? dn : '', kararsiz: kar === 1, ram: S(ram, -1, 4096), surum: String(sur || '').replace(/[^0-9A-Za-z. ]/g, '').slice(0, 24), net: null };
      if (Array.isArray(net) && net.length === 7) { const q = net.map(v => S(v, -1, 1e5)); x.net = { wifi: q[6] === 1, modemVar: q[2] >= 0, modem: { p99: q[2] }, dis: { kayip: q[0], dalga: q[1], ortalama: 0 }, doluIndirme: q[3], doluYukleme: q[3], indirme: q[4], yukleme: q[5] }; }
      iyi.push(x);
    } catch { bozuk++; }
  }
  return { iyi, bozuk };
}

// Host'un lobi tablosu. hostAd seçili değilse en uygun aday host sayılır.
function lobi(liste, hostAd, kisi) {
  const v = liste.map(x => ({ ...x, netH: netHarf(x.net), host: hostluk(x.net, kisi) }));
  const aday = v.filter(x => x.host && x.netH && x.hiz > 0).sort((a, b) => (a.net.wifi - b.net.wifi) || HARFLER.indexOf(a.host.harf) - HARFLER.indexOf(b.host.harf) || HARFLER.indexOf(a.netH) - HARFLER.indexOf(b.netH) || b.hiz - a.hiz)[0] || null;
  const h = v.find(x => x.ad === hostAd) || aday; if (!h) return { v, aday, host: null, geride: [], dort: [], farkli: [], surum: [], eksik: v.filter(x => x.hiz <= 0) };
  v.forEach(x => { x.ayni = x.hiz > 0 && h.hiz > 0 && x.donem === h.donem; x.r = x.ayni ? Math.round(x.hiz / h.hiz * 100) : null; x.hizH = x.r === null ? null : enAz(x.r, [110, 100, 90, 75]); });
  const d = v.filter(x => x !== h);
  return { v, aday, host: h, geride: d.filter(x => x.r !== null && x.r < 90).sort((a, b) => a.r - b.r), yavas: d.filter(x => x.r !== null && x.r >= 90 && x.r < 100), dort: v.filter(x => x.hiz > 0 && x.hiz < 55), farkli: d.filter(x => x.hiz > 0 && !x.ayni), eksik: v.filter(x => x.hiz <= 0), surum: d.filter(x => x.surum && h.surum && x.surum !== h.surum) };
}

// RP öncesi kontrol. durum: 0 hazır, 1 dikkat, 2 düzelt
function rpDurum(r) {
  const o = [], e = (ad, durum, metin) => o.push({ ad, durum, metin });
  e('Güç', r.pilde ? 2 : 0, r.pilde ? 'Pilde çalışıyor, şarj aletini tak.' : 'Prizde.');
  e('Bağlantı', r.wifi ? 1 : 0, r.wifi ? 'Wi-Fi. Kablo takabiliyorsan tak.' : 'Kablo.');
  if (r.modemVar) e('Modeme giden yol', r.modemKayip > 1 || r.modemP99 > 50 ? 2 : r.modemP99 > 15 ? 1 : 0, r.modemKayip > 1 ? `Paket kaybı %${sayi(r.modemKayip, 1)}.` : `En kötü ping ${sayi(r.modemP99, 1)} ms.`);
  e('İnternet', r.disPing < 0 || r.disKayip > 2 ? 2 : r.disKayip > 0 || r.disDalga > 20 ? 1 : 0, r.disPing < 0 ? 'Cevap yok.' : `Ping ${sayi(r.disPing)} ms, kayıp ${yuz(r.disKayip)}.`);
  const d = r.outMbps > 1 || r.inMbps > 5; e('Hattı kullanan başka program', d ? 1 : 0, r.inMbps < 0 ? 'Ölçülemedi.' : d ? `Şu an ${sayi(r.inMbps, 1)} Mbps indirme, ${sayi(r.outMbps, 1)} Mbps yükleme var. Durdur.` : 'Yok.');
  e('Boş RAM', r.bosMB < 1500 ? 2 : r.bosMB < 4000 && r.hoi4Dk < 0 ? 1 : 0, `${sayi(r.bosMB / 1024, 1)} GB${r.bosMB < 4000 && r.hoi4Dk < 0 ? '. HOI4 açılmadan önce program kapat.' : '.'}`);
  const l = (r.cpuListe || []).slice(0, 2).map(x => x.ad).join(', '); e('Arka plan işlemcisi', r.arkaCpu > 15 ? 2 : r.arkaCpu > 5 ? 1 : 0, `${yuz(r.arkaCpu)}${r.arkaCpu > 5 && l ? `, en çok ${l}` : ''}.`);
  e('HOI4', r.hoi4Dk > 180 ? 1 : 0, r.hoi4Dk < 0 ? 'Kapalı.' : r.hoi4Dk > 180 ? `${sayi(r.hoi4Dk / 60, 1)} saattir açık. RP'den önce yeniden başlat.` : `${sayi(r.hoi4Dk)} dakikadır açık.`);
  return o;
}

const IZ_AD = { wifi: 'Modeme giden bağlantı bozuldu', disari: 'Modemin dışında bağlantı bozuldu', ram: 'Boş RAM azaldı', arka: 'Başka program işlemciyi kullandı', isi: 'İşlemci yavaşladı', oyun: 'Oyun tarihi durdu' };
const izAyrinti = o => ({ wifi: () => o.tepe >= 0 ? `en yüksek ${sayi(o.tepe)} ms` : 'cevap gelmedi', disari: () => o.tepe >= 0 ? `en yüksek ${sayi(o.tepe)} ms` : 'cevap gelmedi', ram: () => `en az ${sayi(o.tepe)} MB`, arka: () => `${o.kim ? o.kim + ', ' : ''}%${sayi(o.tepe)}`, isi: () => `başa göre %${sayi(o.tepe)}`, oyun: () => 'elle duraklatma da sayılır' }[o.tur] || (() => ''))();
// Oyunun durduğu anlarda bu bilgisayarda da bir sorun var mıydı?
function izOzet(iz) {
  const d = iz.olaylar.filter(x => x.tur === 'oyun'), b = iz.olaylar.filter(x => x.tur !== 'oyun'), c = d.filter(x => b.some(y => y.bas <= x.bas + x.sure && y.bas + y.sure >= x.bas - 5));
  if (!iz.olaylar.length) return 'Kayda değer bir olay yok.'; if (!d.length) return `Oyun hiç durmadı. Bilgisayarında ${b.length} olay var.`;
  return `Oyun ${d.length} kez 10 saniyeden uzun durdu. ` + (c.length ? `${c.length} tanesinde aynı anda senin tarafında da sorun vardı.` : 'Hiçbirinde senin tarafında sorun görünmüyor.');
}
const kiyasIyi = r => r.kazanc >= 3 && r.kazanc > r.belirsizlik;
if (typeof module !== 'undefined') module.exports = { guvenilirlik, islemciGucu, puanHarf, netSatirlar, netHarf, hostluk, hizOzet, hizSiniri, grafikBedeli, kurulumlar, kurAdi, gostergeler, netSebepler, enKotu, ANLAM, kodYap, kodOku, lobi, rpDurum, izOzet, izAyrinti, kiyasIyi };
