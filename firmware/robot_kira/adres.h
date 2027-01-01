// SPDX-FileCopyrightText: 2026-2027 olo2000pm
// SPDX-License-Identifier: GPL-3.0-or-later
// Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
// Adres aplikacji na ekranach: kod QR na lewym oku, cyfry na ustach. Wywolanie: glosem (show_address) albo dwa szybkie nacisniecia przycisku.
#pragma once
#include <qrcode.h>
#define ADRES_MS 15000
volatile bool gAdresPokaz = false;                    // prosba z przycisku albo /polecenie "a"

static void adresQr(esp_qrcode_handle_t q) {          // wywolywane przez biblioteke po zakodowaniu
  const int n = esp_qrcode_get_size(q); if (n > 31) return;
  for (int y = 0; y < n; y++) { uint32_t w = 0; for (int x = 0; x < n; x++) if (esp_qrcode_get_module(q, x, y)) w |= 1UL << x; sQr[y] = w; }
  sQrN = n;
}
static bool adresPokaz() {                            // false: robot nie ma teraz adresu (brak Wi-Fi)
  IPAddress ip;
  if (WiFi.status() == WL_CONNECTED) ip = WiFi.localIP();
  else if (WiFi.getMode() & WIFI_AP) ip = WiFi.softAPIP();      // tryb ustawien: strona w sieci robota
  else { DBGF("[adres] brak Wi-Fi\n"); return false; }
  const String url = "http://" + ip.toString();
  gAdresDo = 0; delay(60); sQrN = 0;                  // zadanie twarzy konczy najpierw rysowanie poprzedniego kodu
  esp_qrcode_config_t c = {}; c.display_func = adresQr; c.max_qrcode_version = 3; c.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;
  if (esp_qrcode_generate(&c, url.c_str()) != ESP_OK || !sQrN) { DBGF("[adres] nie udalo sie zrobic kodu QR\n"); return false; }
  snprintf(sAdr[0], sizeof(sAdr[0]), "%d.%d.", ip[0], ip[1]); snprintf(sAdr[1], sizeof(sAdr[1]), "%d.%d", ip[2], ip[3]);
  gAdresDo = (millis() + ADRES_MS) | 1;
  DBGF("[adres] na ekranie: %s\n", url.c_str());
#if DIAGNOSTYKA
  String s; for (int y = 0; y < sQrN; y++) { char b[10]; snprintf(b, sizeof(b), "%lx ", (unsigned long)sQr[y]); s += b; }
  DBGF("[adres] qr %d: %s\n", sQrN, s.c_str());
#endif
  return true;
}
