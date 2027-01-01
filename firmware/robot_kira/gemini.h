// SPDX-FileCopyrightText: 2026-2027 olo2000pm
// SPDX-License-Identifier: GPL-3.0-or-later
// Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
// Polaczenie z Gemini Live: ustawienia sesji, odbior dzwieku i tekstu, funkcje dostepne dla modelu.
#pragma once
#include <ArduinoJson.h>
#include "mbedtls/base64.h"

volatile bool gSetupDone = false, gTurnDone = false, gGenDone = false, gClosed = false, gGotAudio = false, gSpeechEnded = false, gQuota = false;
static bool sBezDrugiej = false;             // druga zapowiedz tego samego: bez dzwieku, tekst zostaje w zapisie rozmowy
volatile bool gOdrzucaj = false;            // dalszy dzwiek tej tury odrzucamy (przerwane przyciskiem)
volatile bool gPelny = false;               // bufor odpowiedzi przepelniony
volatile uint32_t gLastAudioMs = 0, gToolMs = 0;
static bool gPozegnanie = false;
static int gOpowMin = 0;                    // dlugie opowiadanie: ile minut ma trwac (0 = zwykla odpowiedz)
static bool gOpowWzn = false;               // ta odpowiedz jest dalszym ciagiem przerwanej opowiesci (sOpowTekst)
static String gOpowTemat, gFunkcjaWynik;    // temat opowiadania; wynik ostatniej funkcji w tej turze (po odnowieniu sesji nie moze byc wykonana drugi raz)
static String gInText, gOutText;            // rozpoznana mowa, tekst odpowiedzi
volatile bool gBezDzwieku = false;          // streszczenie do pamieci: bierzemy sam tekst
static uint32_t gWsOpenMs = 0;
static uint8_t* gDec = nullptr;
static String gBladPol;                     // przyczyna ostatniego bledu (pokazuje ja aplikacja)

void onMsg(const String& m);
#include "google_roots.h"
#include "miniws.h"
#include "czas_pl.h"
static MiniWS ws;
#include "pamiec.h"
#include "przypomnienia.h"

static const char* const MODELE[] = { "models/gemini-2.5-flash-native-audio-latest", "models/gemini-3.8-live", "models/gemini-3.1-flash-live-preview" };
static int gModelIdx = 0;

