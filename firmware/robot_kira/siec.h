// SPDX-FileCopyrightText: 2026-2027 olo2000pm
// SPDX-License-Identifier: GPL-3.0-or-later
// Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
// Strony WWW robota: ustawienia (siec "Kira-XXXX"), status i aktualizacja programu przez Wi-Fi.
// Aktualizacja: http://kira.local/aktualizacja (w sieci domowej, po podaniu hasla) albo z sieci "Kira-XXXX".
#pragma once
#include <Update.h>
#include <ESPmDNS.h>
#include <esp_ota_ops.h>
#include "mbedtls/pk.h"
#include "mbedtls/sha256.h"
#include "klucz_publiczny.h"

// Znacznik programu robota: aktualizacja przyjmie tylko plik, ktory go zawiera (program radia zostanie odrzucony).
#define ZNACZNIK "KIRA-ROBOT-FW|"
__attribute__((used)) static const char gZnacznik[] = ZNACZNIK WERSJA;

// nowy program po aktualizacji musi najpierw popracowac 30 s; inaczej po restarcie wraca poprzedni
extern "C" bool verifyRollbackLater() { return true; }
static bool sDoPotwierdzenia = false;
static void otaSprawdzStart() {
  esp_ota_img_states_t st;
  sDoPotwierdzenia = esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY;
  if (sDoPotwierdzenia) DBGF("[aktualizacja] nowy program: probne uruchomienie\n");
}
static void otaPotwierdz() {
  if (sDoPotwierdzenia && millis() > 30000) { sDoPotwierdzenia = false; esp_ota_mark_app_valid_cancel_rollback(); DBGF("[aktualizacja] nowy program potwierdzony\n"); }
}

#include "aplikacja.h"

static WebServer www(80);
static DNSServer dns;
static bool sUstawienia = false, sWwwDziala = false;
static Preferences prefs;

static String esc(const String& s) { String o; for (char c : s) { if (c == '&') o += "&amp;"; else if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '"') o += "&quot;"; else if (c == '\'') o += "&#39;"; else o += c; } return o; }
static const char STYL[] = "<!doctype html><html lang=pl><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>Kira</title>"
  "<style>body{font:17px system-ui;max-width:440px;margin:24px auto;padding:0 16px;background:#0b1526;color:#e8f2ff}label{display:block;margin:16px 0 4px}"
  "input,select{width:100%;box-sizing:border-box;font:inherit;padding:10px;border-radius:8px;border:1px solid #3a5a86;background:#13223b;color:#fff}"
  "button{width:100%;margin-top:22px;padding:13px;font:600 17px system-ui;border:0;border-radius:8px;background:#46aaff;color:#04142b}button:disabled{opacity:.5}"
  "small{color:#a9c1de}a{color:#7cc4ff}progress{width:100%;margin-top:18px;height:14px}td{padding:4px 14px 4px 0}</style>";

