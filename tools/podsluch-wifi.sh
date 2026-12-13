#!/bin/zsh
# Podsłuch CAN przez WiFi: zapisuje każdą ramkę z płytki AUTO do pliku na laptopie.
# Przed uruchomieniem: na płytce włączona sieć „Leon-OTA” (przytrzymanie ⟳ na kierownicy przez 5 s
# przy włączonym zapłonie). Laptop na czas podsłuchu traci internet. Koniec: Ctrl+C albo po podanej
# liczbie sekund, np. `tools/podsluch-wifi.sh 600` (10 minut); potem laptop sam wraca do zwykłego WiFi.
# Plik ląduje poza repo (~/Documents/LeonCAN-logi), bo ramki z auta zawierają VIN.
KAT=${0:A:h}/../firmware/leon
HASLO=$(sed -n 's/.*HASLO_OTA "\(.*\)".*/\1/p' $KAT/sekrety.h)
LOGI=~/Documents/LeonCAN-logi
mkdir -p $LOGI
PLIK=$LOGI/podsluch-wifi-$(date +%Y-%m-%d-%H%M%S).txt

wroc() {
  kill $NC $TAIL 2>/dev/null; pkill -f "tail -f $PLIK" 2>/dev/null
  echo "\nWracam do zwykłego WiFi..."
  networksetup -setairportpower en0 off; sleep 3; networksetup -setairportpower en0 on
  echo "Zapisano: $PLIK ($(grep -cv '^#' $PLIK 2>/dev/null) ramek)"
  exit 0
}
trap wroc INT TERM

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
[[ $ip == 192.168.4.* ]] || { echo "Nie udało się połączyć z Leon-OTA (czy sieć na płytce jest włączona?)"; wroc; }

echo "Słucham (Ctrl+C kończy${1:+, sam skończę po $1 s}). Co sekundę linia '#' z liczbą ramek:"
# -d: nie czytaj z klawiatury (inaczej nc od razu zamyka swoją stronę i płytka przestaje wysyłać)
nc -d 192.168.4.1 2323 > $PLIK &
NC=$!
tail -f $PLIK | grep --line-buffered '^#' &
TAIL=$!
if [[ -n $1 ]]; then
  for i in {1..$1}; do kill -0 $NC 2>/dev/null || break; sleep 1; done
else
  wait $NC
fi
wroc
