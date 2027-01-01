// SPDX-FileCopyrightText: 2026-2027 olo2000pm
// SPDX-License-Identifier: GPL-3.0-or-later
// Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
// Twarz robota: dwoje oczu i usta na trzech ekranach GC9A01 (240x240).
// Rysowanie proceduralne wiersz po wierszu; wysylane sa tylko wiersze, ktore sie zmienily.
#pragma once
#pragma GCC push_options
#pragma GCC optimize ("O3")
#include <driver/spi_master.h>
#include <driver/gpio.h>
#include "piny.h"
#include "zegar_obrazy.h"

enum Mina : uint8_t { M_START, M_SPOKOJ, M_SLUCHA, M_MYSLI, M_MOWI, M_RADOSC, M_SMUTEK, M_ZDZIWIENIE, M_SEN, M_USTAWIENIA, M_CZARNY, M_OCZKO, M_CZULOSC, M_WSTYD, M_ZLOSC };   // M_CZARNY: uspiona, na ekranach zegar (albo czern, gdy czas nieznany)
struct SlowoMiny { const char* s; Mina m; };          // slowo w wypowiedzi -> mina (uzywane w robot_kira.ino)

volatile Mina gMina = M_START;          // mina podstawowa (stan robota)
volatile Mina gEmocja = M_SPOKOJ;       // chwilowa emocja w trakcie mowienia (M_SPOKOJ = brak)
volatile float gUstaPoziom = 0;         // 0..1 glosnosc aktualnie granego dzwieku (z zadania odtwarzania)
volatile float gMikPoziom = 0;          // 0..1 glosnosc z mikrofonu (reakcja oczu podczas sluchania)
volatile uint32_t gTwarzFps = 0;
volatile uint32_t gTwarzMaxMs = 0;      // najdluzsza klatka od ostatniego odczytu (diagnoza plynnosci)

volatile int gSpiMhz = 20;              // zegar ekranow; 40 MHz na kablach gubilo wiersze (v0.6). Zmiana w locie: polecenie "s 10..40"
volatile int gSila = 1;                 // sila wyjsc SCK/SDA/DC 0..3 (domyslna ukladu = 2): lagodniejsze zbocza = mniej odbic na kablach. Polecenie "n 0..3"
volatile bool gTestKresek = false;      // polecenie "k": ciagle mruganie BEZ odswiezania, zgubione wiersze zostaja widoczne
volatile bool gEkranyReset = false;     // polecenie "o": pelny reset i ponowne uruchomienie ekranow

#define EKR 240
#define PAS 20                          // wierszy w jednym buforze DMA
// "ekran" = maska: 1 = lewe oko, 2 = prawe oko, 3 = oba oczy naraz (te same dane, oba CS w stanie niskim), 4 = usta
static spi_device_handle_t sSpi[2];     // 0 = magistrala oczu, 1 = ust; CS sterowany recznie
static uint16_t* sPas[2] = { nullptr, nullptr };   // dwa bufory DMA: jeden sie wysyla, drugi jest rysowany
static spi_transaction_t sTr[2];
static uint32_t sHash[3][EKR];
static int sWToku = 0;

static void ekrCS(int e, int v) {
  if (e & 1) gpio_set_level((gpio_num_t)CS_LEWE, v);
  if (e & 2) gpio_set_level((gpio_num_t)CS_PRAWE, v);
  if (e & 4) gpio_set_level((gpio_num_t)USTA_CS, v);
}
static inline spi_device_handle_t spiDla(int e) { return sSpi[e == 4]; }
static inline gpio_num_t dcDla(int e) { return (gpio_num_t)(e == 4 ? USTA_DC : OCZY_DC); }

// ---------------------------------------------------------------- sterownik GC9A01
static void ekrBajty(int e, const uint8_t* d, size_t n) {
  while (n) {
    const size_t k = n > 4 ? 4 : n;
    spi_transaction_t t = {};
    t.length = k * 8; t.flags = SPI_TRANS_USE_TXDATA; memcpy(t.tx_data, d, k);
    spi_device_polling_transmit(spiDla(e), &t);
    d += k; n -= k;
  }
}
static void ekrKom(int e, uint8_t c, const uint8_t* d = nullptr, size_t n = 0) {   // CS musi byc juz niski
  gpio_set_level(dcDla(e), 0); ekrBajty(e, &c, 1); gpio_set_level(dcDla(e), 1);
  if (n) ekrBajty(e, d, n);
}
static void ekrCzekaj(int e, int ile = 0) {   // az w kolejce zostanie najwyzej "ile" pasow
  spi_transaction_t* r;
  while (sWToku > ile) { spi_device_get_trans_result(spiDla(e), &r, portMAX_DELAY); sWToku--; }
}
static void ekrPas(int e, int b, int px) {
  sTr[b] = {}; sTr[b].length = px * 16; sTr[b].tx_buffer = sPas[b];
  spi_device_queue_trans(spiDla(e), &sTr[b], portMAX_DELAY); sWToku++;
}