static void stronaUstawien() {
  String h = STYL;
  h += "<h1>Ustawienia Kiry</h1><form method=post action=/zapisz><label for=s>Sieć Wi-Fi (2,4 GHz)</label><input id=s name=ssid list=sieci required maxlength=32 value='";
  h += esc(kSsid) + "'><datalist id=sieci>";
  const int n = WiFi.scanComplete();
  for (int i = 0; i < n && i < 20; i++) h += "<option value='" + esc(WiFi.SSID(i)) + "'>";
  h += "</datalist><label for=p>Hasło Wi-Fi</label><input id=p name=haslo type=password maxlength=63 autocomplete=off><small>Puste = bez zmian. Dla nowej sieci wpisz hasło</small>"
       "<label for=s2>Druga sieć, np. hotspot w telefonie</label><input id=s2 name=ssid2 list=sieci maxlength=32 value='";
  h += esc(kSsid2) + "'><small>Nieobowiązkowa. Kira łączy się z tą siecią, która jest w pobliżu</small><label for=p2>Hasło drugiej sieci</label><input id=p2 name=haslo2 type=password maxlength=63 autocomplete=off><small>Puste = bez zmian. Dla nowej sieci wpisz hasło</small>"
       "<label for=k>Klucz Gemini API</label><input id=k name=klucz type=password maxlength=80 autocomplete=off><small>";
  h += kKlucz.length() ? "Klucz jest zapisany. Puste = bez zmian" : "Klucz nie jest jeszcze zapisany";
  h += "</small><label for=i>Imię lub imiona (po przecinku)</label><input id=i name=imie maxlength=60 value='" + esc(kImie) + "'><label for=m>Miejscowość</label><input id=m name=miasto maxlength=50 value='" + esc(kMiasto) + "'><label for=g>Głos</label><select id=g name=glos>";
  static const char* G[][2] = { {"Aoede", "Aoede (żeński)"}, {"Kore", "Kore (żeński)"}, {"Puck", "Puck (męski)"}, {"Charon", "Charon (męski)"} };
  for (auto& g : G) h += String("<option value=") + g[0] + (kGlos == g[0] ? " selected>" : ">") + g[1];
  h += "</select><label for=o>Hasło do aktualizacji przez Wi-Fi</label><input id=o name=ota type=password minlength=8 maxlength=40 autocomplete=new-password><small>";
  h += kOta.length() ? "Hasło jest ustawione. Puste = bez zmian" : "Co najmniej 8 znaków. Bez hasła aktualizacja z sieci domowej jest wyłączona";
  h += "</small><button>Zapisz i uruchom</button></form><p><a href=/aktualizacja>Aktualizacja programu</a></p></html>";
  www.send(200, "text/html; charset=utf-8", h);
}
static void zapiszUstawienia() {
  if (!sUstawienia) { www.send(403, "text/plain; charset=utf-8", "Ustawienia zmienia się w sieci robota (przytrzymaj przycisk 5 s)."); return; }
  String s = www.arg("ssid"), k = www.arg("klucz"), i = www.arg("imie"), m = www.arg("miasto"), g = www.arg("glos"), o = www.arg("ota");
  s.trim(); k.trim(); i.trim(); m.trim();
  for (char c : k) if (!isalnum((uint8_t)c) && c != '_' && c != '-' && c != '.') { www.send(400, "text/plain; charset=utf-8", "Klucz zawiera niedozwolone znaki. Wróć i popraw."); return; }
  if (!s.length()) { www.send(400, "text/plain; charset=utf-8", "Podaj nazwę sieci Wi-Fi."); return; }
  if (o.length() && o.length() < 8) { www.send(400, "text/plain; charset=utf-8", "Hasło do aktualizacji musi mieć co najmniej 8 znaków. Wróć i popraw."); return; }
  const String h1 = www.arg("haslo"), h2 = www.arg("haslo2");                    // puste haslo: zostaje dotychczasowe, takze gdy sieci zamieniono miejscami
  if (s != kSsid || h1.length()) prefs.putString("haslo", h1.length() ? h1 : s == kSsid2 ? kHaslo2 : String(""));
  prefs.putString("ssid", s);
  String s2 = www.arg("ssid2"); s2.trim(); if (s2 == s) s2 = "";
  if (s2 != kSsid2 || h2.length()) prefs.putString("haslo2", !s2.length() ? String("") : h2.length() ? h2 : s2 == kSsid ? kHaslo : String(""));
  prefs.putString("ssid2", s2);
  if (k.length()) prefs.putString("klucz", k);
  if (o.length()) prefs.putString("ota", o);
  prefs.putString("imie", i); prefs.putString("miasto", m);
  if (g == "Aoede" || g == "Kore" || g == "Puck" || g == "Charon") prefs.putString("glos", g);
  www.send(200, "text/html; charset=utf-8", String(STYL) + "<h1>Zapisane</h1><p>Kira uruchamia się ponownie.</p>");
  delay(800); ESP.restart();
}
// ---------------------------------------------------------------- aplikacja: polecenia (serwer dziala w osobnym zadaniu)
static SemaphoreHandle_t sTekstMux;
static String sTekstApp;                               // tekst z aplikacji czekajacy na robota
volatile bool gTekstCzeka = false, gRozmowaTrwa = false, gStartApp = false, gUspiona = false, gOtaZajete = false, gWstan = false;   // gWstan: obudz z drzemki (radar)
volatile uint32_t gBladMs = 0;
volatile bool gZapiszRozmowe = false, gZapomnij = false;   // poziom/pamiec do zapisania i "wyczysc pamiec": wykonuje zadanie robota
static bool wezTekst(String& t) { if (!gTekstCzeka) return false; xSemaphoreTake(sTekstMux, portMAX_DELAY); t = sTekstApp; sTekstApp = ""; gTekstCzeka = false; xSemaphoreGive(sTekstMux); return t.length() > 0; }

