#!/bin/bash
# Wysyla tekst do Kiry (polskie znaki przez plik, bo wiersz polecen Windows je psuje). Uzycie: echo "tekst" | tekst.sh [adres]
curl -s -m 10 -H "X-Kira: 1" --data-urlencode "t@-" "http://${1:-kira.local}/tekst"; echo
