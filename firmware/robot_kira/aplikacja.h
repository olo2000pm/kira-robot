// SPDX-FileCopyrightText: 2026-2027 olo2000pm
// SPDX-License-Identifier: GPL-3.0-or-later
// Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
// Aplikacja robota (http://kira.local): glosnosc, uspienie, tekst do robota, mikrofon.
// Mikrofon: przycisk wlacza nasluch W ROBOCIE (jak w aplikacji radia); dyktowanie do pola robi klawiatura telefonu.
#pragma once
static const char APLIKACJA[] PROGMEM = R"HTML(<!doctype html><html lang="pl"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Kira</title>
<meta name="theme-color" content="#0b1526"><meta name="mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-title" content="Kira">
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64'%3E%3Crect width='64' height='64' rx='14' fill='%230b1526'/%3E%3Ccircle cx='21' cy='30' r='10' fill='%23d6f0ff'/%3E%3Ccircle cx='43' cy='30' r='10' fill='%23d6f0ff'/%3E%3Ccircle cx='21' cy='30' r='5' fill='%23040e28'/%3E%3Ccircle cx='43' cy='30' r='5' fill='%23040e28'/%3E%3C/svg%3E">
<style>
:root{color-scheme:dark}
*{box-sizing:border-box}
body{margin:0;min-height:100dvh;background:#0b1526;color:#e8f2ff;font:18px/1.4 system-ui,sans-serif;display:flex;justify-content:center}
main{width:100%;max-width:420px;padding:24px 20px 32px;display:flex;flex-direction:column;gap:26px}
.oczy{display:flex;justify-content:center;gap:26px;padding-top:6px}
.oczy i{width:76px;height:76px;border-radius:50%;background:radial-gradient(circle at 42% 40%,#fff 0 6%,transparent 7%),radial-gradient(circle,#040e28 0 44%,#46aaff 45% 55%,#d6f0ff 56%);box-shadow:0 0 0 4px #1660dc55;transition:height .25s,border-radius .25s,margin .25s}
.spi .oczy i{height:8px;margin:34px 0;border-radius:8px;background:#46aaff;box-shadow:none}
#stan{text-align:center;margin:0;min-height:1.4em;font-size:19px}
button{font:600 18px system-ui,sans-serif;color:#e8f2ff;background:#1b3050;border:0;border-radius:14px;padding:15px 18px;min-height:54px;cursor:pointer;touch-action:manipulation}
button:focus-visible,input:focus-visible{outline:3px solid #ffd166;outline-offset:2px}
button:disabled{opacity:.45}
#mik{width:100%;min-height:84px;font-size:21px;background:#46aaff;color:#04142b}
#mik.trwa{background:#ffd166}
#f{display:flex;gap:10px}#prof{display:grid;gap:14px;margin-top:10px}#prof .op,#profs{margin:0}#profs{min-height:1.4em;text-align:center}.pole{width:100%;font:inherit;padding:13px 14px;border-radius:14px;border:1px solid #3a5a86;background:#13223b;color:#fff}
#tekst{flex:1;min-width:0;font:inherit;padding:13px 14px;border-radius:14px;border:1px solid #3a5a86;background:#13223b;color:#fff}
label{display:flex;justify-content:space-between;margin-bottom:10px}
#gl{width:100%;height:36px;accent-color:#46aaff;margin:0}
details{border-top:1px solid #24406a;padding-top:16px}summary{cursor:pointer;font-weight:600;min-height:44px;display:flex;align-items:center;justify-content:space-between}summary:after{content:"+";font-size:24px;color:#a9c1de}details[open] summary:after{content:"–"}summary:focus-visible{outline:3px solid #ffd166;outline-offset:2px}
fieldset{border:0;margin:12px 0 0;padding:0}legend{padding:0;margin-bottom:10px}.poz{display:flex;gap:8px}.poz label{flex:1;margin:0;display:block}.poz span{display:flex;align-items:center;justify-content:center;min-height:50px;border-radius:12px;background:#1b3050;font-size:16px;font-weight:600;cursor:pointer}
.poz input:checked+span{background:#46aaff;color:#04142b}.poz input:focus-visible+span{outline:3px solid #ffd166;outline-offset:2px}.op{color:#a9c1de;font-size:16px;margin:10px 0 22px}
.pam{align-items:center;gap:12px;margin:0;min-height:44px;cursor:pointer}.pam input{width:26px;height:26px;accent-color:#46aaff}#zapomnij{width:100%}
#prz{list-style:none;margin:12px 0 0;padding:0;display:grid;gap:10px}#prz li{display:flex;align-items:center;justify-content:space-between;gap:12px;background:#13223b;border-radius:14px;padding:10px 10px 10px 14px}#prz li div{min-width:0;overflow-wrap:anywhere}#prz small{display:block;color:#a9c1de;font-size:15px}#prz button{padding:10px 14px;min-height:44px;font-size:16px}
#przf{display:grid;gap:14px;margin-top:18px}.dwa{display:grid;grid-template-columns:1fr 1fr;gap:10px}#przs{margin:0;min-height:1.4em;text-align:center}
.dol{text-align:center;font-size:15px}.dol a{color:#a9c1de}
.sr{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%)}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
</style></head><body><main>
<div class="oczy" aria-hidden="true"><i></i><i></i></div>
<p id="stan" role="status">Łączę z Kirą…</p>
<button id="mik" type="button">Mów do Kiry</button>
<form id="f"><label class="sr" for="tekst">Tekst do Kiry</label><input id="tekst" maxlength="300" placeholder="Napisz lub podyktuj" enterkeyhint="send" autocomplete="off"><button id="wyslij">Wyślij</button></form>
<div><label for="gl"><span>Głośność</span><output id="glv" for="gl">–</output></label><input id="gl" type="range" min="0" max="100" step="5" value="60"></div>
<button id="sen" type="button">Uśpij Kirę</button>
<details id="przd"><summary>Przypomnienia</summary>
<ul id="prz"></ul>
<form id="przf"><div><label for="ptr">O czym przypomnieć</label><input class="pole" id="ptr" maxlength="100" autocomplete="off" required placeholder="np. przelew VAT"></div>
<div class="dwa"><div><label for="pda">Dzień</label><input class="pole" id="pda" type="date" required></div><div><label for="pgo">Godzina</label><input class="pole" id="pgo" type="time" required></div></div>
<div><label for="ppo">Powtarzanie</label><select class="pole" id="ppo"><option value="none">Jeden raz</option><option value="daily">Codziennie</option><option value="weekdays">W dni robocze</option><option value="weekly">Co tydzień</option><option value="monthly">Co miesiąc</option></select></div>
<button>Dodaj przypomnienie</button><p id="przs" role="status"></p></form>
<p class="op">Możesz też powiedzieć: „Przypomnij mi w poniedziałek o 6:30 o przelewie”. Kira przypomina głosem co 5 minut, najwyżej 5 razy, aż potwierdzisz albo naciśniesz przycisk. Robi to także w nocy i gdy jest uśpiona. Musi być włączona do prądu, mieć Wi-Fi i głośność większą niż 0.</p></details>
<details><summary>Imiona i miejscowość</summary>
<form id="prof"><div><label for="imie">Imię lub imiona</label><input class="pole" id="imie" type="search" maxlength="60" autocomplete="off" placeholder="np. Anna, Jan"></div>
<div><label for="miasto">Miejscowość</label><input class="pole" id="miasto" type="search" maxlength="50" autocomplete="off" placeholder="np. Poznań"></div>
<p class="op">Kilka imion wpisz po przecinku. Kira próbuje poznać po głosie, czy mówi kobieta, czy mężczyzna, i może się pomylić. Miejscowości używa do pogody i spraw z okolicy. Aby coś usunąć, wyczyść pole i zapisz. Dane trafiają do Google razem z rozmową.</p>
<button id="profz">Zapisz</button><p id="profs" role="status"></p></form></details>
<details><summary>Rozmowność i pamięć</summary>
<fieldset><legend>Rozmowność</legend><div class="poz">
<label><input class="sr" type="radio" name="poz" value="0"><span>Polecenia</span></label>
<label><input class="sr" type="radio" name="poz" value="1"><span>Rozszerzony</span></label>
<label><input class="sr" type="radio" name="poz" value="2"><span>Rozmowa</span></label></div></fieldset>
<p class="op" id="pozop"></p>
<label class="pam" for="pam"><span>Pamięć rozmów</span><input id="pam" type="checkbox"></label>
<p class="op">Kira zapisuje w sobie krótkie streszczenia rozmów z ostatnich 30 dni i potrafi do nich wrócić. Streszczenia trafiają do Google razem z kolejną rozmową. Gdy pamięć jest wyłączona, nic nowego nie jest zapisywane.</p>
<button id="zapomnij" type="button">Wyczyść pamięć</button></details>
<div class="dol"><a href="/aktualizacja">Aktualizacja programu</a></div>
</main><script>
const $=i=>document.getElementById(i);let s=0,spi=false,trzyma=0,kom='',komDo=0;
const N=['Gotowa. Powiedz „Hey Kira”','Słucham…','Myślę…','Mówię…','Coś poszło nie tak','Śpię'];
const M=['Mów do Kiry','Przerwij','Przerwij','Przerwij i mów','Mów do Kiry','Obudź i mów'];
const O=['Tylko krótkie odpowiedzi i polecenia, bez pogawędek.','Zwykłe odpowiedzi. Kira słucha dalej tylko wtedy, gdy o coś zapyta.','Swobodna rozmowa bez limitu. Kira sama zagaduje, gdy ktoś podejdzie po dłuższej przerwie (nie między 22 a 7).'];let trzR=0;
function pokazPoz(p){document.querySelectorAll('[name=poz]').forEach(x=>x.checked=x.value==p);$('pozop').textContent=O[p]||''}
function info(t){kom=t;komDo=Date.now()+4000;$('stan').textContent=t}
async function api(p,d){const r=await fetch(p,{method:'POST',headers:{'X-Kira':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(d||{})});const t=await r.text();if(!r.ok)throw Error(t||'Kira nie przyjęła polecenia');return t}
async function odswiez(){try{const r=await fetch('/stan',{cache:'no-store',signal:AbortSignal.timeout(4000)});const j=await r.json();s=j.stan;spi=j.spi;
document.body.className=spi?'spi':'';if(Date.now()>komDo)$('stan').textContent=j.blad&&(s==4||s==0)?j.blad:N[s];
$('mik').textContent=M[s];$('mik').className=s>=1&&s<=3?'trwa':'';$('sen').textContent=spi?'Obudź Kirę':'Uśpij Kirę';
if(Date.now()>trzyma){$('gl').value=j.gl;$('glv').textContent=j.gl+'%'}if(Date.now()>trzR){pokazPoz(j.poz);$('pam').checked=!!j.pam}}catch(e){$('stan').textContent='Brak połączenia z Kirą. Jeśli jest włączona, naciśnij szybko dwa razy jej przycisk i zeskanuj kod z oka.'}}
async function rob(p,d){try{await api(p,d);setTimeout(odswiez,250);return true}catch(e){info(e instanceof TypeError?'Brak połączenia z Kirą':e.message);return false}}
$('mik').onclick=()=>rob('/mikrofon');
$('sen').onclick=()=>rob('/uspij',{v:spi?0:1});
document.querySelectorAll('[name=poz]').forEach(x=>x.onchange=()=>{trzR=Date.now()+1500;pokazPoz(x.value);rob('/poziom',{v:x.value})});
$('pam').onchange=()=>{trzR=Date.now()+1500;rob('/pamiec',{v:$('pam').checked?1:0})};
let profil=0;async function wczytajProfil(){try{const r=await fetch('/profil',{cache:'no-store',headers:{'X-Kira':'1'}});if(!r.ok)throw 0;const j=await r.json();$('imie').value=j.imie;$('miasto').value=j.miasto;profil=1;$('profs').textContent=''}catch(e){$('profs').textContent='Nie udało się wczytać danych. Zamknij i otwórz tę część ponownie.'}$('profz').disabled=!profil}
$('prof').parentNode.ontoggle=e=>{if(e.target.open){profil=0;$('profz').disabled=true;wczytajProfil()}};
$('prof').onsubmit=async e=>{e.preventDefault();$('profz').disabled=true;try{const j=JSON.parse(await api('/profil',{imie:$('imie').value.trim(),miasto:$('miasto').value.trim()}));$('imie').value=j.imie;$('miasto').value=j.miasto;$('profs').textContent='Zapisane. '+(j.imie?(/,| i /.test(j.imie)?'Imiona: ':'Imię: ')+j.imie:'Bez imienia')+'. '+(j.miasto?'Miejscowość: '+j.miasto:'Bez miejscowości')+'.'}catch(x){$('profs').textContent=x instanceof TypeError?'Nie zapisano: brak połączenia z Kirą':'Nie zapisano: '+x.message}$('profz').disabled=false};
$('zapomnij').onclick=async()=>{if(confirm('Usunąć wszystkie zapamiętane rozmowy? Tego nie da się cofnąć.')&&await rob('/zapomnij'))info('Pamięć wyczyszczona')};
$('f').onsubmit=async e=>{e.preventDefault();const t=$('tekst').value.trim();if(!t)return;$('wyslij').disabled=true;if(await rob('/tekst',{t}))$('tekst').value='';$('wyslij').disabled=false};
const PW=['','codziennie','w dni robocze','co tydzień','co miesiąc'];
function pokazPrz(l){const u=$('prz');u.textContent='';l.sort((a,b)=>a.t-b.t);for(const x of l){const i=document.createElement('li'),d=document.createElement('div'),m=document.createElement('small'),b=document.createElement('button');d.textContent=x.tresc;
m.textContent=new Date(x.t*1000).toLocaleString('pl-PL',{weekday:'long',day:'numeric',month:'long',hour:'numeric',minute:'2-digit',timeZone:'Europe/Warsaw'})+(x.pom?', pominięte':x.powt?', '+PW[x.powt]:'');d.append(m);b.type='button';b.textContent='Usuń';b.setAttribute('aria-label','Usuń: '+x.tresc);
b.onclick=async()=>{b.disabled=true;try{pokazPrz(JSON.parse(await api('/przypomnienia',{usun:x.id})));$('przs').textContent='Usunięte'}catch(e){b.disabled=false;bladPrz(e)}};i.append(d,b);u.append(i)}if(!l.length){const i=document.createElement('li');i.textContent='Brak przypomnień';u.append(i)}}
function bladPrz(e){$('przs').textContent=e instanceof TypeError?'Brak połączenia z Kirą':e.message}
$('przd').ontoggle=async()=>{if(!$('przd').open)return;$('przs').textContent='';if(!$('pda').value){const n=new Date();n.setDate(n.getDate()+1);$('pda').value=n.toLocaleDateString('sv-SE')}try{const r=await fetch('/przypomnienia',{cache:'no-store',headers:{'X-Kira':'1'}});if(!r.ok)throw Error('Nie udało się wczytać listy');pokazPrz(await r.json())}catch(e){bladPrz(e)}};
$('przf').onsubmit=async e=>{e.preventDefault();const b=e.target.querySelector('button');b.disabled=true;try{pokazPrz(JSON.parse(await api('/przypomnienia',{tresc:$('ptr').value.trim(),data:$('pda').value,godz:$('pgo').value,powt:$('ppo').value})));$('ptr').value='';$('przs').textContent='Zapisane'}catch(x){bladPrz(x)}b.disabled=false};
let tg=0;$('gl').oninput=()=>{trzyma=Date.now()+2500;$('glv').textContent=$('gl').value+'%';clearTimeout(tg);tg=setTimeout(()=>rob('/glosnosc',{v:$('gl').value}),150)};
setInterval(()=>{if(!document.hidden)odswiez()},1000);document.onvisibilitychange=()=>{if(!document.hidden)odswiez()};odswiez();
</script></body></html>)HTML";
