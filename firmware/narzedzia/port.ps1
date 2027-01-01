# SPDX-FileCopyrightText: 2026-2027 olo2000pm
# SPDX-License-Identifier: GPL-3.0-or-later
# Dodatkowe zezwolenie dla bibliotek Espressif: LICENCJE.md
# Wysyla polecenia do robota i czyta odpowiedzi (bez resetu plytki).
# Uzycie: powershell -ExecutionPolicy Bypass -File port.ps1 COM13 "m 3|2;?|1"   -> polecenie|ile sekund czekac; kolejne po sredniku
param([string]$Port = "COM13", [string]$Polecenia = "?|2")
$p = New-Object System.IO.Ports.SerialPort $Port, 115200
$p.Encoding = [System.Text.Encoding]::UTF8
$p.DtrEnable = $false; $p.RtsEnable = $false
$p.Open()
foreach ($c in $Polecenia.Split(";")) {
  $x = $c.Split("|"); $p.Write($x[0] + "`n")
  $end = (Get-Date).AddSeconds([double]$x[1])
  while ((Get-Date) -lt $end) { $t = $p.ReadExisting(); if ($t) { Write-Output $t.TrimEnd() }; Start-Sleep -Milliseconds 100 }
}
$p.Close()
