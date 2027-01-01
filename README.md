# Kira – biurkowy robot AI

Mały robot z dwojgiem animowanych oczu i ustami na trzech okrągłych ekranach. Budzi się na „Hey Kira”, rozmawia głosem po polsku przez Gemini Live i ma aplikację na telefon. Całość działa na jednym ESP32-S3.

![Robot w obudowie humanoidalnej, model 3D](obudowa/humanoid_v5/Podglad.png)

## Co potrafi

- rozmowa głosowa z Gemini Live (potrzebny własny klucz API), trzy poziomy rozmowności
- słowo budzące „Hey Kira” rozpoznawane w robocie, bez internetu
- miny dobierane do wypowiedzi: radość, smutek, zdziwienie, mrugnięcie, czułość, zawstydzenie, złość na niby
- przypomnienia, długie opowieści, wołanie domowników, zegar na ekranach po uśpieniu
- radar obecności: robot zasypia, gdy nikogo nie ma
- dwie zapamiętane sieci Wi-Fi, aplikacja pod adresem `http://kira.local`
- adres aplikacji i kod QR na ekranach: po prośbie „pokaż swój adres” albo po dwóch szybkich naciśnięciach przycisku (przydaje się na hotspocie i w telefonach, które nie otwierają `kira.local`)
- aktualizacja przez Wi-Fi

![Miny](docs/miny.png)

## Zawartość

| Folder | Co w nim jest |
|---|---|
| `firmware/robot_kira` | program (Arduino, ESP32-S3), wersja 0.9.37 |
| `firmware/model_hey_kira` | model słowa budzącego „Hey Kira” (Espressif) |
| `firmware/narzedzia` | podgląd aplikacji bez robota, obsługa portu szeregowego, wgrywanie przez Wi-Fi |
| `pcb` | płytka „Alexa” REV 1.2 w KiCad 8, 2 warstwy, 90 × 66 mm |
| `pcb/produkcja` | pliki Gerber do zamówienia i lista elementów (BOM) |
| `obudowa/prosta_v4` | prosta obudowa z płyt, STL i projekt SolidCraft |
| `obudowa/humanoid_v5` | obudowa humanoidalna, STL według koloru, 3MF, instrukcja złożenia |

## Najważniejsze części

- ESP32-S3-DevKitC-1 **N16R8** (16 MB flash, 8 MB PSRAM)
- 3 × ekran GC9A01 1,28" 240 × 240, moduł 7-pin
- PCM5102A, PAM8302A, głośnik (obudowy są pod Visaton FR 7)
- mikrofon I2S INMP441 / MS4030, radar HLK-LD2420, przycisk
- zasilacz 5 V, min. 2 A

Pełna lista: `pcb/produkcja/BOM_Alexa_REV1.2.csv`.

## Budowanie programu

Arduino ESP32 core **3.3.11** i biblioteka **ArduinoJson 7**. Ustawienia płytki (FQBN):

```
esp32:esp32:esp32s3:PartitionScheme=esp_sr_16,PSRAM=opi,CDCOnBoot=default,FlashSize=16M,FlashMode=dio
```

```
arduino-cli compile --fqbn "<FQBN jak wyżej>" --output-dir build firmware/robot_kira
```

### Model „Hey Kira”

Gotowa paczka: [`firmware/model_hey_kira/srmodels_heykira.bin`](firmware/model_hey_kira), adres `0xC10000`. Modele pochodzą z projektu [espressif/esp-sr](https://github.com/espressif/esp-sr) i mają licencję Espressif (tylko układy Espressif). Przed użyciem komercyjnym esp-sr wymaga upewnienia się co do praw do słowa budzącego.

### Pierwsze wgranie przez USB

| Plik | Adres |
|---|---|
| bootloader | `0x0` |
| tablica partycji | `0x8000` |
| boot_app0 | `0xe000` |
| program | `0x10000` |
| `srmodels_heykira.bin` | `0xC10000` |

## Pierwsze uruchomienie

1. Robot bez ustawień wystawia sieć **Kira-XXXX**, hasło `kira1234`. Później wywołasz ją, przytrzymując przycisk 5 s.
2. Połącz się z nią i otwórz `http://192.168.4.1`.
3. Wpisz sieć Wi-Fi (2,4 GHz), klucz Gemini API i hasło do aktualizacji.

Klucz i hasła są zapisywane tylko w pamięci robota. W kodzie ich nie ma.

## Aktualizacja przez Wi-Fi

Strona `http://kira.local/aktualizacja`, login `kira`, hasło z ustawień.

Można też wgrywać pliki podpisane, bez hasła. Ta droga jest wyłączona, dopóki nie wstawisz własnego klucza publicznego do `firmware/robot_kira/klucz_publiczny.h`:

```
openssl ecparam -name prime256v1 -genkey -noout -out klucz_prywatny.pem
openssl ec -in klucz_prywatny.pem -pubout
```

Klucz prywatny trzymaj poza repozytorium. Wgrywanie: `firmware/narzedzia/wgraj_wifi.sh klucz_prywatny.pem plik.bin`.

## Prywatność i bezpieczeństwo

- Dźwięk rozmowy trafia do Google (Gemini API). Mikrofon słucha „Hey Kira” lokalnie.
- Aplikacja nie ma hasła: może jej użyć każdy w tej samej sieci Wi-Fi.
- `DIAGNOSTYKA 1` w `dziennik.h` udostępnia w sieci dziennik z treścią rozmów, bez hasła. W repozytorium jest `0`.
- Robot nie zastępuje telefonu alarmowego ani opieki.

## Stan i znane ograniczenia

- Program i płytka REV 1.2 działają w zbudowanym robocie.
- Uchwyt `uchwyt_LD2420.stl` jest wydrukowany i ekrany do niego pasują (płytka ekranu o średnicy 37,88 mm, gniazdo 38,5 mm).
- **Pozostałe części obudowy humanoidalnej są sprawdzone tylko w modelu 3D.** Moduły GC9A01 różnią się wymiarami, więc najpierw wydrukuj `probka_gniazda_ekranu.stl` i przymierz swój ekran.
- W obudowie v4 gniazda ekranów mają 37,8 mm. Zmierzony moduł miał 37,88 mm, więc może wymagać podszlifowania.
- Przed zamówieniem płytki porównaj obudowę PAM8302A (MSOP-8), raster nóżek LD2420 (2,54 mm) i bezpiecznika (5,1 mm) ze swoimi elementami.
- Robot obsługuje radar LD2420. W obudowie humanoidalnej jest dla niego `uchwyt_LD2420.stl`. `uchwyt.stl`, płyta 3MF nr 6 i instrukcja dotyczą LD2450, którego program jeszcze nie obsługuje.

## Licencja

- **Program** (`firmware`): [GPL-3.0-or-later](LICENSE) z wyjątkiem dla bibliotek Espressif.
- **Płytka i obudowy** (`pcb`, `obudowa`): [CC BY-NC-SA 4.0](pcb/LICENSE). Możesz zbudować robota dla siebie i przerabiać projekt, ale nie w celach komercyjnych. W sprawie sprzedaży zapytaj autora.

Szczegóły i cudze składniki: [LICENCJE.md](LICENCJE.md).