static int stanApp() {
  switch ((Mina)gMina) { case M_SLUCHA: return 1; case M_MYSLI: return 2; case M_MOWI: return 3; case M_SMUTEK: return 4; case M_SEN: case M_CZARNY: return 5; default: return 0; }
}
static void apiStan() {
  JsonDocument d; const int s = stanApp();
  d["stan"] = s; d["spi"] = s == 5; d["gl"] = (int)gGlosnosc; d["poz"] = (int)gPoziom; d["pam"] = gPamiec ? 1 : 0;
  if (!kKlucz.length()) d["blad"] = "Brak klucza Gemini. Przytrzymaj przycisk robota 5 s i wpisz ustawienia.";
  else if (gBladMs && millis() - gBladMs < 8000) { xSemaphoreTake(sTekstMux, portMAX_DELAY); d["blad"] = String("Nie udało się: ") + gBladPol; xSemaphoreGive(sTekstMux); }
  String o; serializeJson(d, o);
  www.sendHeader("Cache-Control", "no-store"); www.send(200, "application/json", o);
}
static bool apiOk() {                                 // wlasny naglowek: obca strona otwarta w przegladarce nie wysteruje robota
  if (www.header("X-Kira") != "1") { www.send(403, "text/plain; charset=utf-8", "Brak uprawnień"); return false; }
  if (sUstawienia || gOtaZajete) { www.send(409, "text/plain; charset=utf-8", "Kira jest teraz w trybie ustawień"); return false; }
  return true;
}
static void apiTekst() {
  if (!apiOk()) return;
  String t = www.arg("t"); t.trim();
  if (!t.length() || t.length() > 900) { www.send(400, "text/plain; charset=utf-8", "Wpisz krótszy tekst"); return; }
  if (gTekstCzeka || (gRozmowaTrwa && gMina != M_SLUCHA)) { www.send(409, "text/plain; charset=utf-8", "Kira jeszcze odpowiada, poczekaj chwilę"); return; }
  xSemaphoreTake(sTekstMux, portMAX_DELAY); sTekstApp = t; gTekstCzeka = true; xSemaphoreGive(sTekstMux);
  www.send(200, "text/plain", "ok");
}
static void apiMikrofon() { if (!apiOk()) return; if (gRozmowaTrwa) gPrzyciskKrotki = true; else gStartApp = true; www.send(200, "text/plain", "ok"); }
static void apiGlosnosc() { if (!apiOk()) return; gGlosnosc = constrain((int)www.arg("v").toInt(), 0, 100); gZapiszGlosnosc = true; www.send(200, "text/plain", "ok"); }
// Imie i miejscowosc: nowe wartosci czekaja, az zadanie robota je przejmie (w trakcie rozmowy dopiero po niej). Puste = usuniete.
static String sNoweImie, sNoweMiasto; static volatile bool gProfilCzeka = false;
static bool polePoprawne(String& s, size_t maks) {
  String o; for (char c : s) if ((uint8_t)c >= 32 && c != 127 && !strchr("<>\"\\{}|", c)) o += c;      // bez znakow sterujacych i cudzyslowow
  o.replace("„", ""); o.replace("”", ""); o.trim(); s = o;
  return s.length() <= maks;
}
static void apiProfil() {                             // GET: odczyt, POST: zapis; naglowek X-Kira, bo to dane osobiste
  if (!apiOk()) return;
  if (www.method() == HTTP_POST) {
    String i = www.arg("imie"), m = www.arg("miasto");
    if (!polePoprawne(i, 120) || !polePoprawne(m, 100)) { www.send(400, "text/plain; charset=utf-8", "Wpisz krótszy tekst"); return; }
    xSemaphoreTake(sTekstMux, portMAX_DELAY); sNoweImie = i; sNoweMiasto = m; gProfilCzeka = true; xSemaphoreGive(sTekstMux);
  }
  JsonDocument d; String o;
  xSemaphoreTake(sTekstMux, portMAX_DELAY); d["imie"] = gProfilCzeka ? sNoweImie : kImie; d["miasto"] = gProfilCzeka ? sNoweMiasto : kMiasto; xSemaphoreGive(sTekstMux);
  serializeJson(d, o); www.sendHeader("Cache-Control", "no-store"); www.send(200, "application/json", o);
}
static void apiPrzypomnienia() {                      // GET: lista, POST: usun=id albo tresc, data, godz, powt; zawsze zwraca aktualna liste
  if (!apiOk()) return;
  if (www.method() == HTTP_POST) {
    String w;
    if (www.hasArg("usun")) przypUsun((uint32_t)www.arg("usun").toInt());
    else if (www.arg("data").length() != 10) { www.send(400, "text/plain; charset=utf-8", "Wybierz dzień"); return; }
    else if (!przypDodaj(www.arg("data"), www.arg("godz"), 0, www.arg("tresc"), przypPowt(www.arg("powt")), w)) { const int d = w.indexOf(':'); if (d > 0) w = w.substring(0, d); www.send(400, "text/plain; charset=utf-8", w); return; }
  }
  JsonDocument d; JsonArray a = d.to<JsonArray>(); String o;
  { PrzBlok b; for (int i = 0; i < sPrzN; i++) { JsonObject x = a.add<JsonObject>(); x["id"] = sPrz[i].id; x["t"] = (long)sPrz[i].kiedy; x["powt"] = sPrz[i].powt; x["pom"] = sPrz[i].pom; x["tresc"] = sPrz[i].tresc; } }
  serializeJson(d, o); www.sendHeader("Cache-Control", "no-store"); www.send(200, "application/json", o);
}
static void apiPoziom() {
  if (!apiOk()) return;
  const String v = www.arg("v");
  if (v != "0" && v != "1" && v != "2") { www.send(400, "text/plain; charset=utf-8", "Nie ma takiego poziomu"); return; }
  gPoziom = v.toInt(); gZapiszRozmowe = true; www.send(200, "text/plain", "ok");
}
static void apiPamiec() { if (!apiOk()) return; gPamiec = www.arg("v") == "1"; gZapiszRozmowe = true; www.send(200, "text/plain", "ok"); }
static void apiZapomnij() { if (!apiOk()) return; gZapomnij = true; www.send(200, "text/plain", "ok"); }
static void apiUspij() {
  if (!apiOk()) return;
  gUspiona = www.arg("v") == "1";
  if (!gUspiona) gWstan = true;
  if (gUspiona && gRozmowaTrwa) gPrzerwijCalkiem = true;
  www.send(200, "text/plain", "ok");
}

