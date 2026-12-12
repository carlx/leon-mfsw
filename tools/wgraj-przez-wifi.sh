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
networksetup -setairportnetwork en0 Leon-OTA "$HASLO"
for i in {1..20}; do ip=$(ipconfig getifaddr en0 || true); [[ $ip == 192.168.4.* ]] && break; sleep 1; done
[[ $ip == 192.168.4.* ]] || { echo "Nie udało się połączyć z Leon-OTA (czy sieć na płytce jest włączona?)"; exit 1; }
set +e
python3 -I $ESPOTA -i 192.168.4.1 -p 3232 --auth="$HASLO" -f $BUD/leon.ino.bin -r
WYNIK=$?
echo "Wracam do zwykłego WiFi..."
networksetup -setairportpower en0 off; sleep 3; networksetup -setairportpower en0 on
[[ $WYNIK == 0 ]] && echo "GOTOWE: program wgrany, płytka się restartuje." || echo "BŁĄD wgrywania (kod $WYNIK)."
exit $WYNIK