// {komenda, liczba danych, dane...}; sekwencja producenta dla paneli 1,28"
static const uint8_t GC_INIT[] = {
  0xFE, 0, 0xEF, 0, 0xEB, 1, 0x14, 0x84, 1, 0x60, 0x85, 1, 0xFF, 0x86, 1, 0xFF, 0x87, 1, 0xFF, 0x8E, 1, 0xFF, 0x8F, 1, 0xFF,
  0x88, 1, 0x0A, 0x89, 1, 0x23, 0x8A, 1, 0x00, 0x8B, 1, 0x80, 0x8C, 1, 0x01, 0x8D, 1, 0x03,
  0x90, 4, 0x08, 0x08, 0x08, 0x08, 0xFF, 3, 0x60, 0x01, 0x04, 0xC3, 1, 0x13, 0xC4, 1, 0x13, 0xC9, 1, 0x30, 0xBE, 1, 0x11,
  0xE1, 2, 0x10, 0x0E, 0xDF, 3, 0x21, 0x0C, 0x02,
  0xF0, 6, 0x45, 0x09, 0x08, 0x08, 0x26, 0x2A, 0xF1, 6, 0x43, 0x70, 0x72, 0x36, 0x37, 0x6F,
  0xF2, 6, 0x45, 0x09, 0x08, 0x08, 0x26, 0x2A, 0xF3, 6, 0x43, 0x70, 0x72, 0x36, 0x37, 0x6F,
  0xED, 2, 0x1B, 0x0B, 0xAE, 1, 0x77, 0xCD, 1, 0x63,
  0x70, 9, 0x07, 0x07, 0x04, 0x0E, 0x0F, 0x09, 0x07, 0x08, 0x03, 0xE8, 1, 0x34,
  0x60, 8, 0x38, 0x0B, 0x6D, 0x6D, 0x39, 0xF0, 0x6D, 0x6D, 0x61, 8, 0x38, 0xF4, 0x6D, 0x6D, 0x38, 0xF7, 0x6D, 0x6D,
  0x62, 12, 0x38, 0x0D, 0x71, 0xED, 0x70, 0x70, 0x38, 0x0F, 0x71, 0xEF, 0x70, 0x70,
  0x63, 12, 0x38, 0x11, 0x71, 0xF1, 0x70, 0x70, 0x38, 0x13, 0x71, 0xF3, 0x70, 0x70,
  0x64, 7, 0x28, 0x29, 0xF1, 0x01, 0xF1, 0x00, 0x07,
  0x66, 10, 0x3C, 0x00, 0xCD, 0x67, 0x45, 0x45, 0x10, 0x00, 0x00, 0x00,
  0x67, 10, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x01, 0x54, 0x10, 0x32, 0x98,
  0x74, 7, 0x10, 0x45, 0x80, 0x00, 0x00, 0x4E, 0x00, 0x98, 2, 0x3E, 0x07, 0x99, 2, 0x3E, 0x07,
  0x36, 1, 0x48,      // MADCTL: MX + BGR (piny modulu na dole)
  0x3A, 1, 0x55,      // 16 bitow na piksel
  0x35, 0, 0x21, 0    // TE, inwersja (panel IPS)
};

static void ekrOkno(int e, int y0, int y1) {   // pelna szerokosc, wiersze y0..y1; trzeba wyslac DOKLADNIE tyle danych (przerwane okno zostawialo kreski, v0.9.4)
  const uint8_t c[4] = { 0, 0, 0, EKR - 1 };
  const uint8_t r[4] = { 0, (uint8_t)y0, 0, (uint8_t)y1 };
  ekrKom(e, 0x2A, c, 4); ekrKom(e, 0x2B, r, 4); ekrKom(e, 0x2C);
}

// Rejestry, ktorych zgubienie psuje caly obraz: wysylane ponownie co 2 s
static void ekrPrzypomnij() {
  static const uint8_t mad = 0x48, col = 0x55;
  for (int e : { 3, 4 }) { ekrCS(e, 0); ekrKom(e, 0x11); ekrKom(e, 0x13); ekrKom(e, 0x36, &mad, 1); ekrKom(e, 0x3A, &col, 1); ekrKom(e, 0x21); ekrKom(e, 0x29); ekrCS(e, 1); }
}
static bool spiZegar(int mhz) {
  spi_device_interface_config_t d = {};
  d.mode = 0; d.clock_speed_hz = mhz * 1000 * 1000; d.queue_size = 2; d.flags = SPI_DEVICE_NO_DUMMY; d.spics_io_num = -1;
  const spi_host_device_t H[2] = { SPI2_HOST, SPI3_HOST };
  for (int i = 0; i < 2; i++) {
    if (sSpi[i]) { spi_bus_remove_device(sSpi[i]); sSpi[i] = nullptr; }
    if (spi_bus_add_device(H[i], &d, &sSpi[i]) != ESP_OK) return false;
  }
  return true;
}
static void ekrSila() { for (int p : { OCZY_SCK, OCZY_MOSI, OCZY_DC, USTA_SCK, USTA_MOSI, USTA_DC }) gpio_set_drive_capability((gpio_num_t)p, (gpio_drive_cap_t)gSila); }
static void ekrStart();