#if DIAGNOSTYKA
static void apiLog() {
  if (www.header("X-Kira") != "1") { www.send(403, "text/plain; charset=utf-8", "Brak uprawnień"); return; }
  String o; o.reserve(DZ_N + 1);
  xSemaphoreTake(sDzMux, portMAX_DELAY);
  const size_t n = min(sDzW, DZ_N);
  for (size_t i = sDzW - n; i < sDzW; i++) o += sDz[i % DZ_N];
  xSemaphoreGive(sDzMux);
  www.send(200, "text/plain; charset=utf-8", o);
}
static bool wykonajPolecenie(const String& s);
static void apiPolecenie() { if (!apiOk()) return; const bool ok = wykonajPolecenie(www.arg("p")); www.send(ok ? 200 : 400, "text/plain; charset=utf-8", ok ? "ok" : "Nieznane polecenie"); }
#endif

// ---------------------------------------------------------------- aktualizacja
static bool otaWolno() {                              // w sieci robota chroni haslo tej sieci; w sieci domowej haslo aktualizacji
  if (sUstawienia) return true;
  return kOta.length() >= 8 && www.authenticate("kira", kOta.c_str());
}
static void stronaAktualizacji() {
  if (!sUstawienia && kOta.length() < 8) {
    www.send(403, "text/html; charset=utf-8", String(STYL) + "<h1>Aktualizacja wyłączona</h1><p>Najpierw ustaw hasło do aktualizacji: przytrzymaj przycisk robota przez 5 sekund, połącz się z siecią Kira i otwórz ustawienia.</p>");
    return;
  }
  if (!otaWolno()) { www.requestAuthentication(DIGEST_AUTH, "Kira", "Podaj login kira i haslo do aktualizacji."); return; }
  www.send(200, "text/html; charset=utf-8", String(STYL) + "<h1>Aktualizacja programu</h1><p>Obecny program: " + WERSJA + "</p><p><small>Sygnał Wi-Fi: " + (int)WiFi.RSSI() + " dBm, mikrofon: " + (gMikRamki ? "odbiera dane" : "nie działa") + ".</small></p><label for=f>Plik <b>robot_kira.ino.bin</b></label><input id=f type=file accept=.bin>"
    "<button id=b>Wgraj</button><progress id=p max=100 value=0 hidden></progress><p id=t role=status></p><p><small>Nie odłączaj zasilania. Ustawienia zostają bez zmian.</small></p>"
    "<script>const $=i=>document.getElementById(i);$('b').onclick=()=>{const f=$('f').files[0];if(!f){$('t').textContent='Najpierw wybierz plik.';return}"
    "const d=new FormData;d.append('plik',f);const x=new XMLHttpRequest;x.open('POST','/aktualizacja?n='+f.size);x.setRequestHeader('X-Kira','1');$('b').disabled=true;$('p').hidden=false;"
    "x.upload.onprogress=e=>{$('p').value=100*e.loaded/e.total;$('t').textContent='Wgrywanie: '+Math.round(100*e.loaded/e.total)+'%'};"
    "x.onload=()=>{$('t').textContent=x.responseText;$('b').disabled=x.status==200};x.onerror=()=>{$('t').textContent='Połączenie przerwane. Odśwież stronę i sprawdź wersję programu.';$('b').disabled=false};x.send(d)}</script></html>");
}
static bool sOtaTrwa = false, sOtaOk = false, sZnacznikJest = false;
static String sOtaBlad;
static size_t sOtaN = 0;
static bool sPodpisany = false;                       // wgrywanie z podpisem zamiast hasla
static mbedtls_sha256_context sSha;
static bool podpisOk() {                              // naglowek X-Podpis: ECDSA P-256 (DER, hex) skrotu SHA-256 calego pliku
  uint8_t h[32], sig[80]; const String x = www.header("X-Podpis");
  mbedtls_sha256_finish(&sSha, h); mbedtls_sha256_free(&sSha);
  const size_t n = x.length() / 2;
  if (x.length() % 2 || n < 8 || n > sizeof(sig)) return false;
  for (size_t i = 0; i < n; i++) { const char b[3] = { x[2 * i], x[2 * i + 1], 0 }; char* e; sig[i] = strtoul(b, &e, 16); if (*e) return false; }
  mbedtls_pk_context pk; mbedtls_pk_init(&pk);
  const bool ok = mbedtls_pk_parse_public_key(&pk, (const uint8_t*)KLUCZ_PUB, sizeof(KLUCZ_PUB)) == 0 && mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, h, 32, sig, n) == 0;
  mbedtls_pk_free(&pk);
  return ok;
}
static void otaPrzerwij(const char* co) { sOtaBlad = co; if (sOtaTrwa) { Update.abort(); sOtaTrwa = false; } }
static void otaPlik() {                               // kolejne kawalki pliku
  HTTPUpload& u = www.upload();
  static char ogon[2 * sizeof(ZNACZNIK)]; static size_t on = 0;
  const size_t zl = sizeof(ZNACZNIK) - 1;
  if (u.status == UPLOAD_FILE_START) {
    sOtaTrwa = sOtaOk = sZnacznikJest = false; sOtaBlad = ""; sOtaN = 0; on = 0;
    sPodpisany = www.header("X-Podpis").length() > 0;
    if (www.header("X-Kira") != "1" || (!sPodpisany && !otaWolno())) { sOtaBlad = "Brak uprawnień. Odśwież stronę i podaj hasło."; return; }   // wlasny naglowek: obca strona nie wywola aktualizacji
    if (gRozmowaTrwa) { sOtaBlad = "Kira teraz rozmawia. Zakończ rozmowę i spróbuj ponownie."; return; }
    gOtaZajete = true; delay(60);
    if (gRozmowaTrwa) { gOtaZajete = false; sOtaBlad = "Kira teraz rozmawia. Spróbuj ponownie."; return; }
    gMik = MIK_NIC; gMina = M_MYSLI;
    if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) { sOtaBlad = "Brak miejsca na nowy program."; return; }
    if (sPodpisany) { mbedtls_sha256_init(&sSha); mbedtls_sha256_starts(&sSha, 0); }
    sOtaTrwa = true; DBGF("[aktualizacja] start%s\n", sPodpisany ? " (podpisana)" : "");
  } else if (u.status == UPLOAD_FILE_WRITE && sOtaTrwa) {
    if (!sZnacznikJest) {                             // szukanie znacznika takze na styku dwoch kawalkow
      const size_t k = min((size_t)u.currentSize, zl - 1);
      memcpy(ogon + on, u.buf, k);
      if (memmem(ogon, on + k, ZNACZNIK, zl) || memmem(u.buf, u.currentSize, ZNACZNIK, zl)) sZnacznikJest = true;
      if (u.currentSize >= zl - 1) { on = zl - 1; memcpy(ogon, u.buf + u.currentSize - on, on); }
      else { const size_t w = on + k, z = min(w, zl - 1); memmove(ogon, ogon + w - z, z); on = z; }
    }
    if (Update.write(u.buf, u.currentSize) != u.currentSize) otaPrzerwij("Ten plik nie jest programem dla ESP32-S3 albo wystąpił błąd zapisu.");
    if (sPodpisany) mbedtls_sha256_update(&sSha, u.buf, u.currentSize);
    sOtaN += u.currentSize;
  } else if (u.status == UPLOAD_FILE_END && sOtaTrwa) {
    const size_t ma = (size_t)www.arg("n").toInt();
    if (sPodpisany && !podpisOk()) otaPrzerwij("Zły podpis programu. Nic nie zmieniono.");
    else if (!sZnacznikJest) otaPrzerwij("To nie jest program robota Kira. Nic nie zmieniono.");
    else if (ma && ma != sOtaN) otaPrzerwij("Plik dotarł niekompletny. Nic nie zmieniono.");
    else if (!Update.end(true)) { sOtaTrwa = false; sOtaBlad = "Plik jest uszkodzony. Nic nie zmieniono."; }
    else { sOtaTrwa = false; sOtaOk = true; }
  } else if (u.status == UPLOAD_FILE_ABORTED) otaPrzerwij("Wgrywanie przerwane. Nic nie zmieniono.");
}
static void otaKoniec() {
  if (sOtaOk) {
    DBGF("[aktualizacja] OK, %u B, restart\n", (unsigned)sOtaN);
    www.send(200, "text/plain; charset=utf-8", "Gotowe. Kira uruchamia nowy program. Jeśli nie ruszy poprawnie, po restarcie wróci poprzedni.");
    delay(1000); ESP.restart();
  }
  if (!sOtaBlad.length()) sOtaBlad = "Nie odebrano pliku.";
  DBGF("[aktualizacja] BLAD: %s\n", sOtaBlad.c_str());
  www.send(sOtaBlad.startsWith("Brak upr") ? 401 : 400, "text/plain; charset=utf-8", sOtaBlad);
  sOtaOk = false;
  if (gOtaZajete) { if (sUstawienia) gMina = M_USTAWIENIA; else { gMina = M_SPOKOJ; if (!gUspiona) nasluchBudzika(); } gOtaZajete = false; }
}

