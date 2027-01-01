// SPDX-FileCopyrightText: 2026-2027 olo2000pm
// SPDX-License-Identifier: GPL-3.0-or-later
// Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
// Piny plytki "Alexa" REV 1.2 (projekt: pcb/Alexa.kicad_pcb)
#pragma once

// oczy: SPI2, wspolny DC; usta: osobna magistrala SPI3; wspolny RESET
#define TFT_RST     9
#define OCZY_SCK    12
#define OCZY_MOSI   11
#define OCZY_DC     10
#define CS_LEWE     14   // CN3 "OKO LEWE"
#define CS_PRAWE    15   // CN2 "OKO PRAWE"
#define USTA_SCK    18
#define USTA_MOSI   17
#define USTA_DC     8
#define USTA_CS     21

// przetwornik PCM5102A i wzmacniacz PAM8302
#define DAC_BCLK    4
#define DAC_LRCK    5
#define DAC_DATA    6
#define DAC_UNMUTE  7    // XSMT: HIGH = gra
#define AMP_ON      2    // PAM8302 SD: HIGH = wlaczony

// mikrofon I2S (CN6), zasilany przez P-MOSFET Q1
#define MIC_BCLK    47
#define MIC_WS      1
#define MIC_SD      42
#define MIC_EN      16   // LOW = mikrofon zasilony

#define PIN_BTN     39   // przycisk do GND
#define PIN_RADAR   38   // LD2420 OT2: HIGH = ktos jest