static bool twarzInit() {
  for (auto& b : sPas) { b = (uint16_t*)heap_caps_calloc(EKR * PAS, 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL); if (!b) return false; }
  for (int p : { CS_LEWE, CS_PRAWE, USTA_CS }) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
  pinMode(OCZY_DC, OUTPUT); pinMode(USTA_DC, OUTPUT); pinMode(TFT_RST, OUTPUT);
  spi_bus_config_t b = {};
  b.miso_io_num = -1; b.quadwp_io_num = -1; b.quadhd_io_num = -1; b.max_transfer_sz = EKR * PAS * 2 + 8;
  b.sclk_io_num = OCZY_SCK; b.mosi_io_num = OCZY_MOSI;
  if (spi_bus_initialize(SPI2_HOST, &b, SPI_DMA_CH_AUTO) != ESP_OK) return false;
  b.sclk_io_num = USTA_SCK; b.mosi_io_num = USTA_MOSI;
  if (spi_bus_initialize(SPI3_HOST, &b, SPI_DMA_CH_AUTO) != ESP_OK) return false;
  if (!spiZegar(gSpiMhz)) return false;
  ekrSila();
  ekrStart();
  return true;
}
static void ekrStart() {
  memset(sPas[0], 0, EKR * PAS * 2);
  digitalWrite(TFT_RST, HIGH); delay(10); digitalWrite(TFT_RST, LOW); delay(20); digitalWrite(TFT_RST, HIGH); delay(130);
  for (int e : { 3, 4 }) {
    ekrCS(e, 0);
    for (size_t i = 0; i < sizeof(GC_INIT);) { const uint8_t c = GC_INIT[i], n = GC_INIT[i + 1]; ekrKom(e, c, GC_INIT + i + 2, n); i += 2 + n; }
    ekrKom(e, 0x11);
    ekrCS(e, 1);
  }
  delay(130);
  for (int e : { 3, 4 }) {                      // czarne tlo przed wlaczeniem obrazu (bez blysku smieci)
    ekrCS(e, 0); ekrOkno(e, 0, EKR - 1);
    for (int y = 0; y < EKR; y += PAS) { ekrPas(e, 0, EKR * PAS); ekrCzekaj(e); }
    ekrKom(e, 0x29);
    ekrCS(e, 1);
  }
  memset(sHash, 0xFF, sizeof(sHash));
}

