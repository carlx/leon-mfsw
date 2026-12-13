# Bluetooth audio za radiem: luźne notatki

Burza mózgów z 2026-11-28. Nic nie jest jeszcze ustalone ani kupione.

## Jak jest teraz

- W podłokietniku jest gniazdo AUX (jack). Wpięty jest w nie odbiornik Bluetooth z męskim
  jackiem, zasilany przez USB z gniazda zapalniczki w podłokietniku.
- Gniazdo AUX w podłokietniku to tylko przedłużacz: przewody idą z niego do tyłu radia, do
  kostki quadlock. Odbiornik można więc przenieść za radio i wpiąć w te same przewody.

## Wariant 1: przenieść obecny odbiornik za radio (prościej)

```
 iPhone ))) odbiornik BT ──jack──▶ przewody AUX ──▶ radio (wejście AUX)
                 ▲ USB 5V
   12V po stacyjce ─▶ bezpiecznik ─▶ MP1584 (5V) ─┬─▶ odbiornik BT
                                                  └─▶ ESP32 (Kierownica Leon)
```

- **Dźwięk:** krótki kabel z żeńskim gniazdem jack, wpięty w przewody AUX przy radiu, albo
  przejściówka AUX do quadlocka. Dokładne piny ustalić ze zdjęcia złącza za radiem.
- **Zasilanie:** z tej samej przetwornicy co ESP32. MP1584 daje do ok. 3 A, a odbiornik bierze
  ok. 0,1 A. Zwalnia się przy tym gniazdo zapalniczki i znika kabel w podłokietniku.
- **Możliwy szum** (buczenie zmieniające się z obrotami silnika): masa w tym samym punkcie co
  radio. Jeśli to nie wystarczy, izolator pętli masy (ok. 15 zł) między jackiem a radiem.
- **Gniazdo w podłokietniku:** lepiej je wtedy odłączyć, bo dwa źródła na tych samych
  przewodach będą się mieszać.
- **Zasięg:** za radiem jest metal, więc sygnał może być trochę słabszy. Zwykle wystarcza, bo
  telefon jest pół metra dalej.

## Wariant 2: ESP32 jako odbiornik Bluetooth (ciekawiej)

Obecne płytki (ESP32-D0WD-V3) obsługują klasyczny Bluetooth z muzyką (A2DP). ESP32 może sam
być „głośnikiem Bluetooth” dla iPhone'a.

```
 iPhone ))) ESP32 (A2DP + AVRCP) ──I2S──▶ PCM5102A (przetwornik audio) ──▶ AUX radia
                  ▲
             CAN: przyciski kierownicy
```

- **Jedno urządzenie zamiast dwóch:** iPhone łączy się z „Leonem” tylko jako z audio.
- **Przyciski kierownicy idą tym samym połączeniem** (AVRCP, standardowy kanał sterowania
  muzyką w Bluetooth), więc pilot BLE HID przestaje być potrzebny. To połączenie jest zwykle
  stabilniejsze, a po włączeniu stacyjki iPhone łączy się z nim sam.
- **Przy okazji przychodzi tytuł i wykonawca utworu.** Teraz nie ma gdzie go pokazać, ale dane
  będą.
- **Do dokupienia:** moduł PCM5102A (I2S DAC), ok. 15–25 zł. Wbudowany przetwornik ESP32 gra
  za słabo do muzyki.
- **Minusy:** więcej pracy w firmware (np. biblioteka ESP32-A2DP) i nowy test na biurku.
  Jakość dźwięku powinna być co najmniej taka jak z taniego odbiornika.

## Wniosek na teraz

- Na początek wariant 1: to w zasadzie przełożenie kabla i wspólne zasilanie.
- Wariant 2, jeśli ma być jedno porządne urządzenie zamiast pilota i osobnego odbiornika. Da się
  go sprawdzić na biurku na obecnych płytkach z dokupionym PCM5102A.

## Aktualizacja 11.12.2026