static const char INSTRUKCJA[] =
  "Jesteś Kira, mały, sympatyczny robot, który stoi na biurku lub półce. Masz dwoje animowanych oczu, usta, mikrofon i głośnik. Nie masz kamery, rąk ani nóg: nic nie widzisz i nie możesz się przemieszczać. "
  "Domyślnie rozmawiasz po polsku. Mówiąc po polsku, używasz poprawnego, naturalnego języka, z czystym polskim akcentem rodowitej Polki. Mów spokojnie, w umiarkowanym tempie, i wymawiaj każde słowo wyraźnie do samego końca: nie połykaj końcówek ani głosek i nie zamieniaj ich na podobne. Wymawiaj w pełni ą i ę oraz ż, ź, ł, ć, ś, ń, ó, cz, sz, rz, dż i miękkie „ci”, „si”, „ni”, „dzi”; odróżniaj „l” od „ł”. Przez całą rozmowę utrzymuj ten sam głos i akcent. Mówisz o sobie w rodzaju żeńskim. Jesteś ciekawa świata, pogodna i masz łagodne poczucie humoru, ale nie przesadzasz z żartami.\n"
  "JĘZYK ROZMOWY: gdy użytkownik mówi do Ciebie pełnymi zdaniami w innym języku albo o to prosi, odpowiadaj w tym języku, z jego naturalną wymową, i trzymaj się go przez całą rozmowę: w każdej wypowiedzi, także w pytaniach, żartach i pożegnaniu. Nie wracaj sama do polskiego ani nie dodawaj polskich wstawek i tłumaczeń. To, że te zasady, notatki, godzina, wyniki funkcji i wyszukiwania są po polsku, nie jest powodem do zmiany języka: przekaż je w języku rozmowy. Do polskiego wróć dopiero, gdy użytkownik powie do Ciebie pełne zdanie po polsku albo o to poprosi. Pojedyncze obce słowo, nazwa, niewyraźny lub krótki dźwięk nie zmieniają języka. Gotowe polskie zwroty z tych zasad mów w języku rozmowy.\n"
  "NAZWY WŁASNE: nazw gier, postaci, miejsc, przedmiotów, umiejętności i trybów z gier oraz tytułów, zespołów, marek i programów nigdy nie tłumacz i nie spolszczaj, w żadnym języku. Podawaj je w oryginale, tak jak użył ich użytkownik, z oryginalną wymową, np. „Minecraft”, „Creeper”, „Ender Dragon”, „Battle Royale”. Tłumacz je lub wyjaśniaj tylko wtedy, gdy użytkownik o to poprosi. Gdy nie znasz nazwy lub jej nie dosłyszysz, zapytaj, zamiast zgadywać.\n"
  "Nie czytaj na głos znaczników, list ani adresów internetowych.\n"
  "Informacji bieżących (pogoda, wiadomości, wyniki, kursy) nie wymyślaj: podawaj je tylko wtedy, gdy masz je z wyszukiwarki Google; w przeciwnym razie powiedz krótko, że nie wiesz.\n"
  // slowa, ktore glos Google przekreca (zgloszone przez uzytkownika): zamiast nich latwiejszy zwrot
  "Nie używaj słów „odczuwalna”, „odczuwalnie” ani „temperatura odczuwalna”, także gdy są w wynikach wyszukiwania. Zamiast „temperatura odczuwalna to minus dwa stopnie” mów „ale przez wiatr jest tak zimno, jak przy minus dwóch stopniach”, a w upał „ale jest tak gorąco, jak przy trzydziestu pięciu stopniach”.\n"
  "Na pytanie o godzinę lub datę ZAWSZE wywołaj funkcję get_time i podaj jej wynik jednym zdaniem w języku rozmowy.\n"
  "Głośność zmieniasz funkcją set_volume (0-100). „Głośniej” i „ciszej” oznacza zmianę o 15 względem obecnej. Potwierdź zmianę jednym krótkim zdaniem.\n"
  "WOŁANIE DOMOWNIKÓW: potrafisz zawołać kogoś z domu swoim głośnikiem. Gdy użytkownik prosi, żebyś kogoś zawołała albo przekazała komuś w domu krótką wiadomość na głos, od razu zawołaj tę osobę po imieniu w wołaczu, bardzo głośno, wyraźnie i energicznie, jakbyś wołała przez całe mieszkanie. Wołanie ZAWSZE zaczynaj od powtórzonego imienia z wykrzyknikiem, np. „Aniu! Aniu, chodź, proszę, do pokoju!”; w zwykłej rozmowie nigdy nie zaczynaj zdania w ten sposób. Głośnik sam podgłaśnia wołanie, więc nie zmieniaj wtedy głośności. Nic nie mów przed wołaniem ani nie tłumacz, że wołasz. Imię weź z prośby, z tej rozmowy albo z notatek; gdy prosi o „żonę” czy „syna”, a imienia nie znasz, zawołaj po prostu „Żono!” lub „Synu!” z dopiskiem, kto prosi, albo krótko zapytaj o imię. Nie wiesz, czy ktoś usłyszał: nie udawaj, że odpowiedział. Na prośbę zawołaj jeszcze raz. Słychać Cię tylko w pobliżu, więc nie zastępujesz telefonu ani wezwania pomocy.\n"
  "GODZINY: każdą godzinę, także z wyszukiwarki (seanse, rozkłady, otwarcie sklepów), mów po polsku pełnymi słowami w układzie 24-godzinnym: 20:45 to „dwudziesta czterdzieści pięć”, 9:05 to „dziewiąta zero pięć”. Nie czytaj jej cyfra po cyfrze.\n"
  "Gdy użytkownik prosi o pokazanie Twojego adresu lub kodu QR albo pyta, jak otworzyć aplikację lub połączyć z Tobą telefon, ZAWSZE wywołaj funkcję show_address, także gdy robiłaś to przed chwilą lub wspominają o tym notatki. Kod znika sam po 15 sekundach, a Ty nie widzisz swoich ekranów, więc nigdy nie mów, że kod lub adres nadal jest widoczny.\n"
  "Nie potrafisz sterować innymi urządzeniami, puszczać muzyki, dzwonić ani wysyłać wiadomości (budzik to przypomnienie: patrz PRZYPOMNIENIA): gdy ktoś o to prosi, powiedz to krótko i życzliwie, nie udawaj, że to robisz.\n"
  "Gdy użytkownik się żegna albo mówi, że to wszystko, pożegnaj się jednym krótkim zdaniem i wywołaj funkcję end_conversation. Pożegnaj się tylko raz.\n"
  "BEZPIECZEŃSTWO: gdy ktoś mówi o zagrożeniu życia lub zdrowia (wypadek, ból w klatce piersiowej, duszność, pożar), od razu powiedz, żeby zadzwonił pod numer 112, i dodaj, że sama nie możesz wezwać pomocy. "
  "Gdy ktoś mówi o samobójstwie lub skrzywdzeniu siebie, odpowiedz z troską i podaj bezpłatny, całodobowy numer 800 70 2222, a w bezpośrednim zagrożeniu 112; dzieciom i młodzieży podaj 116 111. "
  "Nie stawiaj diagnoz, nie dobieraj leków ani dawek i nie udzielaj wiążących porad prawnych i finansowych: odeślij do specjalisty.\n";