// ---------------------------------------------------------------- rysowanie
static constexpr uint16_t K(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
static inline uint16_t miks(uint16_t a, uint16_t b, float f) {   // f = 0: a, 1: b
  if (f <= 0) return a; if (f >= 1) return b;
  const int k = (int)(f * 32);
  uint32_t x = (a | ((uint32_t)a << 16)) & 0x07E0F81F, y = (b | ((uint32_t)b << 16)) & 0x07E0F81F;
  x = (x + (((y - x) * k) >> 5)) & 0x07E0F81F;
  return (uint16_t)(x | (x >> 16));
}
static void kolo(uint16_t* w, int y, float cx, float cy, float r, uint16_t kol, float rw = 0) {   // jeden wiersz kola z wygladzona krawedzia; rw = promien srodka, ktory i tak bedzie zamalowany
  const float dy = y - cy, ro = r + 0.5f;
  if (r <= 0 || dy >= ro || dy <= -ro) return;
  const float hz = sqrtf(ro * ro - dy * dy);
  const float ri = r - 0.5f, q = ri * ri - dy * dy;
  const float hw = q > 0 ? sqrtf(q) : -1;
  int x0 = (int)ceilf(cx - hz), x1 = (int)floorf(cx + hz);
  if (x0 < 0) x0 = 0; if (x1 > EKR - 1) x1 = EKR - 1;
  int s0 = EKR, s1 = -1;
  if (rw > 1 && dy < rw - 1 && dy > -(rw - 1)) { const float hs = sqrtf((rw - 1) * (rw - 1) - dy * dy); s0 = (int)ceilf(cx - hs); s1 = (int)floorf(cx + hs); }
  for (int x = x0; x <= x1; x++) {
    if (x == s0 && s1 >= s0) { x = s1; continue; }
    const float dx = x - cx;
    if (dx > -hw && dx < hw) w[x] = kol;
    else w[x] = miks(w[x], kol, ro - sqrtf(dx * dx + dy * dy));
  }
}
// powieka: zaslania wszystko NAD linia (gora = true) albo POD linia y = a + b*(x-120)
static void powieka(uint16_t* w, int y, float a, float b, bool gora) {
  const float skraj = fabsf(b) * 120 + 1;
  if (gora ? (y > a + skraj) : (y < a - skraj)) return;
  for (int x = 0; x < EKR; x++) {
    const float l = a + b * (x - 120);
    const float widac = (gora ? (y - l) : (l - y)) + 0.5f;
    if (widac < 1) w[x] = miks(0, w[x], widac);
  }
}
struct Luk { float yc[EKR], gr[EKR]; int x0, x1; float ymin, ymax; };   // wygieta "kreska" o zmiennej grubosci (usta, wesole i spiace oczy)
static void lukLicz(Luk& L, float cx, float cy, float szer, float wygiecie, float grub) {   // wygiecie > 0: srodek nizej (usmiech)
  L.x0 = max(0, (int)(cx - szer)); L.x1 = min(EKR - 1, (int)(cx + szer)); L.ymin = 1e9; L.ymax = -1e9;
  for (int x = L.x0; x <= L.x1; x++) {
    const float u = (x - cx) / szer, k = 1 - u * u;
    const float kk = k > 0 ? k : 0;
    L.yc[x] = cy + wygiecie * (kk - 0.5f);
    L.gr[x] = grub * powf(kk, 0.35f);
    L.ymin = min(L.ymin, L.yc[x] - L.gr[x]); L.ymax = max(L.ymax, L.yc[x] + L.gr[x]);
  }
}
static void lukWiersz(uint16_t* w, int y, const Luk& L, uint16_t kol, float zapas) {
  if (y < L.ymin - zapas - 1 || y > L.ymax + zapas + 1) return;
  for (int x = L.x0; x <= L.x1; x++) {
    const float f = L.gr[x] + zapas - fabsf(y - L.yc[x]) + 0.5f;
    if (f > 0) w[x] = miks(w[x], kol, f);
  }
}

// ---------------------------------------------------------------- parametry miny (plynnie dociagane do celu)
struct Poza {
  float gora, dol, skos;      // powieki: 0 = otwarte, 1 = zamkniete; skos > 0 = zlosc, < 0 = smutek
  float zx, zy, zr;           // zrenica: przesuniecie i promien
  float luk;                  // 1 = oko jako wesoly/spiacy luk zamiast galki
  float lukDol;               // 1 = luk wygiety w dol (sen), 0 = w gore (radosc)
  float uwyg, ugrub, uszer;   // usta
  float rum;                  // rumience na ekranie ust 0..1
};
static Poza sP = { 1, 1, 0, 0, 0, 44, 0, 0, 0, 4, 40, 0 };

static void pozaCel(Poza& c, Mina m, uint32_t ms) {
  c = { 0.10f, 0, 0, 0, 0, 44, 0, 0, 22, 5, 46, 0 };
  switch (m) {
    case M_START:      c.gora = 0.55f; c.dol = 0.25f; c.uwyg = 4; break;
    case M_SPOKOJ:     break;
    case M_SLUCHA:     c.gora = 0; c.zr = 50 + 6 * gMikPoziom; c.zy = -4; c.uwyg = 14; c.uszer = 34; break;
    case M_MYSLI:      c.gora = 0.18f; c.zx = 24 * sinf(ms / 900.0f); c.zy = -26; c.zr = 40; c.uwyg = 0; c.uszer = 22; break;
    case M_MOWI:       c.gora = 0.05f; break;
    case M_RADOSC:     c.luk = 1; c.uwyg = 42; c.uszer = 56; c.ugrub = 8; break;
    case M_SMUTEK:     c.gora = 0.28f; c.skos = -0.30f; c.zy = 14; c.uwyg = -24; c.uszer = 38; break;
    case M_ZDZIWIENIE: c.gora = 0; c.zr = 34; c.uwyg = 0; c.uszer = 17; c.ugrub = 18; break;
    case M_OCZKO:      c.gora = 0.06f; c.uwyg = 38; c.uszer = 52; c.ugrub = 7; break;                                              // prawe oko mruga: twarzTask
    case M_CZULOSC:    c.uwyg = 36; c.uszer = 48; c.ugrub = 7; c.rum = 0.6f; break;                                                // serca zamiast oczu: twarzTask
    case M_WSTYD:      c.gora = 0.27f; c.skos = -0.20f; c.zx = 26; c.zy = 28; c.zr = 40; c.uwyg = 18; c.uszer = 24; c.rum = 1; break;
    case M_ZLOSC:      c.gora = 0.30f; c.skos = 0.34f; c.dol = 0.10f; c.zr = 38; c.zy = 6; c.uwyg = -22; c.uszer = 34; c.ugrub = 6; break;
    case M_CZARNY:
    case M_SEN:        c.luk = 1; c.lukDol = 1; c.uwyg = 8; c.uszer = 26; c.ugrub = 4; break;
    case M_USTAWIENIA: c.zx = 30 * sinf(ms / 500.0f); c.uwyg = 10; c.uszer = 30; break;
  }
}

// Serce: dwa kola i kwadrat obrocony o 45 stopni; r = promien kol, o = poszerzenie na poswiate
static void serceWarstwa(uint16_t* w, int y, float r, float o, uint16_t kol) {
  const float cx = 120, cy = 120 + 0.146f * r, m = 0.7071f * r, R = r + o;
  kolo(w, y, cx - m, cy - m, R, kol); kolo(w, y, cx + m, cy - m, R, kol);
  const float h = 1.4142f * R - fabsf(y - cy) + 0.5f;            // polowa szerokosci kwadratu w tym wierszu
  if (h <= 0) return;
  for (int x = max(0, (int)(cx - h)); x <= min(EKR - 1, (int)(cx + h) + 1); x++) { const float f = h - fabsf(x - cx); if (f > 0) w[x] = miks(w[x], kol, f); }
}
static void serceWiersz(uint16_t* w, int y, float r) {
  serceWarstwa(w, y, r, 9, K(52, 0, 18)); serceWarstwa(w, y, r, 4, K(150, 10, 52)); serceWarstwa(w, y, r, 0, K(255, 62, 104));
  kolo(w, y, 120 - 0.95f * r, 120 - 0.85f * r, r * 0.24f, K(255, 214, 224));
}
static void rumienceWiersz(uint16_t* w, int y, float moc) {
  for (float cx : { 42.0f, 198.0f }) { kolo(w, y, cx, 82, 25, miks(0, K(70, 12, 30), moc)); kolo(w, y, cx, 82, 17, miks(0, K(150, 34, 66), moc)); }
}

static uint16_t sW[EKR] __attribute__((aligned(4)));
static inline float liniaGora(const Poza& p, float mrug) { return 10 + (1 - (1 - p.gora) * (1 - mrug)) * 150; }   // krawedz gornej i dolnej powieki
static inline float liniaDol(const Poza& p, float mrug) { return 230 - (1 - (1 - p.dol) * (1 - mrug)) * 70; }
static void okoWiersz(int y, const Poza& p, float mrug, bool prawe) {
  static const uint16_t BIEL = K(214, 240, 255), JASNY = K(70, 170, 255), CIEMNY = K(4, 14, 40);
  const float cx = 120, cy = 120, R = 92, lg = liniaGora(p, mrug), ld = liniaDol(p, mrug);
  const bool jestG = lg > 11.5f || fabsf(p.skos) > 0.01f, jestD = p.dol > 0.01f || mrug > 0.01f;
  if (jestG && y < lg - fabsf(p.skos) * 120 - 2) return;      // caly wiersz pod powieka: czarny
  if (jestD && y > ld + 2) return;
  kolo(sW, y, cx, cy, R + 14, K(0, 14, 48), R + 8);
  kolo(sW, y, cx, cy, R + 8, K(0, 40, 110), R + 3);
  kolo(sW, y, cx, cy, R + 3, K(16, 96, 220), R);
  kolo(sW, y, cx, cy, R, BIEL);
  const float zx = cx + p.zx, zy = cy + p.zy;
  kolo(sW, y, zx, zy, p.zr + 9, JASNY, p.zr);
  kolo(sW, y, zx, zy, p.zr, CIEMNY);
  kolo(sW, y, zx - p.zr * 0.34f, zy - p.zr * 0.38f, p.zr * 0.27f, K(255, 255, 255));
  kolo(sW, y, zx + p.zr * 0.36f, zy + p.zr * 0.34f, p.zr * 0.12f, JASNY);
  const float sk = prawe ? -p.skos : p.skos;   // skos odbity lustrzanie
  if (jestG) powieka(sW, y, lg, sk, true);
  if (jestD) powieka(sW, y, ld, 0, false);
}

// ---------------------------------------------------------------- zegar po uspieniu: godzina na lewym oku, minuty na prawym, data na ustach
static struct { int h = -1, m = 0, dt = 0, dm = 0, mc = 0; } sZeg;   // h = -1: czas nieznany, ekrany czarne
static bool zegarCzas() {                             // true: zmienila sie minuta, trzeba narysowac wszystko
  const time_t t = time(nullptr); struct tm c; int h = -1;
  if (t > 1700000000) { localtime_r(&t, &c); h = c.tm_hour; }
  if (h == sZeg.h && (h < 0 || (c.tm_min == sZeg.m && c.tm_mday == sZeg.dm))) return false;
  sZeg.h = h; if (h >= 0) { sZeg.m = c.tm_min; sZeg.dt = c.tm_wday; sZeg.dm = c.tm_mday; sZeg.mc = c.tm_mon; }
  return true;
}
static void obrazWiersz(uint16_t* w, int y, const ZObraz& o, int x0, int y0, uint16_t kol) {
  if (y < y0 || y >= y0 + o.h) return;
  const uint8_t* q = o.d + (y - y0) * ((o.w + 1) / 2);
  for (int i = 0; i < o.w; i++) { const int a = i & 1 ? q[i >> 1] & 15 : q[i >> 1] >> 4; if (a && x0 + i >= 0 && x0 + i < EKR) w[x0 + i] = miks(0, kol, a / 15.0f); }
}
static void liczbaWiersz(uint16_t* w, int y, const ZObraz* c, int v, bool dwie, int sy, int odstep, uint16_t kol) {
  const int sz = c[0].w, y0 = sy - c[0].h / 2;
  if (v < 10 && !dwie) { obrazWiersz(w, y, c[v], 120 - sz / 2, y0, kol); return; }
  obrazWiersz(w, y, c[v / 10], 120 - odstep / 2 - sz, y0, kol); obrazWiersz(w, y, c[v % 10], 120 + odstep / 2, y0, kol);
}
static void zegarWiersz(uint16_t* w, int y, int e) {
  if (sZeg.h < 0) return;
  const bool noc = sZeg.h >= 22 || sZeg.h < 7;          // podswietlenia nie da sie przygasic, wiec ciemniejsze sa same cyfry
  const uint16_t jasny = noc ? K(26, 88, 150) : K(70, 170, 255), slaby = noc ? K(20, 66, 115) : K(44, 112, 180);
  if (e == 1) liczbaWiersz(w, y, Z_DUZE, sZeg.h, false, 120, 6, jasny);
  else if (e == 2) liczbaWiersz(w, y, Z_DUZE, sZeg.m, true, 120, 6, jasny);
  else {
    const ZObraz &t = Z_TYG[sZeg.dt], &m = Z_MIES[sZeg.mc];
    obrazWiersz(w, y, t, 120 - t.w / 2, 50, slaby); liczbaWiersz(w, y, Z_DZIEN, sZeg.dm, false, 120, 4, jasny); obrazWiersz(w, y, m, 120 - m.w / 2, 163, slaby);
  }
}

// ---------------------------------------------------------------- adres aplikacji: kod QR na lewym oku, prawe oko na niego patrzy, cyfry na ustach (wypelnia adres.h)
volatile uint32_t gAdresDo = 0;                      // do kiedy pokazywac (0 = nie)
static uint32_t sQr[31]; static volatile int sQrN = 0; static char sAdr[2][10];
static bool sAdrWid = false;
static void adresWiersz(uint16_t* w, int y, int e) {
  if (e == 1) {
    kolo(w, y, 120, 120, 119, K(255, 255, 255));
    const int n = sQrN, k = 5, o = 120 - n * k / 2, r = y - o;
    if (r >= 0 && r < n * k) for (int x = 0; x < n * k; x++) if (sQr[r / k] >> (x / k) & 1) w[o + x] = 0;
  } else if (e == 2) { static const Poza P = { 0.05f, 0, 0, -36, 0, 44, 0, 0, 0, 0, 0, 0 }; okoWiersz(y, P, 0, true); }
  else for (int i = 0; i < 2; i++) {                 // cyfry z zegara pomniejszone dwa razy
    const int y0 = i ? 126 : 85, r = y - y0; if (r < 0 || r >= 29) continue;
    int sz = 0; for (const char* c = sAdr[i]; *c; c++) sz += *c == '.' ? 11 : 28;
    int x0 = 120 - sz / 2;
    for (const char* c = sAdr[i]; *c; c++) {
      if (*c == '.') { kolo(w, y, x0 + 5, y0 + 25, 3, K(70, 170, 255)); x0 += 11; continue; }
      const ZObraz& g = Z_DZIEN[*c - '0']; const int lb = (g.w + 1) / 2;
      for (int x = 0; x < 28; x++) {
        int s = 0;
        for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) { const int a = 2 * x + dx, b = 2 * r + dy; if (a < g.w && b < g.h) { const uint8_t v = g.d[b * lb + a / 2]; s += a & 1 ? v & 15 : v >> 4; } }
        if (s && x0 + x >= 0 && x0 + x < EKR) w[x0 + x] = miks(w[x0 + x], K(70, 170, 255), s / 60.0f);
      }
      x0 += 28;
    }
  }
}