static void wwwStart() {
  if (sWwwDziala) return;
  static const char* H[] = { "X-Kira", "X-Podpis" };
  www.collectHeaders(H, 2);
#if DIAGNOSTYKA
  www.on("/log", HTTP_GET, apiLog);
  www.on("/polecenie", HTTP_POST, apiPolecenie);
#endif
  www.on("/", HTTP_GET, []() { if (sUstawienia) stronaUstawien(); else www.send_P(200, "text/html; charset=utf-8", APLIKACJA); });
  www.on("/stan", HTTP_GET, apiStan);
  www.on("/tekst", HTTP_POST, apiTekst);
  www.on("/mikrofon", HTTP_POST, apiMikrofon);
  www.on("/glosnosc", HTTP_POST, apiGlosnosc);
  www.on("/uspij", HTTP_POST, apiUspij);
  www.on("/poziom", HTTP_POST, apiPoziom);
  www.on("/przypomnienia", HTTP_GET, apiPrzypomnienia);
  www.on("/przypomnienia", HTTP_POST, apiPrzypomnienia);
  www.on("/profil", HTTP_GET, apiProfil);
  www.on("/profil", HTTP_POST, apiProfil);
  www.on("/pamiec", HTTP_POST, apiPamiec);
  www.on("/zapomnij", HTTP_POST, apiZapomnij);
  www.on("/zapisz", HTTP_POST, zapiszUstawienia);
  www.on("/aktualizacja", HTTP_GET, stronaAktualizacji);
  www.on("/aktualizacja", HTTP_POST, otaKoniec, otaPlik);
  www.onNotFound([]() { if (sUstawienia) { www.sendHeader("Location", "http://192.168.4.1/"); www.send(302, "text/plain", ""); } else www.send(404, "text/plain; charset=utf-8", "Nie ma takiej strony."); });
  www.begin(); sWwwDziala = true;
  xTaskCreatePinnedToCore([](void*) { for (;;) { if (sUstawienia) dns.processNextRequest(); www.handleClient(); vTaskDelay(pdMS_TO_TICKS(5)); } }, "www", 10240, nullptr, 2, nullptr, 0);
}