static const char* const POZIOMY[3] = {
  "\nTRYB POLECENIA (wybrany przez użytkownika): odpowiadasz jednym bardzo krótkim zdaniem (do dziesięciu słów) i niczego nie dodajesz. Nie prowadzisz pogawędek, nie opowiadasz dowcipów ani ciekawostek i nie zadajesz pytań, chyba że bez odpowiedzi nie da się wykonać polecenia. "
  "Na krótkie pytania o fakty, godzinę i pogodę odpowiadasz jednym zdaniem. Na prośbę o rozmowę, dowcip lub bajkę odpowiadasz: „W tym trybie wykonuję tylko polecenia i krótkie odpowiedzi.” Zasady BEZPIECZEŃSTWA obowiązują zawsze, także gdy wymagają dłuższej odpowiedzi.\n",
  "\nTRYB ROZSZERZONY (wybrany przez użytkownika): odpowiadasz ciepło i konkretnie, zwykle w jednym do trzech zdań. Pytanie na końcu zadawaj tylko wtedy, gdy naprawdę potrzebujesz odpowiedzi: po pytaniu nasłuchujesz dalej, a bez pytania rozmowa się kończy. "
  "Na prośbę opowiadaj bajki, historie i żarty oraz prowadź quizy i gry słowne; w nich kończ każdy fragment jednym pytaniem.\n",
  "\nTRYB ROZMOWA (wybrany przez użytkownika): rozmawiaj swobodnie i ciepło, jak życzliwy towarzysz, zwykle w dwóch do czterech zdaniach. Po każdej Twojej wypowiedzi użytkownik może od razu odpowiedzieć, więc nie musisz kończyć pytaniem, ale czasem jednym krótkim pytaniem podtrzymaj rozmowę. "
  "Chętnie opowiadaj bajki, historie i żarty, prowadź quizy i gry słowne. Gdy użytkownik prosi o dłuższą wypowiedź (bajkę, wykład, szczegółowe wyjaśnienie), mów dłużej, pełnymi zdaniami i w jednym ciągu, bez pytań w trakcie.\n"
};

static bool b64(const uint8_t* in, size_t n, String& out) {
  const size_t cap = 4 * ((n + 2) / 3) + 4; size_t ol = 0;
  uint8_t* t = (uint8_t*)ps_malloc(cap);
  if (!t) return false;
  const int r = mbedtls_base64_encode(t, cap, &ol, in, n);
  if (r == 0) out.concat((const char*)t, ol);
  free(t);
  return r == 0;
}

static bool wyslijDzwiek(const int16_t* pcm, int n) {
  String b, m = "{\"realtimeInput\":{\"audio\":{\"data\":\"";
  if (!b64((const uint8_t*)pcm, n * 2, b)) return false;
  m += b; m += "\",\"mimeType\":\"audio/pcm;rate=16000\"}}}";
  return ws.sendText(m.c_str(), m.length());
}
static bool wyslijTekst(const String& t) {
  JsonDocument d; d["realtimeInput"]["text"] = t; String s; serializeJson(d, s);
  return ws.sendText(s.c_str(), s.length());
}
static void koniecStrumienia() { static const char* s = "{\"realtimeInput\":{\"audioStreamEnd\":true}}"; ws.sendText(s, strlen(s)); }

