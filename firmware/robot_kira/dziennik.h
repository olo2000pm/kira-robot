// SPDX-FileCopyrightText: 2026-2027 olo2000pm
// SPDX-License-Identifier: GPL-3.0-or-later
// Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
// Dziennik: port szeregowy + ostatnie 12 kB w pamieci (zdalny odczyt /log, tylko przy DIAGNOSTYKA 1)
#pragma once
#include <stdarg.h>
#define DIAGNOSTYKA 0        // 1 = /log i /polecenie dostepne w sieci bez hasla (tresc rozmow!). Wlaczac tylko do testow
static const size_t DZ_N = 12288;
static char* sDz = nullptr; static size_t sDzW = 0; static SemaphoreHandle_t sDzMux = nullptr;
static void dziennikInit() { sDzMux = xSemaphoreCreateMutex(); sDz = (char*)ps_malloc(DZ_N); }
static void dbgf(const char* f, ...) {
  char b[900]; va_list a; va_start(a, f); int n = vsnprintf(b, sizeof(b), f, a); va_end(a);
  if (n <= 0) return; if (n >= (int)sizeof(b)) n = sizeof(b) - 1;
  if (sDzMux) xSemaphoreTake(sDzMux, portMAX_DELAY);
  Serial.write((const uint8_t*)b, n);
#if DIAGNOSTYKA
  if (sDz) {
    static bool nowa = true;
    auto dodaj = [](const char* p, size_t k) { for (size_t i = 0; i < k; i++) sDz[sDzW++ % DZ_N] = p[i]; };
    if (nowa) { char t[16]; const int k = snprintf(t, sizeof(t), "%lu.%lu ", (unsigned long)(millis() / 1000), (unsigned long)(millis() / 100 % 10)); dodaj(t, k); }
    dodaj(b, n); nowa = b[n - 1] == '\n';
  }
#endif
  if (sDzMux) xSemaphoreGive(sDzMux);
}
#define DBGF(...) dbgf(__VA_ARGS__)
#define DBGL(s) dbgf("%s\n", s)