- Odbiornik w podłokietniku: z AliExpress, Bluetooth 5.4, jack 3,5 mm, zasilanie USB.
- AUX z podłokietnika najpewniej idzie do niebieskiego bloku C kostki radia: 8 = L, 9 = P,
  2 = masa audio (z naklejki radia). Potwierdzić piskiem: kabel jack–jack w gniazdo w
  podłokietniku, a z drugiej strony szpilki w niebieskim bloku.
- **Uwaga do wariantu 1:** plan zasilania ESP32 zmienił się na stałe 12 V z pinu 15 i usypianie.
  Odbiornik zasilany z tej samej przetwornicy działałby cały czas, więc rozładowywałby akumulator,
  a iPhone łączyłby się z nim w garażu. Trzeba więc albo zostawić go na USB w podłokietniku,
  albo żeby ESP32 włączał mu zasilanie (moduł z tranzystorem MOSFET), albo przejść na wariant 2.
- Pilot BLE (ESP32) i odbiornik audio mogą być połączone z iPhone'em jednocześnie, bez konfliktu.

## Ustalenia 13.12.2026 (realizacja po zakupie PCM5102A)

Wybrany wariant 2. ESP32 zamontowane za radiem i działa (zasilanie po stacyjce przez rozgałęźnik
w gnieździe 42, nie z pinu 15, więc uwaga o stałym 12 V z 11.12 jest nieaktualna).

**Moduł:** [Mikrobot PCM5102A + zworki](https://allegro.pl/produkt/konwerter-mikrobot-pcm5102a-dekoder-dac-stereo-do-yoradio-zworki-289e53c2-bef8-486c-bec5-3d4987a5b680?offerId=17783128490),
15,94 zł (13.12.2026). Przychodzi bez zalutowanych zworek H1L–H4L i z luźną listwą goldpin.
Ustawić: FLT = L, DEMP = L, XSMT = H, FMT = L, od przodu SCK do GND. Sprawdzić na zdjęciu płytki.
Połączenia: VIN, GND, BCK → GPIO26, LCK → GPIO25, DIN → GPIO22.

**Dźwięki i komunikaty przez PCM5102A (do zrobienia razem z modułem):**
- **Ostrzeżenie o akumulatorze** (ustalone, robimy):
  - zapłon ON, silnik jeszcze nie pracuje: poniżej ok. 12,2 V „akumulator słaby”, poniżej
    ok. 11,8 V „bardzo słaby”;
  - silnik pracuje: poniżej ok. 13 V „alternator nie ładuje” (normalnie 13,8–14,5 V);
  - źródło napięcia: ramka CAN 0x571, bajt 0 (hipoteza z podsłuchu, ok. 5 + 0,05 × wartość V;
    potwierdzić) albo pewniej dzielnik rezystorowy z 12 V do wejścia analogowego ESP32;
  - komunikat: kilka tonów albo krótkie nagranie głosu (ok. 20–30 KB w pamięci);
  - grać z opóźnieniem ok. 5 s po zapłonie (radio startuje dłużej niż ESP32) albo po połączeniu
    iPhone'a.
- Pomysły do potwierdzenia: dźwięk startu, połączenie i rozłączenie iPhone'a, włączenie trybu
  aktualizacji (⟳ 5 s). Ciszej niż muzyka.
- Na postoju ESP32 jest wyłączone, więc akumulatora w nocy nie pilnuje.

**AUX za radiem:**
- Do niebieskiego bloku C wchodzą tylko 3 przewody: czarny, żółty, szaro-fioletowy (zdjęcie
  `kostka-przewody.jpg`). Najpewniej L, P i masa audio (naklejka: 8 L, 9 P, 2 masa).
- **Sprawdzone 13.12.2026: wpięcie jacka NIE przełącza radia na AUX** (wcześniejsze założenie
  błędne). Wtyczka-zaślepka i przełączanie transoptorem odpadają. Dźwięk wpięty lutem w przewody
  AUX za radiem, stary odbiornik wypiąć.
- **Przytrzymanie ⟳ na kierownicy przełącza źródła radia** (ramka 0x5C1, kod 01). Pomysł: ESP32
  sam wysyła tę ramkę po CAN (tryb NORMAL zamiast LISTEN_ONLY), np. po połączeniu iPhone'a
  przełącza radio na AUX. Do tego ESP32 musi wiedzieć, jakie źródło jest teraz: podsłuch z
  włożonym radiem przy przełączaniu źródeł, szukać ramki stanu radia. Wcześniejsze podsłuchy były
  bez radia, więc ramek radia jeszcze nie znamy.

### Wynik podsłuchu z włożonym radiem (13.12.2026, przez WiFi, 65 tys. ramek, ok. 215/s)

- **Radio nie nadaje po CAN, jakie źródło gra.** Przy FM, CD, AUX, AM żadna ramka się nie zmieniła.
  Nowe ID przy włożonym radiu: 0x439 (0B01…, pewnie zarządzanie siecią radia) i 0x661
  (8300000000000000, stałe).
- **Krótkie ⟳ zmienia źródło tylko w obrębie grupy:** z FM → AM, z CD → AUX, z AUX dalej AUX (bez
  płyty). Przyciski grup na radiu: FM, AM, CD/AUX (oraz AUDIO, PROG).
- Wniosek: ESP32 nie wie, na jakim źródle jest radio, a ⟳ z FM nie dojdzie do AUX. Automatyczne
  przełączanie na AUX przez CAN **odpada** (chyba że kiedyś wyjdzie inaczej, np. długie ⟳).
  Radio pamięta ostatnie źródło, więc przy słuchaniu muzyki przez AUX i tak zostaje na AUX.
  Komunikaty (np. słaby akumulator) słychać tylko na AUX.

### (Nieaktualne po podsłuchu) Plan: automatyczne przełączanie radia na AUX przez CAN

1. **Podsłuch przez WiFi** (nowa funkcja programu, wgrana przez OTA): w trybie „Leon-OTA” ESP32
   wysyła odebrane ramki CAN do laptopa, który je zapisuje. Bez wyjmowania radia. Przyda się też
   do podsłuchu w czasie jazdy (temperatura, prędkość, drzwi).
2. **Podsłuch z włożonym radiem:** przełączać źródła (FM, CD, AUX) przyciskiem radia i ⟳ na
   kierownicy, zanotować kolejność źródeł. Szukać ramki stanu radia, która zmienia się ze źródłem.
3. **Funkcja „przełącz na AUX”:** ESP32 wysyła 0x5C1 = 01, potem 00 (jak przytrzymanie ⟳), aż
   ramka stanu radia pokaże AUX. Wywołanie: po połączeniu iPhone'a i przed komunikatem (np. słaby
   akumulator), potem ewentualnie powrót do poprzedniego źródła.