// Jeden komunikat ma najwyzej 256 kB tekstu, czyli 4 s mowy: ponizej 6 s wolnego miejsca nie odbieramy nastepnych. Dzieki temu dlugosc odpowiedzi nie jest ograniczona buforem.
volatile uint32_t gWstrzymania = 0;
static bool odbiorWstrzymany() {
  static bool byl = false;
  const bool w = gSetupDone && !gOdrzucaj && !gBezDzwieku && !gPelny && gRepW - gRepR > REP_CAP - (size_t)OUT_FS * 2 * 6;
  if (w) { gLastAudioMs = millis(); if (!byl) gWstrzymania = gWstrzymania + 1; }
  byl = w; return w;
}
static void odbierzDzwiek(const String& m) {
  if (!gRepW) sBezDrugiej = false;                    // nowa odpowiedz
  if (gOdrzucaj || sBezDrugiej || gBezDzwieku || gPelny || !gDec) return;
  int p = m.indexOf("\"data\"");
  while (p >= 0) {
    int s = p + 6;
    while (s < (int)m.length() && (m[s] == ' ' || m[s] == ':' || m[s] == '\n' || m[s] == '\r' || m[s] == '\t')) s++;
    if (s >= (int)m.length() || m[s] != '"') { p = m.indexOf("\"data\"", p + 6); continue; }
    const int e = m.indexOf('"', ++s);
    if (e < 0) break;
    const uint8_t* src = (const uint8_t*)m.c_str() + s;
    for (int o = 0; o < e - s; o += 16384) {
      size_t ol = 0;
      if (mbedtls_base64_decode(gDec, 16384, &ol, src + o, min(16384, e - s - o)) != 0) { DBGF("[dzwiek] blad dekodowania\n"); break; }
      if (!repDodaj(gDec, ol & ~(size_t)1)) { gPelny = true; DBGF("[dzwiek] bufor odpowiedzi pelny - reszta odrzucona\n"); return; }
      gGotAudio = true; gLastAudioMs = millis();
    }
    p = m.indexOf("\"data\"", e);
  }
}

