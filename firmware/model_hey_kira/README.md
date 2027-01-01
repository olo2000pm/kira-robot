# Model „Hey Kira”

`srmodels_heykira.bin` to paczka modeli dla partycji `model`, adres `0xC10000`. Wgrywa się ją raz, przez USB:

```
esptool --chip esp32s3 write_flash 0xC10000 srmodels_heykira.bin
```

- **Autor modeli:** Espressif Systems, projekt [esp-sr](https://github.com/espressif/esp-sr). Modele są niezmienione, tylko spakowane w jeden plik skryptem `pack_model.py` z esp-sr.
- **Zawartość:** `wn9_heykira_tts3` („Hey Kira”), `mn7_en`, `vadnet1_medium`, `fst`.
- **Licencja:** ESPRESSIF MIT, plik [LICENSE](LICENSE). Tylko na układy Espressif.
- **Użycie komercyjne:** esp-sr wymaga, żeby najpierw upewnić się co do praw do słowa budzącego.

SHA-256: `6d82ed25df615349290681a0ea503ea54e0cf08bb75c2332b35b2d1183e150b7`
