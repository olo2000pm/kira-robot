#!/bin/bash
# SPDX-FileCopyrightText: 2026-2027 olo2000pm
# SPDX-License-Identifier: GPL-3.0-or-later
# Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
# Podpisuje program robota i wgrywa go przez Wi-Fi (bez hasla).
# Uzycie: wgraj_wifi.sh <klucz_prywatny.pem> <plik.bin> [adres]
K="$1"; P="$2"; R="http://${3:-kira.local}"
[ -f "$K" ] && [ -f "$P" ] || { echo "Uzycie: wgraj_wifi.sh klucz_prywatny.pem plik.bin [adres]"; exit 1; }
S=$(openssl dgst -sha256 -sign "$K" "$P" | od -An -tx1 | tr -d ' \n')
[ -n "$S" ] || { echo "Nie udalo sie podpisac pliku"; exit 1; }
curl -sS -m 180 -H "X-Kira: 1" -H "X-Podpis: $S" -F "plik=@$P" -w " [%{http_code}, %{time_total} s]\n" "$R/aktualizacja?n=$(stat -c %s "$P")"