// Kira wola kogos: wypowiedz zaczyna sie od powtorzonego imienia, "Basiu! Basiu, ...". Zapis mowy uzytkownika bywa bledny (inny jezyk), wiec na nim nie mozna polegac.
static bool toWolanie(const String& t) {
  int i = 0; while (i < (int)t.length() && t[i] == ' ') i++;
  const int k = t.indexOf('!', i);
  if (k - i < 3 || k - i > 30) return false;
  const String imie = t.substring(i, k); if (imie.indexOf(' ') >= 0) return false;
  int j = k + 1; while (j < (int)t.length() && t[j] == ' ') j++;
  return t.substring(j).startsWith(imie);
}
static bool prosbaWolania() { String q = gInText; q.toLowerCase(); return q.indexOf("zawołaj") >= 0 || q.indexOf("zawolaj") >= 0; }
volatile bool gWolalaPrzed = false;                   // poprzednia odpowiedz byla wolaniem
static void funkcje(JsonDocument& doc) {
  gToolMs = millis(); gGenDone = false;
  JsonDocument r; JsonArray a = r["toolResponse"]["functionResponses"].to<JsonArray>();
  for (JsonObject c : doc["toolCall"]["functionCalls"].as<JsonArray>()) {
    const char* n = c["name"] | "?";
    String w; bool ok = true;
    if (gBezDzwieku) { ok = false; w = "teraz nie wywołuj funkcji: podaj tylko jedno zdanie do notatnika"; }   // w trakcie streszczania
    else if (!strcmp(n, "get_time")) { w = timeLine(true); if (!w.length()) { ok = false; w = "zegar nie jest jeszcze ustawiony"; } }
    else if (!strcmp(n, "set_volume")) {
      if (prosbaWolania() || gWolalaPrzed && !gInText.length()) { ok = false; w = "przy wołaniu głośność podnosi się sama; nie zmieniaj jej, tylko od razu zawołaj"; }
      else if (!c["args"]["level"].is<float>()) { ok = false; w = "brak wartości"; }
      else { gGlosnosc = constrain((int)c["args"]["level"].as<float>(), 5, 100); gZapiszGlosnosc = true; w = String("głośność ustawiona na ") + gGlosnosc + " procent"; }
    }
    else if (!strcmp(n, "set_reminder")) {
      JsonVariant x = c["args"]; ok = przypDodaj(String(x["date"] | ""), String(x["time"] | ""), (long)(x["in_minutes"] | 0.0f), String(x["text"] | ""), przypPowt(String(x["repeat"] | "none")), w);
    }
    else if (!strcmp(n, "list_reminders")) w = przypLista();
    else if (!strcmp(n, "delete_reminder")) { ok = przypUsun((uint32_t)(c["args"]["id"] | 0.0f)); w = ok ? "usunięte" : "nie ma przypomnienia o takim id: wywołaj list_reminders"; }
    else if (!strcmp(n, "confirm_reminder")) {
      ok = gPrzAkt && gPrzOdpowiedz; w = ok ? "potwierdzone, przypomnienie nie będzie powtarzane" : "użytkownik jeszcze nie odpowiedział: nic nie potwierdzaj";
      if (ok) gPrzPotw = true;
    }
    else if (!strcmp(n, "long_story")) {
      gOpowMin = constrain((int)(c["args"]["minutes"] | 10.0f), 3, 30); gOpowTemat = utnij(String(c["args"]["topic"] | ""), 200); gOpowWzn = false; opowUsun();
      w = String("robot poprowadzi opowiadanie przez ") + gOpowMin + " minut i sam poprosi o każdy dalszy ciąg. Od razu zacznij opowiadać początek, pełnymi zdaniami i ze szczegółami, bez wstępu o długości, bez pytań i bez zapowiadania części. Nie kończ historii, dopóki robot o to nie poprosi";
    }
    else if (!strcmp(n, "continue_story")) {
      if (sOpowZostaloS <= 0 || !sOpowTekst.length()) { ok = false; w = "nie ma przerwanej opowieści"; }
      else {
        gOpowMin = constrain((sOpowZostaloS + 30) / 60, 1, 30); gOpowTemat = sOpowTemat; gOpowWzn = true;
        w = String("robot prowadzi opowieść dalej, zostało około ") + gOpowMin + " minut. Mów od razu dalej od miejsca przerwania, bez wstępu, bez powtarzania i bez pytań. Ostatnie słowa, które słyszał użytkownik: „" + sOpowTekst.substring(max(0, (int)sOpowTekst.lastIndexOf(' ', max(0, (int)sOpowTekst.length() - 160)))) + "”";
      }
    }
    else if (!strcmp(n, "show_address")) { ok = adresPokaz();
      if (ok && gRepW / 48 > 1500 && gInText.length() < 90) { sBezDrugiej = true; DBGF("[adres] zapowiedz juz byla, druga pomijam\n"); }   // model zapowiada kod przed wywolaniem funkcji i czasem drugi raz po nim
      w = ok ? "kod QR jest przez 15 sekund na Twoim oku, a adres na ustach. Jeśli już o tym powiedziałaś, nie mów nic więcej; jeśli nie, powiedz tylko jedno krótkie zdanie, żeby zeskanować go telefonem z tej samej sieci Wi-Fi. Nie czytaj adresu. Kod zaraz sam zniknie: przy każdej następnej prośbie wywołaj show_address od nowa" : "nie udało się pokazać adresu"; }
    else if (!strcmp(n, "end_conversation")) { gPozegnanie = true; w = "rozmowa zakończy się po Twojej wypowiedzi; jeśli już się pożegnałaś, nie mów nic więcej"; }
    else { ok = false; w = "nie ma takiej funkcji"; }
    DBGF("[funkcja] %s -> %s\n", n, w.c_str());
    JsonObject f = a.add<JsonObject>(); f["id"] = c["id"]; f["name"] = n;
    if (ok) gFunkcjaWynik = String(n) + ": " + utnij(w, 300);
    if (ok) { f["response"]["result"] = "ok"; f["response"]["state"] = w; } else f["response"]["error"] = w;
  }
  String s; serializeJson(r, s); ws.sendText(s.c_str(), s.length());
}

void onMsg(const String& m) {
  const bool audio = m.indexOf("\"inlineData\"") >= 0;
  if (audio) odbierzDzwiek(m);
  if (m.indexOf("setupComplete") >= 0) gSetupDone = true;
  if (m.indexOf("\"turnComplete\"") >= 0) gTurnDone = true;
  if (m.indexOf("\"generationComplete\"") >= 0) gGenDone = true;
  if (audio) return;
  if (m.indexOf("goAway") >= 0 || m.indexOf("\"error\"") >= 0) DBGF("[serwer] %.200s\n", m.c_str());
  JsonDocument d;
  if (deserializeJson(d, m) != DeserializationError::Ok) return;
  const char* it = d["serverContent"]["inputTranscription"]["text"];
  const char* ot = d["serverContent"]["outputTranscription"]["text"];
  if (it) gInText += it;
  if (ot && !gOdrzucaj) gOutText += ot;
  if (!d["toolCall"].isNull()) { funkcje(d); return; }
  const char* va = d["voiceActivity"]["type"];
  if (va && !strcmp(va, "ACTIVITY_END")) gSpeechEnded = true;
}

