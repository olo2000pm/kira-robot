// SPDX-FileCopyrightText: 2026-2027 olo2000pm
// SPDX-License-Identifier: GPL-3.0-or-later
// Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
// Polski zegar slowami - przeniesiony z modulu glosowego radia (modul_etap3.ino, V5.25).
#pragma once
// model przekreca godzine ("dwudziesta trzynasta"). Puste, gdy NTP jeszcze nie zsynchronizowany.
static String plMinutes(int m) {
  static const char* U[] = {"zero", "jeden", "dwa", "trzy", "cztery", "pięć", "sześć", "siedem", "osiem", "dziewięć"};
  static const char* T[] = {"dziesięć", "jedenaście", "dwanaście", "trzynaście", "czternaście", "piętnaście", "szesnaście", "siedemnaście", "osiemnaście", "dziewiętnaście"};
  static const char* D[] = {"", "", "dwadzieścia", "trzydzieści", "czterdzieści", "pięćdziesiąt"};
  if (m < 10) return String("zero ") + U[m];
  if (m < 20) return String(T[m - 10]);
  String r = D[m / 10];
  if (m % 10) { r += " "; r += U[m % 10]; }
  return r;
}

static String plClock(int h, int m) {
  static const char* HRS[] = {"dwudziesta czwarta", "pierwsza", "druga", "trzecia", "czwarta", "piąta", "szósta", "siódma", "ósma", "dziewiąta", "dziesiąta", "jedenasta", "dwunasta", "trzynasta",
                              "czternasta", "piętnasta", "szesnasta", "siedemnasta", "osiemnasta", "dziewiętnasta", "dwudziesta", "dwudziesta pierwsza", "dwudziesta druga", "dwudziesta trzecia"};
  String r = HRS[(h < 0 || h > 23) ? 0 : h];
  if (m > 0 && m < 60) { r += " "; r += plMinutes(m); }
  return r;
}

static String plClockAcc(int h, int m) {   // "na godzine ..." (biernik)
  static const char* HRS[] = {"dwudziestą czwartą", "pierwszą", "drugą", "trzecią", "czwartą", "piątą", "szóstą", "siódmą", "ósmą", "dziewiątą", "dziesiątą", "jedenastą", "dwunastą", "trzynastą",
                              "czternastą", "piętnastą", "szesnastą", "siedemnastą", "osiemnastą", "dziewiętnastą", "dwudziestą", "dwudziestą pierwszą", "dwudziestą drugą", "dwudziestą trzecią"};
  String r = HRS[(h < 0 || h > 23) ? 0 : h];
  if (m > 0 && m < 60) { r += " "; r += plMinutes(m); }
  return r;
}

static String timeLine(bool forTool) {
  time_t t = time(nullptr);
  if (t < 1700000000) return "";
  struct tm tmv;
  localtime_r(&t, &tmv);
  static const char* DNI[] = {"niedziela", "poniedziałek", "wtorek", "środa", "czwartek", "piątek", "sobota"};
  static const char* MSC[] = {"stycznia", "lutego", "marca", "kwietnia", "maja", "czerwca", "lipca", "sierpnia", "września", "października", "listopada", "grudnia"};
  static const char* DAYS[] = {"", "pierwszy", "drugi", "trzeci", "czwarty", "piąty", "szósty", "siódmy", "ósmy", "dziewiąty", "dziesiąty", "jedenasty", "dwunasty", "trzynasty", "czternasty", "piętnasty",
                               "szesnasty", "siedemnasty", "osiemnasty", "dziewiętnasty", "dwudziesty", "dwudziesty pierwszy", "dwudziesty drugi", "dwudziesty trzeci", "dwudziesty czwarty",
                               "dwudziesty piąty", "dwudziesty szósty", "dwudziesty siódmy", "dwudziesty ósmy", "dwudziesty dziewiąty", "trzydziesty", "trzydziesty pierwszy"};
  String hm = plClock(tmv.tm_hour, tmv.tm_min);
  char dig[16];
  snprintf(dig, sizeof(dig), "%d:%02d", tmv.tm_hour, tmv.tm_min);
  char eng[16];                                       // gotowy zapis 12-godzinny: model sam mylil sie przy przeliczaniu
  snprintf(eng, sizeof(eng), "%d:%02d %s", tmv.tm_hour % 12 ? tmv.tm_hour % 12 : 12, tmv.tm_min, tmv.tm_hour < 12 ? "AM" : "PM");
  if (forTool) {   // wynik funkcji get_time: model z wyszukiwarka Google potrafi przebic czas z instrukcji (podaje UTC), wiec formula jest stanowcza
    String f = "Zegar robota (czas polski, wiążący, dokładniejszy niż Google, które podaje czas UTC): jest godzina " + hm + " (cyfrowo " + dig + ", po angielsku dokładnie " + eng + "). Jeśli rozmowa toczy się w innym języku niż polski, podaj tę samą godzinę lub datę naturalnie w tamtym języku. Po polsku na pytanie o godzinę powiedz dokładnie: „Jest godzina " + hm + ".” ";
    f += String("Na pytanie o datę powiedz dokładnie: „Dziś jest ") + DNI[tmv.tm_wday] + ", " + DAYS[tmv.tm_mday] + " " + MSC[tmv.tm_mon] + " " + String(tmv.tm_year + 1900) + " roku.”";
    return f;
  }
  String r = "\nAKTUALNY CZAS (polski). Jeśli rozmowa toczy się w innym języku niż polski, podaj tę samą godzinę lub datę naturalnie w tamtym języku. Po polsku na pytanie o godzinę odpowiedz DOKŁADNIE jednym zdaniem i nic więcej: „Jest godzina " + hm + ".” (cyfrowo " + dig + ", NIE czytaj cyfr; po angielsku dokładnie " + eng + "). ";
  r += String("Na pytanie o datę odpowiedz jednym zdaniem: „Dziś jest ") + DNI[tmv.tm_wday] + ", " + DAYS[tmv.tm_mday] + " " + MSC[tmv.tm_mon] + " " + String(tmv.tm_year + 1900) + " roku.”";
  return r;
}