static float sSerce = 0;                             // > 0: zamiast oczu serca o tym promieniu
static void rysujEkran(int e, const Poza& p, float mrug, const Luk* okoLuk, const Luk& usta, bool czarny = false, int yOd = 0, int yDo = EKR) {   // wiersze yOd..yDo-1
  uint32_t* hs = sHash[e == 4 ? 2 : e == 2 ? 1 : 0];
  int b = 0, n = 0, yn = 0;                             // n wierszy w buforze b, pierwszy to yn
  auto pas = [&]() {                                    // poprzedni pas musi dojsc do konca; ten wysyla sie w tle, a my rysujemy do drugiego bufora
    if (!n) return;
    ekrCzekaj(e); ekrCS(e, 1); ekrCS(e, 0);
    ekrOkno(e, yn, yn + n - 1); ekrPas(e, b, n * EKR); b ^= 1; n = 0;
  };
  for (int y = max(0, yOd); y < min(EKR, yDo); y++) {
    memset(sW, 0, sizeof(sW));
    const Luk* L = e == 4 ? &usta : okoLuk;
    if (e == 4 && !czarny && p.rum > 0.02f) rumienceWiersz(sW, y, p.rum);
    if (czarny) { if (sAdrWid) adresWiersz(sW, y, e); else zegarWiersz(sW, y, e); }
    else if (e != 4 && sSerce > 0) serceWiersz(sW, y, sSerce);
    else if (L) {
      if (y >= L->ymin - 9 && y <= L->ymax + 9) {
        lukWiersz(sW, y, *L, K(0, 34, 96), 7);
        lukWiersz(sW, y, *L, K(24, 110, 235), 3);
        lukWiersz(sW, y, *L, K(214, 240, 255), 0);
      }
    } else okoWiersz(y, p, mrug, e == 2);
    uint32_t h = 2166136261u; typedef uint32_t __attribute__((may_alias)) slowo; const slowo* q = (const slowo*)sW;
    for (int i = 0; i < EKR / 2; i++) { h = (h ^ q[i]) * 16777619u; h ^= h >> 15; }
    if (h == hs[y]) { pas(); continue; }            // wiersz bez zmian
    hs[y] = h;
    if (e == 3) sHash[1][y] = h;
    if (!n) yn = y;
    slowo* d = (slowo*)(sPas[b] + n * EKR);
    for (int i = 0; i < EKR / 2; i++) d[i] = ((q[i] & 0x00FF00FF) << 8) | ((q[i] >> 8) & 0x00FF00FF);   // kolejnosc bajtow dla SPI
    if (++n == PAS) pas();
  }
  pas(); ekrCzekaj(e); ekrCS(e, 1);
}