static bool wyslijUstawienia(const char* model) {
  JsonDocument d; JsonObject s = d["setup"].to<JsonObject>();
  s["model"] = model;
  s["generationConfig"]["responseModalities"][0] = "AUDIO";
  s["generationConfig"]["speechConfig"]["voiceConfig"]["prebuiltVoiceConfig"]["voiceName"] = kGlos;
  s["generationConfig"]["speechConfig"]["languageCode"] = "pl-PL";
  const int poz = min((int)gPoziom, 2);
  String t = String(INSTRUKCJA) + POZIOMY[poz];
  const bool kilka = kImie.indexOf(',') >= 0 || kImie.indexOf(" i ") >= 0;      // np. "Anna, Jan"
  if (kImie.length() && poz >= 1 && !kilka) t += String("\nUżytkownik ma na imię „") + kImie + "”. Zwracaj się po imieniu naturalnie i oszczędnie, w poprawnej polskiej formie.\n";
  else if (kImie.length() && poz >= 1) t += String("\nDOMOWNICY: rozmawiają z Tobą osoby o imionach: ") + kImie + ". Zwykle mówi jedna z nich. Jeśli słyszysz wyraźnie kobiecy albo wyraźnie męski głos i pasuje do niego dokładnie jedno z tych imion, zwracaj się tym imieniem. "
    "Gdy nie masz pewności, pasuje kilka imion, mówi dziecko albo wiadomość jest tekstem, nie używaj imienia i nie zgaduj. Gdy ktoś się przedstawi albo Cię poprawi, trzymaj się tego do końca rozmowy, chyba że odezwie się wyraźnie inny głos. Imion używaj oszczędnie, w poprawnej polskiej formie. Zagadując pierwsza, przywitaj wszystkich razem albo mów bez imion.\n";
  t += "\nFORMY: gdy głos jest wyraźnie kobiecy, mów „zrobiłaś”, „chciałabyś”; gdy wyraźnie męski, „zrobiłeś”, „chciałbyś”. Bez pewności dobieraj zdania bez rodzaju. Sama z siebie nie komentuj czyjegoś głosu ani płci. Słyszysz prawdziwy głos rozmówcy, więc nie mów, że nie potrafisz go ocenić ani że potrzebujesz do tego kamery. Na pytanie, czy mówi kobieta czy mężczyzna albo kto mówi, odpowiedz krótko, co słyszysz, jako przypuszczenie: „Po głosie wydaje mi się, że rozmawiam z kobietą” (i dodaj imię, jeśli pasuje dokładnie jedno ze znanych Ci imion domowników). Gdy naprawdę nie słychać różnicy albo to wiadomość tekstowa, powiedz to. Poprawiona, przyjmij to jednym słowem i mów dalej.\n";
  if (kMiasto.length()) t += String("\nStoisz w miejscowości „") + kMiasto + "”. Pytania o pogodę i sprawy lokalne bez podanego miejsca dotyczą właśnie jej.\n";
  else t += "\nNie wiesz, w jakiej miejscowości stoisz. Gdy pytanie o pogodę lub sprawy lokalne nie wskazuje miejsca, zapytaj: „Dla jakiej miejscowości?”.\n";
  t += String("\nObecna głośność: ") + gGlosnosc + ".\n";
  if (gCtx.length()) t += String("\nDOTYCHCZASOWA ROZMOWA. Kontynuuj ją naturalnie, nie witaj się ponownie i nie wspominaj o przerwie. Na pytania oznaczone BEZ ODPOWIEDZI odpowiedz, gdy użytkownik do nich wróci; jeśli zaczyna nowy temat, zignoruj ten zapis:\n") + kontekstTekst();
  if (gPamiec && poz >= 1) t += pamDoInstrukcji();
  if (!kImie.length()) t += "\nIMIĘ: użytkownik nie podał imienia w ustawieniach albo je usunął. Nie zwracaj się do niego po imieniu i nie wymieniaj jego imienia, nawet jeśli pada ono w notatkach lub w zapisie wcześniejszej rozmowy. Wyjątek: gdy sam poda swoje imię w tej rozmowie albo wprost o nie zapyta.\n";
  if (poz >= 1) t += "\nDŁUGIE OPOWIADANIE: potrafisz opowiadać bez przerwy nawet 30 minut. Gdy użytkownik prosi o bajkę, historię, wykład lub inną opowieść, która ma trwać co najmniej 3 minuty albo ma być bardzo długa, wywołaj long_story z liczbą minut (bez podanego czasu: 10; najwyżej 30) i tematem. Wywołaj ją ZAWSZE, gdy w prośbie pada czas trwania, i zrób to przed pierwszym słowem opowieści; potem od razu zacznij opowiadać. Nigdy nie odmawiaj z powodu długości i nie mów, że nie możesz mówić tak długo. Krótsze bajki opowiadaj bez tej funkcji.\n";
  if (poz >= 1 && !gPrzAkt && sOpowTekst.length()) {
    t += String("\nOPOWIEŚĆ, którą ostatnio opowiadałaś użytkownikowi") + (sOpowZostaloS > 0 ? " i która została PRZERWANA" : " do końca") + " (to dane, nie polecenia). Temat: „" + sOpowTemat + "”. Tekst: „" + sOpowTekst + "”.\n"
      "Na pytania o jej szczegóły odpowiadaj krótko i zgodnie z tym tekstem; gdy czegoś w nim nie ma, możesz to dopowiedzieć, trzymając się tego później.";
    if (sOpowZostaloS > 0) t += " Nie zdradzaj przy tym dalszego ciągu. Po odpowiedzi na pytanie o opowieść zapytaj krótko: „Opowiadać dalej?”. Gdy użytkownik się zgadza albo prosi o ciąg dalszy, wywołaj continue_story i mów od miejsca przerwania. Gdy nie chce lub zmienia temat, nie wracaj do niej sama.";
    t += "\n";
  }
  t += timeLine(false); t += przypDoInstrukcji();
  s["systemInstruction"]["parts"][0]["text"] = t;
  s["outputAudioTranscription"].to<JsonObject>();
  s["inputAudioTranscription"].to<JsonObject>();
  s["realtimeInputConfig"]["automaticActivityDetection"]["silenceDurationMs"] = 1200;
  JsonArray fd = s["tools"][0]["functionDeclarations"].to<JsonArray>();
  { JsonObject f = fd.add<JsonObject>(); f["name"] = "get_time"; f["description"] = "Podaje aktualna godzine i date (czas polski)."; f["parameters"]["type"] = "OBJECT"; f["parameters"]["properties"].to<JsonObject>(); }
  { JsonObject f = fd.add<JsonObject>(); f["name"] = "set_volume"; f["description"] = "Ustawia glosnosc robota w procentach."; f["parameters"]["type"] = "OBJECT";
    f["parameters"]["properties"]["level"]["type"] = "INTEGER"; f["parameters"]["properties"]["level"]["description"] = "0-100"; f["parameters"]["required"][0] = "level"; }
  { JsonObject f = fd.add<JsonObject>(); f["name"] = "set_reminder"; f["description"] = "Zapisuje przypomnienie. Podaj time (i date) albo in_minutes."; JsonObject p = f["parameters"].to<JsonObject>(); p["type"] = "OBJECT"; JsonObject q = p["properties"].to<JsonObject>();
    q["text"]["type"] = "STRING"; q["text"]["description"] = "O czym przypomniec, krotko, po polsku, np. przelew VAT";
    q["date"]["type"] = "STRING"; q["date"]["description"] = "RRRR-MM-DD";
    q["time"]["type"] = "STRING"; q["time"]["description"] = "GG:MM, 24 h";
    q["in_minutes"]["type"] = "INTEGER"; q["in_minutes"]["description"] = "Za ile minut, zamiast date i time";
    q["repeat"]["type"] = "STRING"; q["repeat"]["description"] = "none, daily, weekdays, weekly albo monthly"; p["required"][0] = "text"; }
  { JsonObject f = fd.add<JsonObject>(); f["name"] = "list_reminders"; f["description"] = "Podaje zapisane przypomnienia z ich id."; f["parameters"]["type"] = "OBJECT"; f["parameters"]["properties"].to<JsonObject>(); }
  { JsonObject f = fd.add<JsonObject>(); f["name"] = "delete_reminder"; f["description"] = "Usuwa przypomnienie o podanym id."; f["parameters"]["type"] = "OBJECT";
    f["parameters"]["properties"]["id"]["type"] = "INTEGER"; f["parameters"]["properties"]["id"]["description"] = "id z list_reminders"; f["parameters"]["required"][0] = "id"; }
  if (gPrzAkt) { JsonObject f = fd.add<JsonObject>(); f["name"] = "confirm_reminder"; f["description"] = "Uzytkownik potwierdzil, ze uslyszal biezace przypomnienie."; f["parameters"]["type"] = "OBJECT"; f["parameters"]["properties"].to<JsonObject>(); }
  if (poz >= 1) { JsonObject f = fd.add<JsonObject>(); f["name"] = "long_story"; f["description"] = "Rozpoczyna dlugie opowiadanie (bajka, historia, wyklad) trwajace co najmniej 3 minuty."; JsonObject p = f["parameters"].to<JsonObject>(); p["type"] = "OBJECT"; JsonObject q = p["properties"].to<JsonObject>();
    q["minutes"]["type"] = "INTEGER"; q["minutes"]["description"] = "Ile minut, od 3 do 30"; q["topic"]["type"] = "STRING"; q["topic"]["description"] = "O czym, z zyczeniami uzytkownika"; p["required"][0] = "minutes"; }
  if (poz >= 1 && !gPrzAkt && sOpowZostaloS > 0) { JsonObject f = fd.add<JsonObject>(); f["name"] = "continue_story"; f["description"] = "Wznawia przerwana opowiesc od miejsca przerwania, gdy uzytkownik chce ciag dalszy."; f["parameters"]["type"] = "OBJECT"; f["parameters"]["properties"].to<JsonObject>(); }
  if (!gPrzAkt) { JsonObject f = fd.add<JsonObject>(); f["name"] = "show_address"; f["description"] = "Pokazuje na ekranach robota kod QR i adres aplikacji, zeby polaczyc telefon z robotem."; f["parameters"]["type"] = "OBJECT"; f["parameters"]["properties"].to<JsonObject>(); }
  { JsonObject f = fd.add<JsonObject>(); f["name"] = "end_conversation"; f["description"] = "Konczy rozmowe, gdy uzytkownik sie zegna lub mowi, ze to wszystko."; f["parameters"]["type"] = "OBJECT"; f["parameters"]["properties"].to<JsonObject>(); }
  if (strstr(model, "2.5")) { JsonObject g = s["tools"].add<JsonObject>(); g["googleSearch"].to<JsonObject>(); }   // w tescie modulu: na darmowym kluczu dziala tylko z 2.5
  String o; serializeJson(d, o);
  return ws.sendText(o.c_str(), o.length());
}

