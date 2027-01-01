// SPDX-FileCopyrightText: 2026-2027 olo2000pm
// SPDX-License-Identifier: GPL-3.0-or-later
// Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
// Dzwiek robota: odtwarzanie (PCM5102A + PAM8302), mikrofon I2S i slowo budzace "Hey Kira" (esp-sr).
#pragma once
#include "ESP_I2S.h"
#include "esp_afe_sr_models.h"
#include "esp_afe_config.h"
#include "model_path.h"
#include "piny.h"

// ================================================================ ODTWARZANIE
#define OUT_FS 24000                                  // dzwiek z Gemini: 24 kHz mono 16 bit; do DAC idzie 48 kHz stereo
static const size_t REP_CAP = (size_t)OUT_FS * 2 * 50; // bufor kolowy odpowiedzi: 50 s (PSRAM)
static uint8_t* gRep = nullptr;
volatile uint32_t gRepW = 0, gRepR = 0;               // bajty zapisane / zagrane od poczatku odpowiedzi
volatile bool gRepFinal = false;                      // odebrano calosc odpowiedzi
enum GrajStan : uint8_t { G_CISZA, G_ZAPAS, G_GRA };
volatile GrajStan gGraj = G_CISZA;
volatile int gGlosnosc = 60;                          // 0..100
volatile int gWolanieGl = 60;                         // glosnosc wolania (polecenie "w 30..100"); powtorzone wolanie o 15 glosniej
volatile int gWolanie = 0;                       // wolanie domownika: ta jedna wypowiedz glosniej (glosnosc 0 zostaje cisza)
volatile uint8_t gTon = 0;                            // 1 start sluchania, 2 koniec rozmowy, 3 blad
volatile uint32_t gPrzerwy = 0;                       // ile razy w odpowiedzi zabraklo danych (diagnoza)
static SemaphoreHandle_t gRepMux;
static I2SClass i2sOut;

static bool repDodaj(const uint8_t* d, size_t n) {    // false = brak miejsca
  if (gRepW + n - gRepR > REP_CAP) return false;
  const size_t p = gRepW % REP_CAP, a = min(n, REP_CAP - p);
  memcpy(gRep + p, d, a);
  if (n > a) memcpy(gRep, d + a, n - a);
  __sync_synchronize();
  gRepW = gRepW + n;
  return true;
}
static void grajStart() { xSemaphoreTake(gRepMux, portMAX_DELAY); if (gGraj == G_CISZA) gGraj = G_ZAPAS; xSemaphoreGive(gRepMux); }
static void grajStop() {                              // natychmiastowe uciszenie i wyzerowanie bufora
  xSemaphoreTake(gRepMux, portMAX_DELAY);
  gGraj = G_CISZA; gRepW = gRepR = 0; gRepFinal = false; gUstaPoziom = 0;
  xSemaphoreGive(gRepMux);
}

