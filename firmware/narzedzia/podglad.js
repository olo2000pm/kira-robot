// SPDX-FileCopyrightText: 2026-2027 olo2000pm
// SPDX-License-Identifier: GPL-3.0-or-later
// Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
// Podglad aplikacji robota bez robota: serwuje strone z aplikacja.h i udaje odpowiedzi API.
const http = require('http'), fs = require('fs'), path = require('path');
const src = fs.readFileSync(path.join(__dirname, '../robot_kira/aplikacja.h'), 'utf8');
const html = src.split('R"HTML(')[1].split(')HTML"')[0];
const st = { stan: 0, spi: false, gl: 60, poz: 1, pam: 0 }; const log = []; const prof = { imie: 'Anna', miasto: 'Poznań' };
let prz = [{ id: 1, t: 1798435800, powt: 0, pom: false, tresc: 'przelew VAT' }, { id: 2, t: 1798300000, powt: 0, pom: true, tresc: 'telefon do hurtowni' }], przId = 3;
http.createServer((q, r) => {
  let b = ''; q.on('data', d => b += d); q.on('end', () => {
    const p = new URLSearchParams(b), t = (c, x, m = 'text/plain; charset=utf-8') => { r.writeHead(c, { 'Content-Type': m }); r.end(x); };
    if (q.method === 'POST') { log.push(q.url + ' ' + b); if (q.headers['x-kira'] !== '1') return t(403, 'Brak uprawnień'); }
    if (q.url === '/') return t(200, html, 'text/html; charset=utf-8');
    if (q.url === '/stan') return t(200, JSON.stringify(st), 'application/json');
    if (q.url === '/log') return t(200, log.join('\n'));
    if (q.url === '/glosnosc') { st.gl = +p.get('v'); return t(200, 'ok'); }
    if (q.url === '/profil') { if (q.headers['x-kira'] !== '1') return t(403, 'Brak uprawnień'); if (q.method === 'POST') { prof.imie = p.get('imie'); prof.miasto = p.get('miasto'); } return t(200, JSON.stringify(prof), 'application/json'); }
    if (q.url === '/przypomnienia') {
      if (q.headers['x-kira'] !== '1') return t(403, 'Brak uprawnień');
      if (q.method === 'POST') { if (p.get('usun')) prz = prz.filter(x => x.id != p.get('usun')); else { const k = Date.parse(p.get('data') + 'T' + p.get('godz')) / 1000; if (k < Date.now() / 1000) return t(400, 'ten termin już minął'); prz.push({ id: przId++, t: k, powt: ['none', 'daily', 'weekdays', 'weekly', 'monthly'].indexOf(p.get('powt')), pom: false, tresc: p.get('tresc') }); } }
      return t(200, JSON.stringify(prz), 'application/json');
    }
    if (q.url === '/poziom') { st.poz = +p.get('v'); return t(200, 'ok'); }
    if (q.url === '/pamiec') { st.pam = +p.get('v'); return t(200, 'ok'); }
    if (q.url === '/zapomnij') return t(200, 'ok');
    if (q.url === '/uspij') { st.spi = p.get('v') === '1'; st.stan = st.spi ? 5 : 0; return t(200, 'ok'); }
    if (q.url === '/mikrofon') { st.spi = false; st.stan = st.stan >= 1 && st.stan <= 3 ? 0 : 1; return t(200, 'ok'); }
    if (q.url === '/tekst') { if (st.stan > 1 && st.stan < 4) return t(409, 'Kira jeszcze odpowiada, poczekaj chwilę'); st.spi = false; st.stan = 3; return t(200, 'ok'); }
    t(404, 'Nie ma takiej strony.');
  });
}).listen(8771, '127.0.0.1', () => console.log('http://localhost:8771'));