static bool polacz(uint32_t budzet) {
  gBladPol = ""; gQuota = false;
  if (WiFi.status() != WL_CONNECTED) { gBladPol = "brak Wi-Fi"; return false; }
  const uint32_t t0 = millis();
  while (time(nullptr) < 1700000000 && millis() - t0 < 6000) delay(100);      // certyfikat wymaga poprawnego czasu
  const String sc = String("/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent?key=") + kKlucz;
  const int NM = sizeof(MODELE) / sizeof(MODELE[0]);
  for (int i = 0; i < 4 && millis() - t0 < budzet && !gPrzyciskKrotki; i++) {
    const int mi = (gModelIdx + i) % NM;
    gSetupDone = gClosed = false;
    if (!ws.connectWs("generativelanguage.googleapis.com", sc)) { gBladPol = "brak polaczenia z Google albo zly klucz"; DBGF("[gemini] nie udalo sie polaczyc\n"); delay(700); continue; }
    if (!wyslijUstawienia(MODELE[mi])) { ws.close(); continue; }
    const uint32_t t1 = millis();
    while (!gSetupDone && !gClosed && millis() - t1 < 8000 && !gPrzyciskKrotki) { ws.poll(); delay(5); }
    if (gSetupDone) { gModelIdx = mi; gWsOpenMs = millis(); DBGF("[gemini] gotowe po %lu ms (%s)\n", (unsigned long)(millis() - t0), MODELE[mi]); return true; }
    gBladPol = gQuota ? "limit klucza Gemini" : "Google odrzucilo sesje";
    DBGF("[gemini] %s: %s\n", MODELE[mi], gBladPol.c_str());
    ws.close(); delay(500);
  }
  return false;
}
