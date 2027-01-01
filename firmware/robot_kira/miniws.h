// SPDX-FileCopyrightText: 2026-2027 olo2000pm
// SPDX-License-Identifier: GPL-3.0-or-later
// Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
// Klient WebSocket po TLS - przeniesiony bez zmian z modulu glosowego radia (modul_etap3.ino, V5.25).
#pragma once
// Minimalny klient WebSocket (RFC 6455) na WiFiClientSecure: reczny handshake (dziala - serwer odpowiada 101), ramki z maska,
// odbior z skladaniem fragmentow do bufora w PSRAM (komunikaty z audio maja kilkanascie kB).
static bool odbiorWstrzymany();               // zapas mowy pelny: dane czekaja w sieci, az odtwarzanie zwolni miejsce
class MiniWS {
 public:
  WiFiClientSecure cl;
  uint8_t* rx = nullptr;
  size_t rxCap = 0, msgLen = 0;
  bool overflow = false;

  bool connectWs(const char* host, const String& pathWithKey) {
    cl.setCACert(GOOGLE_ROOTS_PEM);   // weryfikacja lancucha i nazwy hosta (podsluchujacy w sieci klienta nie przechwyci klucza); wymaga poprawnego czasu (NTP)
    if (!cl.connect(host, 443)) return false;
    cl.print("GET "); cl.print(pathWithKey); cl.print(" HTTP/1.1\r\nHost: "); cl.print(host);
    cl.print("\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n");
    String resp;
    uint32_t t0 = millis();
    while (millis() - t0 < 8000 && resp.indexOf("\r\n\r\n") < 0 && resp.length() < 1200) {
      while (cl.available() && resp.length() < 1200) resp += (char)cl.read();
      if (!cl.connected() && !cl.available()) break;
      delay(5);
    }
    if (resp.indexOf(" 101 ") < 0) { DBGF("[ws] handshake bez 101: %.120s\n", resp.c_str()); cl.stop(); return false; }
    if (!rx) { rxCap = 256 * 1024; rx = (uint8_t*)ps_malloc(rxCap); }
    msgLen = 0; overflow = false;
    return rx != nullptr;
  }

  bool readExact(uint8_t* b, size_t n, uint32_t tmo) {
    size_t got = 0;
    uint32_t t0 = millis();
    while (got < n && millis() - t0 < tmo) {
      int a = cl.available();
      if (a > 0) { size_t k = (size_t)a < n - got ? (size_t)a : n - got; int r = cl.read(b + got, k); if (r > 0) { got += r; t0 = millis(); } }
      else { if (!cl.connected()) return false; delay(1); }
    }
    return got == n;
  }

  bool sendFrame(uint8_t op, const uint8_t* d, size_t n) {
    if (!cl.connected()) return false;
    uint8_t hdr[14];
    size_t hl = 0;
    hdr[hl++] = 0x80 | op;
    if (n < 126) hdr[hl++] = 0x80 | (uint8_t)n;
    else if (n < 65536) { hdr[hl++] = 0x80 | 126; hdr[hl++] = n >> 8; hdr[hl++] = n & 0xFF; }
    else { hdr[hl++] = 0x80 | 127; for (int i = 7; i >= 0; i--) hdr[hl++] = (i >= 4) ? 0 : (uint8_t)((n >> (8 * i)) & 0xFF); }
    uint8_t mk[4];
    uint32_t r = esp_random();
    memcpy(mk, &r, 4);
    memcpy(hdr + hl, mk, 4);
    hl += 4;
    uint8_t* buf = (uint8_t*)malloc(hl + n);
    if (!buf) return false;
    memcpy(buf, hdr, hl);
    for (size_t i = 0; i < n; i++) buf[hl + i] = d[i] ^ mk[i & 3];
    size_t sent = 0, total = hl + n;
    while (sent < total) { size_t k = cl.write(buf + sent, total - sent); if (k == 0) break; sent += k; }
    free(buf);
    return sent == total;
  }

  bool sendText(const char* s, size_t n) { return sendFrame(1, (const uint8_t*)s, n); }

  // Zerwana albo niepoprawna ramka w srodku komunikatu: wczesniej poll() robil tylko break, a reszta ramki byla potem czytana jako naglowek nastepnej (desynchronizacja:
  // polaczenie wygladalo na zywe, ale nie skladalo juz zadnej wiadomosci, a gClosed nie bylo ustawiane). Teraz zamykamy polaczenie, co uruchamia odnowienie sesji.
  void fatal(const char* why, uint32_t info) {
    DBGF("[ws] BLAD ramki (%s, %lu): zamykam polaczenie, heap %u\n", why, (unsigned long)info, (unsigned)ESP.getFreeHeap());
    gClosed = true; cl.stop(); msgLen = 0; overflow = false;
  }