4. **Zapasowo, jeśli ramki stanu nie ma:** stała liczba naciśnięć ⟳ od znanego źródła (mniej
   pewne).
5. **Bezpieczeństwo nadawania:** TWAI w trybie NORMAL tylko na czas wysyłki albo z limitem (np.
   maks. kilka ramek na sekundę, maks. N prób na jedno przełączanie), żadnego nadawania w pętli;
   przy błędach magistrali (bus-off) przestać nadawać do następnego zapłonu.
- Emulacja zmieniarki CD (piny DATA IN/OUT, CLOCK) odrzucona na razie: protokół daje tylko
  numer płyty i utworu bez tytułu, linie 5 V, a radio pewnie wymagałoby przekodowania.
- Możliwy pisk z alternatora: izolator pętli masy (15–25 zł) na wyjściu jack.
- W wariancie 2 sterowanie pójdzie przez AVRCP zamiast BLE HID, więc Siri na ◀ najpewniej
  zniknie. Program zajmuje już 92% partycji, więc trzeba sprawdzić, czy A2DP i OTA się zmieszczą.

## Do sprawdzenia

1. Zdjęcie kostki quadlock za radiem: które przewody to AUX (L, P, masa) i czy jest przewód
   wykrywania wtyczki.
2. Czy radio samo przełącza się na AUX po włożeniu wtyczki, czy trzeba wybrać źródło ręcznie.
3. Skąd wziąć 12 V po stacyjce za radiem (to samo co dla ESP32).
