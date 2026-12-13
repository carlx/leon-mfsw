#!/bin/zsh
# Wgrywa firmware/leon na płytkę przez WiFi (OTA).
# Przed uruchomieniem: na płytce włączona sieć „Leon-OTA” (przytrzymanie ⟳ na kierownicy przez 5 s
# przy włączonym zapłonie albo polecenie "OTA ON" przez USB). Laptop na chwilę traci internet.
set -e
KAT=${0:A:h}/../firmware/leon
HASLO=$(sed -n 's/.*HASLO_OTA "\(.*\)".*/\1/p' $KAT/sekrety.h)
ESPOTA=$(ls ~/Library/Arduino15/packages/esp32/hardware/esp32/*/tools/espota.py | tail -1)
BUD=$(mktemp -d)
arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs --output-dir $BUD $KAT | grep "Sketch uses"
echo "Łączę laptopa z siecią Leon-OTA..."
# Mac czasem nie widzi jeszcze sieci płytki (świeżo po włączeniu WiFi): kilka prób
for i in {1..8}; do
  networksetup -setairportnetwork en0 Leon-OTA "$HASLO" | grep -q . || break
  echo "Jeszcze nie widzę Leon-OTA, próbuję ponownie ($i/8)..."
  # po kilku próbach wyłącz i włącz WiFi w Macu: wymusza świeże skanowanie sieci
  if [[ $i == 3 || $i == 6 ]]; then networksetup -setairportpower en0 off; sleep 2; networksetup -setairportpower en0 on; fi
  sleep 4
done
for i in {1..20}; do ip=$(ipconfig getifaddr en0 || true); [[ $ip == 192.168.4.* ]] && break; sleep 1; done
[[ $ip == 192.168.4.* ]] || { echo "Nie udało się połączyć z Leon-OTA (czy sieć na płytce jest włączona?)"; exit 1; }
set +e
python3 -I $ESPOTA -i 192.168.4.1 -p 3232 --auth="$HASLO" -f $BUD/leon.ino.bin -r 2>&1 | tee $BUD/espota.log
WYNIK=${pipestatus[1]}
# Płytka po wgraniu od razu się restartuje i wyłącza sieć, więc espota czasem nie dostaje
# ostatniego „OK”, choć program jest już wgrany (test 13.12.2026).
if [[ $WYNIK != 0 ]] && grep -q "after upload completion" $BUD/espota.log; then
  echo "Program wysłany w całości, płytka nie potwierdziła tylko końca: PRAWDOPODOBNIE WGRANE."
  echo "Sprawdzenie: ⟳ 5 s i tools/podsluch-wifi.sh 10 (pierwsza linia pokazuje wersję)."
  WYNIK=0
fi
[[ $WYNIK == 0 ]] || echo "Diagnostyka: $(networksetup -getairportnetwork en0), IP $(ipconfig getifaddr en0)"
echo "Wracam do zwykłego WiFi..."
networksetup -setairportpower en0 off; sleep 3; networksetup -setairportpower en0 on
[[ $WYNIK == 0 ]] && echo "GOTOWE: program wgrany, płytka się restartuje." || echo "BŁĄD wgrywania (kod $WYNIK)."
exit $WYNIK
