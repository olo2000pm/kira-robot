#!/bin/bash
# SPDX-FileCopyrightText: 2026-2027 olo2000pm
# SPDX-License-Identifier: GPL-3.0-or-later
# Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
# Wysyla tekst do Kiry (polskie znaki przez plik, bo wiersz polecen Windows je psuje). Uzycie: echo "tekst" | tekst.sh [adres]
curl -s -m 10 -H "X-Kira: 1" --data-urlencode "t@-" "http://${1:-kira.local}/tekst"; echo