static void twarzTask(void*) {
  uint32_t tMrug = millis() + 2500, tSpoj = millis() + 1500, fpsT = millis(), fpsN = 0;
  float spx = 0, spy = 0, otw = 0, uPoz = 0;
  Mina mPop = M_START; uint32_t tMina = 0;            // od kiedy trwa obecna mina (rytm mrugania okiem i bicia serca)
  uint32_t tPop = millis(), tPrzyp = millis(); int odsw = 0, ileOdsw = 8, spiMhz = gSpiMhz, sila = gSila; uint32_t tPoMrug = 0; bool wszystko = false;
  TickType_t rytm = xTaskGetTickCount();
  for (;;) {
    const uint32_t t0 = millis();
    const float klatki = constrain((int)(t0 - tPop), 1, 100) / 33.0f; tPop = t0;      // czas od poprzedniej klatki; 1 = 33 ms
    if (gSpiMhz != spiMhz) { spiMhz = gSpiMhz; if (!spiZegar(spiMhz)) { spiMhz = gSpiMhz = 20; spiZegar(20); } ekrSila(); gEkranyReset = true; }
    if (gSila != sila) { sila = gSila; ekrSila(); gEkranyReset = true; }
    if (gEkranyReset) { gEkranyReset = false; ekrStart(); wszystko = true; }
    if (t0 - tPrzyp > 2000) { tPrzyp = t0; ekrPrzypomnij(); }
    // Co klatke 8 kolejnych wierszy idzie na ekrany ponownie, choc sie nie zmienily: zgubiony wiersz znika najpozniej po ok. sekundzie
    // Zaraz po mrugnieciu szybciej: caly ekran w ok. 0,2 s
    odsw = (odsw + ileOdsw) % EKR; ileOdsw = t0 - tPoMrug < 260 ? 40 : 8; odsw -= odsw % ileOdsw;
    if (!gTestKresek) for (int y = odsw; y < odsw + ileOdsw; y++) for (auto& h : sHash) h[y] = ~h[y];
    Mina m = gMina;
    if (m == M_MOWI && gEmocja != M_SPOKOJ) m = gEmocja;
    if (m != mPop) { mPop = m; tMina = t0; }
    const bool oczko = m == M_OCZKO && (t0 - tMina) % 2600 < 750;   // prawe oko zamkniete w wesoly luk
    const uint32_t fs = (t0 - tMina) % 1000;                        // bicie serca: dwa uderzenia na sekunde
    sSerce = m != M_CZULOSC ? 0 : 45 + (fs < 200 ? 6 * sinf(fs * 0.015708f) : fs >= 280 && fs < 480 ? 4 * sinf((fs - 280) * 0.015708f) : 0);
    Poza c; pozaCel(c, m, t0);
    if (m == M_SPOKOJ || m == M_MOWI) {                 // zerkanie w losowe strony
      if ((int32_t)(t0 - tSpoj) >= 0) {
        if (random(100) < 45) { spx = 0; spy = 0; } else { spx = random(-30, 31); spy = random(-16, 17); }
        tSpoj = t0 + random(900, 3800);
      }
      c.zx = spx; c.zy = spy;
    }
    const float k = 1 - powf(0.72f, klatki);
    float *a = (float*)&sP, *b = (float*)&c;
    for (size_t i = 0; i < sizeof(Poza) / sizeof(float); i++) { a[i] += (b[i] - a[i]) * k; if (fabsf(b[i] - a[i]) < 0.004f) a[i] = b[i]; }

    float mrug = 0;                                     // mrugniecie: 0 -> 1 -> 0 w ok. 320 ms, w tym czasie ok. 60 klatek/s
    const int32_t dm = (int32_t)(t0 - tMrug);
    if (dm >= 0) {
      if (dm < 130) mrug = dm / 130.0f; else if (dm < 320) mrug = 1 - (dm - 130) / 190.0f;
      else { tPoMrug = t0; tMrug = t0 + (gTestKresek ? 300 : random(100) < 15 ? 160 : random(2200, 6000)); }
    }
    mrug = mrug * mrug * (3 - 2 * mrug);                // lagodny poczatek i koniec ruchu
    if (oczko || sSerce > 0) mrug = 0;
    const float cel = gMina == M_MOWI ? gUstaPoziom : 0;
    uPoz += (cel - uPoz) * (1 - powf(cel > uPoz ? 0.35f : 0.65f, klatki));
    otw = uPoz < 0.02f ? 0 : uPoz;

    static Luk lu, lo;
    lukLicz(lu, 120, 120, sP.uszer, sP.uwyg * (1 - 0.5f * otw), sP.ugrub + 34 * otw);
    const bool jakoLuk = sP.luk > 0.5f;
    const bool lukSen = sP.lukDol > 0.5f && !oczko;
    if (jakoLuk || oczko) lukLicz(lo, 120, 120, 72, lukSen ? 44 : -64, lukSen ? 7 : 11);
    // klatke rysujemy tylko wtedy, gdy cos sie zmienilo
    static float ko[11], ku[5]; static bool razem = true, bylCzarny = false;
    bool adres = false; { const uint32_t ad = gAdresDo; adres = ad && (int32_t)(ad - t0) > 0; }
    if (adres != sAdrWid) { sAdrWid = adres; wszystko = true; }
    if (m == M_CZARNY || adres) {
      if (!adres && zegarCzas()) wszystko = true;
      const int od = bylCzarny && !wszystko ? odsw : 0, dok = bylCzarny && !wszystko ? odsw + ileOdsw : EKR;
      bylCzarny = true; wszystko = false;
      for (int e : { 1, 2, 4 }) rysujEkran(e, sP, 0, nullptr, lu, true, od, dok);
      vTaskDelay(pdMS_TO_TICKS(50)); rytm = xTaskGetTickCount(); continue;
    }
    if (bylCzarny || wszystko) { if (bylCzarny) razem = false; bylCzarny = false; wszystko = false; ko[0] = ku[0] = -99; }
    const float no[11] = { sP.gora, sP.dol, sP.skos, sP.zx, sP.zy, sP.zr, mrug, jakoLuk ? 1.0f : 0.0f, sP.lukDol > 0.5f ? 1.0f : 0.0f, sSerce, oczko ? 1.0f : 0.0f };
    const float nu[5] = { sP.uszer, sP.uwyg, sP.ugrub, otw, sP.rum };
    static float pg = 0, pd = 0; const float lg = liniaGora(sP, mrug), ld = liniaDol(sP, mrug);
    auto oczy = [&](int od, int dok) {
      if (razem) rysujEkran(3, sP, mrug, jakoLuk ? &lo : nullptr, lu, false, od, dok);
      else { rysujEkran(1, sP, mrug, nullptr, lu, false, od, dok); rysujEkran(2, sP, mrug, oczko ? &lo : nullptr, lu, false, od, dok); }
    };
    const bool samoMrug = ko[6] != no[6] && !memcmp(ko, no, 6 * sizeof(float)) && !memcmp(ko + 7, no + 7, 4 * sizeof(float));
    if (samoMrug && !jakoLuk && !oczko && sSerce <= 0) {                         // ruszaja sie tylko powieki: liczymy i wysylamy tylko pasy miedzy starym a nowym polozeniem
      ko[6] = no[6];
      const int zap = 3 + (int)(fabsf(sP.skos) * 120);
      const int g0 = (int)min(pg, lg) - zap, g1 = (int)max(pg, lg) + zap + 1, d0 = (int)min(pd, ld) - 3, d1 = (int)max(pd, ld) + 4;
      if (g1 >= d0) oczy(g0, max(g1, d1)); else { oczy(g0, g1); oczy(d0, d1); }
    } else if (memcmp(ko, no, sizeof(no))) {
      memcpy(ko, no, sizeof(no));
      const bool teRazem = !oczko && (sSerce > 0 || jakoLuk || fabsf(sP.skos) < 0.005f);   // oczy identyczne: jedno rysowanie i jedna wysylka na oba ekrany
      if (teRazem && !razem) memset(sHash[0], 0xFF, sizeof(sHash[0]));
      razem = teRazem;
      oczy(0, EKR);
    }
    pg = lg; pd = ld;
    oczy(odsw, odsw + ileOdsw);                               // odswiezenie (po pelnym rysowaniu te wiersze sa juz aktualne i nic nie idzie)
    if (memcmp(ku, nu, sizeof(nu))) { memcpy(ku, nu, sizeof(nu)); rysujEkran(4, sP, 0, nullptr, lu); }
    else rysujEkran(4, sP, 0, nullptr, lu, false, odsw, odsw + ileOdsw);

    const uint32_t dt = millis() - t0;
    if (dt > gTwarzMaxMs) gTwarzMaxMs = dt;
    fpsN++;
    if (millis() - fpsT >= 1000) { gTwarzFps = fpsN; fpsN = 0; fpsT = millis(); }
    if (xTaskDelayUntil(&rytm, pdMS_TO_TICKS(dm >= -20 && dm < 330 ? 16 : 33)) == pdFALSE) { rytm = xTaskGetTickCount(); vTaskDelay(1); }   // spozniona klatka: nie nadrabiaj
  }
}
#pragma GCC pop_options