static void grajTask(void*) {
  const int N = OUT_FS / 100;                         // 10 ms
  static int16_t we[OUT_FS / 100], wy[OUT_FS / 100 * 4];
  int16_t prev = 0;
  bool wzm = false; int rozbieg = 0; uint32_t tDzwiek = 0;
  uint8_t ton = 0; int tonPoz = 0; float faza = 0;
  size_t prog = OUT_FS * 2;                           // zapas przed startem: 1 s
  for (;;) {
    memset(we, 0, sizeof(we));
    bool jest = false; float poziom = 0;
    if (!ton && gTon) { ton = gTon; gTon = 0; tonPoz = 0; faza = 0; }
    xSemaphoreTake(gRepMux, portMAX_DELAY);
    if (gGraj == G_ZAPAS) {
      const size_t av = gRepW - gRepR;
      if (av >= prog || (gRepFinal && av)) gGraj = G_GRA;
      else if (gRepFinal) { gGraj = G_CISZA; prog = OUT_FS * 2; }
    }
    const bool chce = ton || gGraj == G_GRA;
    if (chce && !wzm) {                               // wlaczenie wzmacniacza na ciszy, zeby nie strzelal
      digitalWrite(DAC_UNMUTE, HIGH); digitalWrite(AMP_ON, HIGH); wzm = true; rozbieg = 8;
    }
    if (rozbieg > 0) { rozbieg--; tDzwiek = millis(); }
    else if (ton) {
      jest = true;
      const int dl = ton == 3 ? 36 : 16;              // dlugosc w blokach 10 ms
      for (int i = 0; i < N; i++) {
        const float x = (tonPoz + (float)i / N) / dl;
        const float f = ton == 1 ? (x < 0.5f ? 660 : 880) : ton == 2 ? (x < 0.5f ? 740 : 494) : (x < 0.5f ? 330 : 262);
        faza += 2 * PI * f / OUT_FS; if (faza > 2 * PI) faza -= 2 * PI;
        const float y = fmodf(x * 2, 1.0f), obw = min(1.0f, y * 12) * (1 - y);
        we[i] = (int16_t)(7000 * obw * sinf(faza));
      }
      if (++tonPoz >= dl) ton = 0;
    } else if (gGraj == G_GRA) {
      const size_t av = gRepW - gRepR;
      if (av >= (size_t)N * 2 || (gRepFinal && av >= 2)) {
        const size_t b = min((size_t)N * 2, av & ~(size_t)1), p = gRepR % REP_CAP, a = min(b, REP_CAP - p);
        memcpy(we, gRep + p, a); if (b > a) memcpy((uint8_t*)we + a, gRep, b - a);
        gRepR = gRepR + b; jest = true;
        double s = 0; for (int i = 0; i < N; i++) s += (double)we[i] * we[i];
        poziom = min(1.0f, (float)sqrt(s / N) / 5500.0f);
      } else if (gRepFinal) { gGraj = G_CISZA; prog = OUT_FS * 2; }
      else { gGraj = G_ZAPAS; prog = OUT_FS; gPrzerwy = gPrzerwy + 1; }   // zabraklo danych: zbierz 0,5 s i graj dalej
    }
    xSemaphoreGive(gRepMux);
    gUstaPoziom = poziom;
    if (jest) tDzwiek = millis();
    else if (wzm && !rozbieg && gGraj == G_CISZA && millis() - tDzwiek > 500) { digitalWrite(AMP_ON, LOW); digitalWrite(DAC_UNMUTE, LOW); wzm = false; }
    const int gl = gWolanie > gGlosnosc && gGlosnosc > 0 ? gWolanie : gGlosnosc;
    const float v = gl / 100.0f, wzmoc = v * v * 1.8f;
    for (int i = 0; i < N; i++) {                     // 24 -> 48 kHz (interpolacja liniowa), oba kanaly
      int32_t s = (int32_t)(we[i] * wzmoc); s = s > 32000 ? 32000 : s < -32000 ? -32000 : s;
      const int16_t h = (int16_t)((prev + s) / 2);
      wy[4 * i] = wy[4 * i + 1] = h; wy[4 * i + 2] = wy[4 * i + 3] = (int16_t)s; prev = (int16_t)s;
    }
    if (i2sOut.write((const uint8_t*)wy, sizeof(wy)) == 0) vTaskDelay(pdMS_TO_TICKS(10));   // zawsze piszemy (cisza trzyma zegar DAC)
  }
}

