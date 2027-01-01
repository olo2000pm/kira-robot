# Licencje

Copyright (C) 2026-2027 olo2000pm

| Część | Licencja | Pełny tekst |
|---|---|---|
| program i narzędzia (`firmware`) | GPL-3.0-or-later z wyjątkiem opisanym niżej | [LICENSE](LICENSE) |
| płytka (`pcb`) | CC BY-NC-SA 4.0 | [pcb/LICENSE](pcb/LICENSE) |
| obudowy (`obudowa`) | CC BY-NC-SA 4.0 | [obudowa/LICENSE](obudowa/LICENSE) |
| opis i obrazy (`README.md`, `docs`) | CC BY-NC-SA 4.0 | [pcb/LICENSE](pcb/LICENSE) |

W skrócie (wiążące są pełne teksty licencji):

- **Program:** wolno używać, zmieniać i rozpowszechniać, także komercyjnie. Kto przekazuje innym program lub jego przeróbkę, musi udostępnić kod na tej samej licencji. Program jest udostępniany bez gwarancji.
- **Płytka i obudowy:** wolno wykonać, zmieniać i udostępniać w celach niekomercyjnych, z podaniem autora (`olo2000pm`) i na tej samej licencji. Na użycie komercyjne potrzebna jest osobna zgoda autora. Ta licencja nie jest licencją open source ani open hardware.

## Wyjątek dla bibliotek Espressif

Rozpoznawanie „Hey Kira” używa biblioteki esp-sr, której licencja pozwala na użycie tylko na układach Espressif. Dlatego autor daje dodatkowe zezwolenie:

> Additional permission under GNU GPL version 3 section 7
>
> If you modify this Program, or any covered work, by linking or combining it with the Espressif libraries esp-sr, ESP-IDF or the Arduino core for ESP32 (or modified versions of those libraries), containing parts covered by the terms of their own licenses, the licensors of this Program grant you additional permission to convey the resulting work. Corresponding Source for a non-source form of such a combination need not include the source code for the parts of those libraries that are not available in source form.

## Cudze składniki

Zachowują własne licencje i nie obejmują ich licencje powyżej:

- `firmware/robot_kira/zegar_obrazy.h`: cyfry i napisy z kroju Montserrat Bold, SIL Open Font License 1.1
- `firmware/robot_kira/google_roots.h`: publiczne certyfikaty główne Google Trust Services i GlobalSign
- `firmware/model_hey_kira`: modele Espressif esp-sr, licencja [ESPRESSIF MIT](firmware/model_hey_kira/LICENSE), tylko na układy Espressif
- biblioteki pobierane osobno: ArduinoJson (MIT), Arduino core dla ESP32 i ESP-IDF, esp-sr (licencja Espressif)
