#!/bin/zsh
# Podsłuch CAN przez WiFi: zapisuje każdą ramkę z płytki AUTO do pliku na laptopie.
# Przed uruchomieniem: na płytce włączona sieć „Leon-OTA” (przytrzymanie ⟳ na kierownicy przez 5 s
# przy włączonym zapłonie). Laptop na czas podsłuchu traci internet przez WiFi (internet może iść
# kablem z iPhone'a). Koniec: Ctrl+C albo po podanej liczbie sekund, np. `tools/podsluch-wifi.sh 600`
# (10 minut); potem laptop sam wraca do zwykłego WiFi.
# Gdy dane przestają płynąć (laptop wypadł z sieci płytki), skrypt sam łączy się od nowa i dopisuje do
# tego samego pliku; każdą przerwę opisuje linia "# LAPTOP PRZERWA ...".
# Plik ląduje poza repo (~/Documents/LeonCAN-logi), bo ramki z auta zawierają VIN.
KAT=${0:A:h}/../firmware/leon
HASLO=$(sed -n 's/.*HASLO_OTA "\(.*\)".*/\1/p' $KAT/sekrety.h)
LOGI=~/Documents/LeonCAN-logi
mkdir -p $LOGI
PLIK=$LOGI/podsluch-wifi-$(date +%Y-%m-%d-%H%M%S).txt
: > $PLIK
CISZA=6          # tyle sekund bez nowych danych = przerwa, łącz od nowa
NC=""
PRZERW=0

wroc() {
  [[ -n $NC ]] && kill $NC 2>/dev/null
  kill $TAIL 2>/dev/null; pkill -f "tail -f $PLIK" 2>/dev/null
  echo "\nWracam do zwykłego WiFi..."
  networksetup -setairportpower en0 off; sleep 3; networksetup -setairportpower en0 on
  echo "Zapisano: $PLIK ($(grep -cv '^#' $PLIK 2>/dev/null) ramek, przerw: $PRZERW)"
  exit 0
}
trap wroc INT TERM

w_sieci_plytki() { [[ $(ipconfig getifaddr en0 2>/dev/null) == 192.168.4.* ]]; }

polacz() {   # dołącz do Leon-OTA (kilka prób); 0 = udało się
  w_sieci_plytki && return 0
  for i in {1..8}; do
    (( SECONDS < ${KONIEC:-999999} )) || return 1
    networksetup -setairportnetwork en0 Leon-OTA "$HASLO" | grep -q . || break
    echo "Jeszcze nie widzę Leon-OTA, próbuję ponownie ($i/8)..."
    # po kilku próbach wyłącz i włącz WiFi w Macu: wymusza świeże skanowanie sieci
    if [[ $i == 3 || $i == 6 ]]; then networksetup -setairportpower en0 off; sleep 2; networksetup -setairportpower en0 on; fi
    sleep 4
  done
  for i in {1..20}; do w_sieci_plytki && return 0; sleep 1; done
  return 1
}

echo "Łączę laptopa z siecią Leon-OTA..."
polacz || { echo "Nie udało się połączyć z Leon-OTA (czy sieć na płytce jest włączona?)"; wroc; }

echo "Słucham (Ctrl+C kończy${1:+, sam skończę po $1 s}). Co sekundę linia '#' z liczbą ramek:"
tail -f $PLIK | grep --line-buffered '^#' &
TAIL=$!
KONIEC=$(( SECONDS + ${1:-999999} ))
while (( SECONDS < KONIEC )); do
  # -d: nie czytaj z klawiatury (inaczej nc od razu zamyka swoją stronę i płytka przestaje wysyłać)
  nc -d 192.168.4.1 2323 >> $PLIK &
  NC=$!
  rozmiar=$(stat -f %z $PLIK); ostatnio=$SECONDS
  while (( SECONDS < KONIEC )) && kill -0 $NC 2>/dev/null; do
    sleep 1
    teraz=$(stat -f %z $PLIK)
    if (( teraz != rozmiar )); then rozmiar=$teraz; ostatnio=$SECONDS; fi
    (( SECONDS - ostatnio >= CISZA )) && break
  done
  (( SECONDS >= KONIEC )) && break
  kill $NC 2>/dev/null; NC=""
  PRZERW=$(( PRZERW + 1 ))
  echo "# LAPTOP PRZERWA $PRZERW $(date +%H:%M:%S) wifi: $(networksetup -getairportnetwork en0 | sed 's/^Current Wi-Fi Network: //') ip: $(ipconfig getifaddr en0 || echo brak)" >> $PLIK
  # Zawsze od czysta: po przerwie Mac potrafi trzymać stary adres z sieci płytki, choć płytka zdążyła
  # ją zrestartować; połączenie na takim stanie zrywa się po 2 s (test z zaporą 13.12.2026).
  networksetup -setairportpower en0 off; sleep 1; networksetup -setairportpower en0 on
  polacz || { sleep 3; continue; }
done
wroc