  void poll() {
    if (odbiorWstrzymany()) return;
    int guard = 0;
    // WAZNE: warunek ">= 1", nie ">= 2". mbedtls zwraca available() = bajty ZOSTALE w biezacym rekordzie TLS i NIE wczytuje kolejnego rekordu, dopoki te bajty nie zostana odczytane.
    // Gdy rekord konczyl sie dokladnie jednym bajtem naglowka ramki (a drugi bajt byl juz w nastepnym rekordzie), "available() >= 2" nigdy nie bylo spelnione: ten 1 bajt wisial,
    // kolejny rekord nie byl czytany i polaczenie wygladalo na martwe (odpowiedz urwana w pol zdania, kolejna tura bez transkrypcji, gClosed nie ustawione). Dziennik: "available 1".
    while (!odbiorWstrzymany() && cl.available() >= 1 && guard++ < 40) {
      uint8_t h[2];
      if (!readExact(h, 2, 2000)) { fatal("naglowek", 0); return; }
      bool fin = h[0] & 0x80;
      uint8_t op = h[0] & 0x0F;
      uint64_t len = h[1] & 0x7F;
      if ((h[0] & 0x70) || (h[1] & 0x80) || (op >= 3 && op <= 7) || op >= 0xB) { fatal("zly naglowek", ((uint32_t)h[0] << 8) | h[1]); return; }   // RSV, maska od serwera albo nieznany kod operacji = rozjazd strumienia
      if (len == 126) { uint8_t e[2]; if (!readExact(e, 2, 2000)) { fatal("dlugosc 16", 0); return; } len = ((uint32_t)e[0] << 8) | e[1]; }
      else if (len == 127) { uint8_t e[8]; if (!readExact(e, 8, 2000)) { fatal("dlugosc 64", 0); return; } len = 0; for (int i = 0; i < 8; i++) len = (len << 8) | e[i]; }
      if (op >= 0x8 && (!fin || len > 125)) { fatal("zla ramka sterujaca", (uint32_t)len); return; }
      if (op >= 0x8) {                                   // ramki sterujace: close/ping/pong
        uint8_t cb[128];
        size_t k = len < sizeof(cb) ? (size_t)len : sizeof(cb);
        if (!readExact(cb, k, 2000)) { fatal("ramka sterujaca", (uint32_t)k); return; }
        for (uint64_t i = k; i < len; i++) { uint8_t t; if (!readExact(&t, 1, 500)) { fatal("ramka sterujaca (reszta)", 0); return; } }
        if (op == 0x8) {
          int code = k >= 2 ? (cb[0] << 8) | cb[1] : 0;
          char why[121] = {0};
          if (k > 2) { size_t w = k - 2 < 120 ? k - 2 : 120; memcpy(why, cb + 2, w); }
          DBGF("[ws] serwer zamknal polaczenie: kod %d, powod: %s\n", code, why);
          { String w(why); w.toLowerCase(); if (w.indexOf("exhaust") >= 0 || w.indexOf("quota") >= 0) gQuota = true; }   // limit klucza (np. 1011 "resource exhausted")
          gClosed = true; cl.stop(); return;
        }
        if (op == 0x9) sendFrame(0xA, cb, k);
        continue;
      }
      if (op != 0x0) { msgLen = 0; overflow = false; }   // nowa wiadomosc (0 = kontynuacja)
      if (overflow || msgLen + len > rxCap) {            // za duza: odrzuc (wczytaj i wyrzuc)
        overflow = true;
        for (uint64_t i = 0; i < len; i++) { uint8_t t; if (!readExact(&t, 1, 500)) { fatal("odrzucanie", (uint32_t)i); return; } }
      } else {
        if (!readExact(rx + msgLen, (size_t)len, 4000)) { fatal("tresc komunikatu", (uint32_t)len); return; }
        msgLen += (size_t)len;
      }
      if (fin) {
        if (!overflow) { String m; m.reserve(msgLen + 1); m.concat((const char*)rx, (unsigned int)msgLen); onMsg(m); }
        else DBGL("[ws] pominieto za duzy komunikat");
        msgLen = 0; overflow = false;
      }
    }
    if (!odbiorWstrzymany() && !cl.connected() && cl.available() == 0) { if (!gClosed) DBGL("[ws] polaczenie TCP z serwerem zerwane bez ramki close"); gClosed = true; }   // 2026-11-21: bylo ciche; to konczylo rozmowe bez sladu w logu
  }

  void close() { if (cl.connected()) sendFrame(8, nullptr, 0); cl.stop(); }
};