static bool odtwarzanieInit() {
  pinMode(AMP_ON, OUTPUT); digitalWrite(AMP_ON, LOW);
  pinMode(DAC_UNMUTE, OUTPUT); digitalWrite(DAC_UNMUTE, LOW);
  gRepMux = xSemaphoreCreateMutex();
  gRep = (uint8_t*)ps_malloc(REP_CAP);
  if (!gRep) return false;
  i2sOut.setPins(DAC_BCLK, DAC_LRCK, DAC_DATA);
  if (!i2sOut.begin(I2S_MODE_STD, 48000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) return false;
  return xTaskCreatePinnedToCore(grajTask, "graj", 4096, nullptr, 7, nullptr, 1) == pdPASS;
}

// ================================================================ MIKROFON
#define MIC_FS 16000
#define MIC_GAIN 2.5f
enum MikTryb : uint8_t { MIK_NIC, MIK_BUDZIK, MIK_NAGRYWA };   // nic / nasluch slowa budzacego / nagrywanie rozmowy
volatile MikTryb gMik = MIK_NIC;
volatile uint32_t gMikMax = 0;                        // najglosniejszy fragment od ostatniego odczytu (diagnoza)
volatile uint32_t gMikRamki = 0;                      // licznik: czy mikrofon w ogole daje dane
volatile bool gObudzony = false;                      // wykryto "Hey Kira"
static const uint32_t CAP_N = MIC_FS * 20;            // 20 s nagrania (PSRAM): mowa z czasu laczenia nie ginie
static int16_t* gCap = nullptr;
volatile uint32_t gCapW = 0, gCapR = 0;
static I2SClass i2sMic;
static const esp_afe_sr_iface_t* sAfe = nullptr;
static esp_afe_sr_data_t* sAfeD = nullptr;
static String gModelBudzacy;

static void nagrywaj() { gMik = MIK_NIC; vTaskDelay(pdMS_TO_TICKS(40)); gCapR = gCapW; gMik = MIK_NAGRYWA; }
static bool capCzytaj(int16_t* d, uint32_t n) {
  if (gCapW - gCapR < n) return false;
  for (uint32_t i = 0; i < n; i++) d[i] = gCap[(gCapR + i) % CAP_N];
  gCapR = gCapR + n;
  return true;
}

static void mikTask(void*) {
  const int N = 512;
  static int32_t raw[512 * 2];
  static int16_t pcm[512];
  const int kawalek = sAfe ? sAfe->get_feed_chunksize(sAfeD) : 0;
  int16_t* fb = kawalek ? (int16_t*)heap_caps_malloc(kawalek * 2, MALLOC_CAP_INTERNAL) : nullptr;
  int fn = 0;
  float z1 = 0, z2 = 0;
  for (;;) {
    size_t got = 0; const uint32_t t0 = millis();
    while (got < sizeof(raw) && millis() - t0 < 500) got += i2sMic.readBytes((char*)raw + got, sizeof(raw) - got);
    const int n = got / 8;
    if (!n) { vTaskDelay(pdMS_TO_TICKS(50)); continue; }
    double sum = 0;
    // filtr gornoprzepustowy 150 Hz + wzmocnienie: te same wartosci, co sprawdzone w module glosowym radia
    for (int i = 0; i < n; i++) {
      const float x = (float)(raw[2 * i] >> 13);
      float y = 0.959203150f * x + z1;
      z1 = -1.918406299f * x + 1.916741223f * y + z2;
      z2 = 0.959203150f * x - 0.920071375f * y;
      y *= MIC_GAIN;
      const int32_t v = y > 32767 ? 32767 : y < -32768 ? -32768 : (int32_t)y;
      pcm[i] = (int16_t)v; sum += (double)v * v;
    }
    const uint32_t rms = (uint32_t)sqrt(sum / n);
    if (rms > gMikMax) gMikMax = rms;
    gMikRamki = gMikRamki + 1;
    gMikPoziom = min(1.0f, rms / 4000.0f);
    const MikTryb t = gMik;
    if (t == MIK_NAGRYWA) {
      for (int i = 0; i < n; i++) gCap[(gCapW + i) % CAP_N] = pcm[i];
      __sync_synchronize();
      gCapW = gCapW + n;
      if (gCapW - gCapR > CAP_N) gCapR = gCapW - CAP_N;
      fn = 0;
    } else if (t == MIK_BUDZIK && fb) {
      for (int i = 0; i < n; i++) { fb[fn++] = pcm[i]; if (fn == kawalek) { sAfe->feed(sAfeD, fb); fn = 0; } }
    } else fn = 0;
  }
}

volatile int gProg = 56;                              // prog slowa budzacego w % (40..90): mniej = czulej; fabryczny modelu 61
static void budzikTask(void*) {
  int ustawiony = 0;
  for (;;) {
    if (ustawiony != gProg) { ustawiony = gProg; DBGF("[budzik] prog %d%% %s\n", ustawiony, sAfe->set_wakenet_threshold(sAfeD, 1, ustawiony / 100.0f) == 1 ? "OK" : "BLAD"); }
    if (gMik != MIK_BUDZIK) { vTaskDelay(pdMS_TO_TICKS(30)); continue; }
    afe_fetch_result_t* r = sAfe->fetch_with_delay(sAfeD, pdMS_TO_TICKS(200));
    if (!r || r->ret_value == ESP_FAIL) { vTaskDelay(pdMS_TO_TICKS(10)); continue; }
    if (r->wakeup_state == WAKENET_DETECTED && gMik == MIK_BUDZIK) gObudzony = true;
  }
}
static void nasluchBudzika() { if (sAfe) sAfe->reset_buffer(sAfeD); gObudzony = false; gMik = MIK_BUDZIK; }

static bool mikrofonInit() {
  pinMode(MIC_EN, OUTPUT); digitalWrite(MIC_EN, LOW); delay(60);
  gCap = (int16_t*)ps_malloc(CAP_N * 2);
  if (!gCap) return false;
  i2sMic.setPins(MIC_BCLK, MIC_WS, -1, MIC_SD);
  i2sMic.setTimeout(200);
  if (!i2sMic.begin(I2S_MODE_STD, MIC_FS, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO)) return false;
  srmodel_list_t* mod = esp_srmodel_init("model");
  char* wn = mod ? esp_srmodel_filter(mod, ESP_WN_PREFIX, nullptr) : nullptr;
  if (wn) {
    gModelBudzacy = wn;
    afe_config_t* c = afe_config_init("M", mod, AFE_TYPE_SR, AFE_MODE_LOW_COST);
    c->aec_init = false; c->se_init = false; c->ns_init = false; c->vad_init = false;   // zostaje samo rozpoznawanie slowa budzacego
    c->memory_alloc_mode = AFE_MEMORY_ALLOC_MORE_PSRAM;
    c->afe_perferred_core = 0;
    sAfe = esp_afe_handle_from_config(c);
    sAfeD = sAfe ? sAfe->create_from_config(c) : nullptr;
    afe_config_free(c);
    if (!sAfeD) sAfe = nullptr;
  }
  if (xTaskCreatePinnedToCore(mikTask, "mik", 6144, nullptr, 6, nullptr, 0) != pdPASS) return false;
  if (sAfe && xTaskCreatePinnedToCore(budzikTask, "budzik", 8192, nullptr, 4, nullptr, 1) != pdPASS) return false;
  return true;
}
