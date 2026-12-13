# Handoff: stan projektu (aktualizacja 2026-12-13)

## Gdzie jesteśmy

- Części dotarły. Obie płytki ESP32 są sprawne (ESP32-D0WD-V3, CP2102, micro-USB).
- **Test na biurku działa w całości (27.11.2026):**
  aplikacja LeonCAN na Macu → USB → ESP32 „kierownica” → CAN → ESP32 „auto” → BLE HID →
  iPhone, gdzie Spotify reaguje na następny / poprzedni / play-pauza.
- **Aktualnie (12.12.2026):** podsłuch w aucie zrobiony, kody przycisków wpisane, test z iPhone'em
  działa, zasilanie po stacyjce poprowadzone, przetwornica ustawiona, OTA działa. **Następny krok:
  montaż za radiem, plan i lista w `docs/montaz.md`.** Szczegóły dnia niżej w tym pliku.
- **13.12.2026: zamontowane w aucie i działa, radio włożone.** Luty na przewodach za czarnym
  blokiem: 9 CAN-H pomarańczowo-fioletowy, 10 CAN-L pomarańczowo-brązowy (Duponty żeńskie do
  modułu), 12 masa gruby brązowy → IN− przetwornicy (w komorze radia nie ma śrubki do masy).
  Zmierzone na końcówkach Duponta przy zapłonie: CAN-H ok. 2,2 V, CAN-L ok. 2,8 V.
  Przytrzymanie ⟳ 5 s w aucie sprawdzone 13.12.2026: sieć „Leon-OTA” widoczna (radio może przy
  tym zmienić źródło). Zostało: bezpiecznik 7,5 A → 2–3 A.
- **13.12.2026 nowy program (test na płytce KIEROWNICA, jeszcze nie w aucie):**
  - podsłuch przez WiFi: w trybie „Leon-OTA” port 2323, każda ramka z czasem;
    `tools/podsluch-wifi.sh [sekundy]`, plik w `~/Documents/LeonCAN-logi` (poza repo, VIN);
    na biurku 98–99 ramek/s bez strat;
  - powrót do poprzedniej wersji: program wgrany przez WiFi potwierdza się sam po 20 s z ramkami
    CAN; zawieszenie lub restart wcześniej = powrót do poprzedniej (sprawdzone: app0 → reset → app1);
  - naprawiony błąd wgrywania przez WiFi: abort() przy 1–11% (pierwszy printf sterownika WiFi w
    trakcie zapisu flash) i zerwane połączenie przy 7% (Bluetooth na czas wgrywania wyłączany).
    **Program w aucie ma jeszcze ten błąd:** wgranie do auta może się nie udać za pierwszym razem
    (płytka wtedy wraca do starej wersji, nic się nie psuje), powtarzać do skutku;
  - Mac przełączony na „Leon-OTA” nie ma internetu przez WiFi. **Rozwiązanie (sprawdzone
    13.12.2026): iPhone kablem USB z Hotspotem osobistym** (dane komórkowe włączone) i w Ustawieniach
    → Sieć kolejność usług **iPhone USB nad Wi-Fi**. Wtedy internet idzie kablem, WiFi jest wolne dla
    płytki i Claude sam uruchamia skrypty. Bez kabla: skrypty uruchamia użytkownik (`! …`).
  - espota czasem zgłasza „No response after upload completion”, choć program jest wgrany (płytka od
    razu się restartuje). Skrypt pisze wtedy „PRAWDOPODOBNIE WGRANE”; sprawdzenie: podsłuch WiFi,
    pierwsza linia `# WERSJA <data> <godzina> <app0|app1> <OK|DO_SPRAWDZENIA>`.
- **Następny etap: PCM5102A** (muzyka przez ESP32 i komunikaty, w tym ostrzeżenie o słabym
  akumulatorze). Plan w `docs/notatki-bluetooth-audio.md`, sekcja „Ustalenia 13.12.2026”.
- **Też w planie:** automatyczne przełączanie radia na AUX przez CAN (ESP32 wysyła ⟳), najpierw
  podsłuch przez WiFi z włożonym radiem. Wpięcie jacka NIE przełącza radia na AUX.
- ~~Auto stoi na dworze, zima: podsłuch przesunięty na wiosnę~~ (nieaktualne, zrobione 12.12.2026).

## Narzędzia i dodatkowe części (kupione na Allegro 06.12.2026, w drodze)

| Co | Do czego |
|---|---|
| Stacja lutownicza **WEP 937D** 60 W, groty 900M | lutowanie; przewody i piny ok. 320–350 °C |
| Cyna Cynel **Sn60Pb40 1 mm** z topnikiem (16 g) | lutowanie (ołowiowa: myć ręce, wietrzyć) |
| Aktywna kalafonia AG AGT-034 (40 g) | lutowanie stalowych szpilek i trudnych miejsc |
| Czyścik mosiężny do grotów 08B | czyszczenie grota |
| Plecionka do cyny 2 mm | zdejmowanie nadmiaru cyny |
| Multimetr **UNI-T UT-33C+** (z przewodami) | pomiary za radiem, ustawienie MP1584 na 5,0 V |
| Przewody z krokodylkami, 5 szt. | wolne ręce przy pomiarach, połączenia na biurku |
| Oprawka bezpiecznika **mini**, hermetyczna, przewód 1 mm² | bezpiecznik na +12 V w aucie |
| Klucze do wyjmowania radia VW/Seat, 4 szt. | wyjęcie radia SE 359 |

- **08.12.2026 multimetr dotarł i działa.** Pomiar CANH–CANL: oba moduły połączone (oba z
  rezystorem 120 Ω) 58 Ω (2 × 120 Ω równolegle), jeden moduł sam 120 Ω. Rezystory i połączenie OK.
- Do pomiarów od tyłu kostki: szpilki krawieckie z przylutowanymi przewodami (zaizolowane
  koszulką, odsłonięty tylko czubek). Rurki termokurczliwe są.
- **Brakuje:** bezpiecznika mini **2–3 A** do oprawki (stacja benzynowa / sklep motoryzacyjny,
  1–2 zł) i ściągacza izolacji (opcjonalnie).
- **Odłożone:** PCM5102A do Wariantu 2 (Bluetooth audio), najlepiej z Allegro (mikrobot_pl).
- Przed wyjmowaniem radia sprawdzić, czy ma 4 poziome szczeliny (po 2 z boku), i mieć kod radia.

## Pliki

| Ścieżka | Co to |
|---|---|
| `firmware/leon/leon.ino` | firmware docelowy (wgrany na obie płytki); rola wybierana po MAC |
| `firmware/can-test/can-test.ino` | pierwszy test CAN + diagnostyka pinu GPIO4 (CRX); niewgrany |
| `tools/leon-can/LeonCAN.swift`, `build.sh` | aplikacja na Maca: lewa połowa „Kierownica”, prawa „Auto” (log, status BT) |
| `docs/schemat-biurko.md` | schemat testu na biurku z kolorami przewodów (Mermaid + ASCII) |
| `docs/notatki-bluetooth-audio.md` | luźne notatki: odbiornik Bluetooth audio za radiem (2 warianty) |
| `docs/ustalenia.md`, `docs/polaczenia.md`, `docs/zamowienie.md` | plan, połączenia, zamówienie |

**Nic nie jest zacommitowane** poza pierwszym commitem `58ae960`. Commit tylko na wyraźną
prośbę, bez push. `.DS_Store` nie commitować.

## Jak uruchomić

- **Firmware:** arduino-cli, rdzeń `esp32:esp32@4.0.0`, FQBN `esp32:esp32:esp32`.
  ```
  arduino-cli compile --fqbn esp32:esp32:esp32 firmware/leon
  arduino-cli upload  --fqbn esp32:esp32:esp32 -p /dev/cu.usbserial-XXXX firmware/leon
  ```
  Nazwy portów zmieniają się po przepięciu, dlatego rolę rozpoznaje się po MAC
  (kierownica: `64:89:14:4d:0a:24`, AUTO: `b4:a6:4a:73:01:34`; **role zamienione 12.12.2026**, żeby
  AUTO miało moduł CAN bez rezystora; iPhone musi sparować się od nowa z nową płytką AUTO). esptool 5.7.0 z brew (`esptool flash-id`).
- **Aplikacja:** `tools/leon-can/build.sh && open tools/leon-can/build/LeonCAN.app`. Aplikacja
  trzyma oba porty, więc przed wgrywaniem firmware trzeba ją zamknąć. Otwarcie portu resetuje
  ESP32.
- **Protokół przez USB (115200):**
  - `WHO` → `ROLE KIEROWNICA|AUTO`;
  - kierownica: `BTN NEXT|PREV|RIGHT|LEFT|VOLUP|VOLDOWN|MUTE|MODE` → CAN 0x5C1 [kod,0], po 150 ms
    [0,0];
  - auto: `TEST <akcja>`, `BT ON|OFF`, w logu linie `RX ...`, `DIAG ...`;
  - obie: `SPEED 50|100|125|250|500|AUTO` (AUTO: po 1,5 s słuchania na każdej, tylko nasłuch);
  - auto: `SNIFF ON|OFF` → linie `F <ID> <hex>` (tylko gdy dane się zmieniły), co sekundę
    `N <ID> <ile>` i `S <ramek> <pominięte> <ile ID>`;
  - kierownica: `SZUM ON|OFF`: udawany ruch auta co 100 ms (0x280, 0x35B, 0x470 zmyślone, 0x5C1 00 00).
- **Podsłuch w aplikacji** (zakładka „Podsłuch CAN”): tabela ID, 1. „Nagraj tło” 30 s (bajty
  zmieniające się same → szare), 2. znacznik „co naciskam” + przycisk na kierownicy → zdarzenie
  `ID bajt N: stare → nowe`, nowe ID na fioletowo. Prawy klik na ID: ignoruj. Log CSV zapisuje
  się sam do `~/Documents/LeonCAN-logi/podsluch-<data>.csv`.

## Ważne ustalenia techniczne

- **CAN:**
  - 100 kbit/s; GPIO5 → CAN TX, GPIO4 ← CAN RX;
  - auto w trybie LISTEN_ONLY, symulator kierownicy w NO_ACK;
  - **kody przycisków i ID 0x5C1 to na razie zgadywane wartości**: potwierdzić podsłuchem w aucie.
  - Z internetu (06.12.2026, pełnej bazy DBC dla Leona II nie ma): 0x5C1 jako przyciski kierownicy
    na CAN radia 100 kbit/s potwierdzają projekty Axsel/MQBSteeringWheelController (Golf 6:
    02 następny, 03 poprzedni, 06 głośniej, 07 ciszej; ramka 4 bajty, co 100 ms przy trzymaniu)
    i unemployable/Golf-Mk5-RCD330-CAN-Filter (Golf 5). Kody w Leonie mogą być inne: po
    podsłuchu poprawić `PRZYCISKI[]`. Od 06.12.2026 w firmware: NEXT 02, PREV 03, VOLUP 06,
    VOLDOWN 07 (Golf 6), RIGHT 04, LEFT 05, MUTE 08, MODE 09 (umowne).
  - Przypisanie (06.12.2026): ▲▲ następny, ▼▼ poprzedni, **▶ (RIGHT) play/pauza**; reszta zostaje
    w radiu. Tabela i uzasadnienie w `docs/ustalenia.md`.
    opendbc `vw_pq.dbc` ma tylko CAN napędu (np. 0x572 zapłon), bez 0x5C1.
- **Moduł Waveshare SN65HVD230** ma wbudowany rezystor 120 Ω: **przed montażem w aucie go
  zdjąć/odłączyć**. Na biurku i przy teście radia na stole zostaje.
- **iPhone:**
  - parowanie musi być szyfrowane z bondingiem (inaczej iOS ignoruje klawisze);
  - reklama musi mieć nazwę („Kierownica Leon”);
  - po każdej zmianie GATT/deskryptora HID: „Zapomnij to urządzenie” i sparować od nowa.
- Po resecie płytki iPhone łączy się ponownie nawet po ~75 s (do poprawy).

## Zasilanie w aucie (ustalone w rozmowie)

- 12 V → bezpiecznik 2–3 A → MP1584 ustawiony na **5,0 V** (zmierzyć przed podłączeniem
  ESP32!) → pin VIN ESP32. Moduł CAN z pinu 3V3. Wspólna masa.
- Na start wystarczy ładowarka USB do zapalniczki + kabel micro-USB.
- Podczas podsłuchu z laptopem: zasilanie tylko z USB, nigdy z dwóch źródeł naraz.
- **Potwierdzone 10.12.2026: za radiem nie ma 12 V po stacyjce** (tylko stałe, pin 15).
- **Plan zmieniony 11.12.2026 (zgoda użytkownika): zasilanie po stacyjce z bezpiecznika.**
  Rozgałęźnik bezpiecznika (rozmiar dopasować do bezpiecznika z auta, np. mini) w gnieździe
  bezpiecznika po stacyjce w skrzynce z boku deski, w nim bezpiecznik 2 A. Przewód ok. 1–1,5 m
  za deską do komory radia, dalej MP1584 (5,0 V), a z niego ESP32 oraz **odbiornik Bluetooth
  audio przeniesiony z podłokietnika** (USB 5 V, jack do AUX). Masa: pin 12, CAN: piny 9 i 10.
  Po wyjęciu kluczyka wszystko jest bez prądu, więc usypianie nie jest potrzebne.
  **Znaleziony 12.12.2026: bezpiecznik 42 = zapalniczka 20 A, rozmiar standard (ATO), żółty.**
  Bez kluczyka 0 V, przy zapłonie 12 V. Zdjęcie: `docs/bezpiecznik-zapalniczki.jpg` (obok 41 =
  tylna wycieraczka). Do kupienia: rozgałęźnik bezpiecznika **standard (ATO/ATC)** + bezpiecznik
  **2 A standard** (szary). Alternatywa: oprawka na przewód z bezpiecznikiem mini 2 A (Blow 4013,
  użytkownik ma) przy samym gnieździe zapalniczki.
  **Kupione 12.12.2026:** rozgałęźnik standard (jak Amio 02334), kabel głośnikowy 2×1 mm² 1,5 m
  (żyły rozdzielone: jedna = +12 V do skrzynki, druga na krótkie połączenia przy radiu/MP1584), bezpiecznik 7,5 A (tymczasowo; przy 1 mm²
  bezpieczny, docelowo wymienić na 2–3 A standard).
  **Zamontowane 12.12.2026:** kabel przeciągnięty do komory radia, rozgałęźnik w gnieździe 42. Na końcu kabla
  zapłon ON ~12 V (chwilami ~11,x), kluczyk OFF 0 V. Rozgałęźnik siedzi **odwrotnie** (nóżka wspólna po stronie
  zapalniczki: bez bezpiecznika 20 A kabel ma 0 V), bo po obróceniu nie ma miejsca. Działa: kabel chroni 7,5 A,
  ale prąd ESP32 idzie też przez 20 A (przepalony 20 A = ESP32 bez zasilania). Koniec kabla zaizolowany.
  Wyjaśnione: przewód fabryczny rozgałęźnika jest aluminiowy (CCA), kabel głośnikowy miedziany. Lut Cu–CCA
  przy rozgałęźniku ma przejście i 12 V na końcu; zostawiony (0,1 A, odciążyć opaską). Jeśli ESP32 będzie się
  restartować / gubić BT: najpierw ten lut → wymienić na złączkę doczołową zaciskaną (kabel 1 mm² złożony na pół).
  **MP1584 (12.12.2026):** przylutowane wyjście Dupont (OUT+ czerwony, OUT− czarny, żeńskie końce na VIN/GND
  ESP32) i wejście z miedzianego przewodu 1 mm² (IN+ / IN−, ok. 15 cm, do połączenia w aucie). Ustawiona na
  **5,07 V** z zasilacza 12 V 0,5 A (fabrycznie było ok. 10 V). Pola: od spodu IN po lewej, OUT po prawej
  (zdjęcia w artefakcie „Wtyczka radia”).
  Test na biurku 12.12.2026: zasilacz 12 V → MP1584 → ESP32 AUTO (VIN = 1. pin od USB, GND = 2.): dioda świeci,
  iPhone połączył się z „Kierownica Leon”. Zasilanie gotowe do montażu.

**Aktualizacja przez WiFi (OTA), 12.12.2026, wgrane na AUTO i sprawdzone na biurku:**
- Partycje: **`PartitionScheme=min_spiffs`** (1,9 MB na program, z OTA). Pełne FQBN:
  `esp32:esp32:esp32:PartitionScheme=min_spiffs`. Program zajmuje 92% (1,81 MB).
- WiFi na co dzień wyłączone. **Przytrzymanie ⟳ przez 5 s** (kod 0x01; jeszcze niesprawdzone w aucie) albo
  polecenie USB `OTA ON` włącza sieć **„Leon-OTA”** (płytka 192.168.4.1, port 3232). Sama się wyłącza po 10 min.
- Hasło sieci i OTA w `firmware/leon/sekrety.h` (w `.gitignore`; wzór `sekrety.h.przyklad`).
- Wgrywanie: **`tools/wgraj-przez-wifi.sh`** (kompiluje, łączy laptopa z Leon-OTA, espota, wraca do WiFi).
  Test: wgranie 23 s, restart, iPhone połączył się ponownie.
- W tym samym programie **`AUTO_POTWIERDZA_RAMKI 0`** (ESP32 znowu tylko słucha; radio musi być wpięte).
- **Płytka KIEROWNICA ma jeszcze stary program** (stare kody, bez OTA): przeprogramować przez USB z min_spiffs.
- Zapas (dawny plan z 10.12.2026): stałe 12 V z pinu 15 radia + usypianie ESP32 przy ciszy na CAN,
  jak robi to samo radio. Wszystkie 4 przewody z czarnego bloku kostki radia: 9 CAN-H,
  10 CAN-L, 12 masa, 15 +12 V (przez własny bezpiecznik 2 A tuż przy wpięciu).
  - Sen: brak ramek CAN przez ok. 1 min → głęboki sen. Budzenie: GPIO 4 (CAN RX modułu,
    pin RTC) zmienia stan przy pierwszym ruchu na magistrali (ext0 wakeup).
  - Ryzyko: płytka DevKit w czasie snu i tak pobiera prąd (LED zasilania, stabilizator 3,3 V,
    moduł CAN zasilany cały czas). Szacunek 10–20 mA, czyli 0,3–0,5 Ah na dobę. Auto zimą
    długo stoi, więc **zmierzyć prawdziwy pobór miernikiem (mA)** i w razie potrzeby:
    zdjąć diodę LED zasilania, wyłączać zasilanie modułu CAN na czas snu, inna płytka ESP32.
  - Zapas, gdyby pobór był za duży: bezpiecznik „na nóżkę” po stacyjce w skrzynce (bok deski
    od strony kierowcy). Panel klimy raczej odpada (11.12.2026). Wg instrukcji serwisowej
    (workshop-manuals.com, Seat Leon, Climatronic J255) 20-pinowa kostka ma: pin 20 = 30
    (stałe +), pin 19 = 31 (masa), piny 5 i 6 = CAN. Pinu 15 (stacyjka) nie ma: panel budzi się
    przez CAN, tak samo jak radio. W Golfie 5 pin 20 to „15a albo 30a”, więc ewentualnie
    zmierzyć pin 20 przy wyjętym kluczyku.
- Opcjonalne zabezpieczenia: dioda TVS (SMBJ18A) i dioda na odwrotną polaryzację (1N5819).

## Identyfikacja przewodów za radiem (wiosna)

**10.12.2026 radio wysunięte, zdjęcia IMG_4163 (naklejka) i IMG_4165 (kostka) w ~/Downloads:**
- Radio Blaupunkt **8 631 178 415**, SEAT REF W01P1035186B N87.
- Naklejka radia: **CAN/L i CAN/H są w czarnym bloku 8-pin razem z +UB i masą** (tam też
  TEL MUTE), a nie w bloku C. Żółty 8-pin: głośniki. Niebieski 12-pin: zmieniarka CD (CLOCK,
  DATA IN/OUT, CD-L/R, +Ub CDC) i TEL AF±. Na górze kostki 2 gniazda antenowe.
- **Na naklejce nie ma 12 V po stacyjce** (S-kontakt / 15), tylko stałe +UB. Radio budzi się
  przez CAN. Zasilanie ESP32: usypianie przy ciszy na CAN albo bezpiecznik „na nóżkę”.
- **Tył radia (IMG_4168):** blok „A” piny 1–8 to głośniki, blok „B” piny 9–16 to zasilanie i
  CAN; obok gniazdo antenowe i bezpiecznik radia 10 A. Naklejka zgadza się z tym po obróceniu o
  180°. Wg golfmanuel.com i pinoutguide.com (RCD 300, ta sama rodzina Blaupunkt):
  **9 CAN-H, 10 CAN-L, 11 TEL MUTE, 12 masa (31), 15 +12 V stałe (30), 16 SAFE, 13/14 wolne.**
  Brak pinu po stacyjce. Uwaga: wcześniejsze „A4 / A8” z ogólnej rozpiski VW tu NIE pasuje.
- W kostce z auta te piny są w czarnym bloku. Rysunek: `docs/wtyczka-radia-piny.jpg` (11.12.2026).
  Od strony styków (tej, która wchodzi w radio) kolumna 9–12 jest po prawej, przy żółtym bloku:
  9 CAN-H na górze, 10 CAN-L pod nim, 11 puste, 12 masa na dole. W lewej kolumnie jest tylko
  15 (+12 V, 3. od góry). Metalowe końcówki siedzą dokładnie w 9, 10, 12 i 15, czyli zgadza się
  ze schematem. Od strony przewodów jest lustrzanie. **Zmierzone 11.12.2026: pin 15 = 12,5 V przy zapłonie wyłączonym, czyli stałe +12 V potwierdzone.**
- Reszta pinów z naklejki (11.12.2026). Naklejka to tył radia obrócony o 180°.
  - A (żółty, głośniki): 1 RR+, 2 RF+, 3 LF+, 4 LR+, 5 RR−, 6 RF−, 7 LF−, 8 LR−.
  - B: 13, 14 i 16 są bez opisu.
  - C (niebieski, zmieniarka CD): 2 masa CD, 4 +12 V CDC, 6 DATA OUT, 8 CD-L, 9 CD-R,
    10 włączanie CDC, 11 DATA IN, 12 CLOCK. Fabryczne AUX zwykle idzie przez 8, 9 i 2.
  - D (telefon, TEL AF±): tego bloku we wtyczce nie ma.
  - Wszystko jest opisane w artefakcie „Wtyczka radia Leon II – CAN i zasilanie”
    (https://claude.ai/artifact/4mmTNDmiZsvKmiE98VNsVp).
- **Zmierzone 11.12.2026, zapłon włączony, radio wypięte, masa na pinie 12:**
  pin 9 = 2,20 V, pin 10 = 2,80 V. Suma to 5 V, więc magistrala żyje.
  Opór 9↔10 przy uśpionym aucie: **OL**, czyli nie ma rezystorów 120 Ω między H i L.
  **Wniosek: wolny CAN odporny na błędy (ok. 100 kbit/s), piny 9 = H i 10 = L są dobrze.**
  H jest niższe od L, a tak ma być w tym typie CAN. Średnie bliżej środka znaczą duży ruch.
  **Z modułu do auta trzeba koniecznie wylutować rezystor 120 Ω (element „121”). Zworki nie ma: Waveshare 3945, sprawdzone na zdjęciach oferty.** Opornik między H i L
  obciążałby taką magistralę.
- SN65HVD230 odbiera taki CAN, bo patrzy na różnicę H−L. Firmware ma działać tylko w trybie
  nasłuchu (LISTEN_ONLY), żeby nic nie nadawać na tę magistralę.

Wcześniejsze założenia:

- ~~Quadlock: blok A zasilanie, B głośniki, C (20 pin) m.in. CAN i AUX.~~ NIEAKTUALNE dla tego radia: patrz pomiary wyżej (A głośniki, B 9–16 zasilanie i CAN, C zmieniarka/AUX).
- Kolory VW:
  - CAN-L **pomarańczowo-brązowy**, CAN-H **pomarańczowo-fioletowy** (skręcona para);
  - masa brązowa.
- Typowe piny:
  - A4 stałe 12 V, A7 po stacyjce (jeśli jest), A8 masa;
  - CAN często C9/C10. **Potwierdzić miernikiem.**
- Pomiar przy włączonej stacyjce:
  - CAN-H ok. 2,5–3,5 V, CAN-L ok. 1,5–2,5 V;
  - po uśpieniu magistrali oba ~0 V.
- Zrobić zdjęcie kostki i naklejki radia. Radio można wysunąć bez rozpinania kostek (wtedy kod
  radia niepotrzebny).
- Przy wyjmowaniu radia na stół: **najpierw upewnić się, że jest kod radia** (SAFE).
  - Użytkownik kilka razy odłączał akumulator i radio **nie prosiło o kod**. Prawdopodobnie
    radio rozpoznaje auto po CAN i samo się odblokowuje. Poza autem (na stole) albo przy
    zaburzonym CAN może poprosić o kod.
  - Przy pierwszym wysunięciu spisać numer seryjny z naklejki (14 znaków, zaczyna się od SEZ).

## Do zrobienia

**Zima, na biurku:**

1. **Tryb podsłuchu: wgrany na obie płytki 12.12.2026 i sprawdzony z terminala.** Komunikacja CAN
   po wylutowaniu rezystora OK. BTN → `RX` na AUTO. SZUM + SNIFF: linie F/N/S, 0 pominiętych
   ramek, zmiana `F 5C1 0300` po BTN PREV. SPEED AUTO znajduje 100 (61 ramek) i 500 (gdy
   kierownica na 500). Obie płytki wróciły na 100. Zostało: test w aplikacji LeonCAN.
   - Następny krok: zamknąć LeonCAN, wgrać `firmware/leon` na **obie** płytki, otworzyć LeonCAN,
     zakładka „Podsłuch CAN”. Test: przy podłączonej kierownicy włączyć „Kierownica udaje ruch
     auta”, Start podsłuchu, „Nagraj tło”, znacznik, przycisk → w zdarzeniach `5C1 bajt 0`.
   - Sprawdzić też „szukaj sam” (prędkość) i czy przy dużym ruchu nie ma „USB nie nadąża”.
2. Szybsze ponowne łączenie BLE z iPhone'em po resecie.
3. Wariant 2 z Bluetooth audio: ESP32 jako odbiornik A2DP + AVRCP + moduł PCM5102A (do
   dokupienia, ok. 16 zł + wysyłka na Allegro). Zastąpiłby pilota BLE HID.
4. Wersja polutowana: ustawić MP1584 przy zasilaczu 12 V z domu (router, taśma LED itp.,
   7–24 V DC), złożyć na płytce uniwersalnej (gniazda goldpin, połączenia przewodami od spodu,
   MP1584 na taśmie dwustronnej piankowej, obudowa z plastiku albo pianka + taśma Tesa).
5. ~~Usypianie ESP32 przy ciszy na CAN~~: od 11.12.2026 tylko zapas (zasilanie po stacyjce).
   Robić tylko, gdyby wrócił plan ze stałym 12 V.

**Wynik 1. podsłuchu 12.12.2026 (radio wyjęte, log `~/Documents/LeonCAN-logi/podsluch-2026-12-12-114956.csv`):**
połączenie OK (100 kbit/s, ~862 ramek/s, 0 pominiętych), ale przez cały czas jedna ramka **42B `0B0280420000`**
bez zmian, przyciski nic nie dały. Wniosek: bez radia nikt na magistrali nie potwierdza ramek (ESP32 jest
w LISTEN_ONLY, nie wysyła ACK), więc bramka w kółko powtarza pierwszą ramkę (NM 0x42B) i nie wysyła
niczego innego. Do podsłuchu radio musi być wpięte (szpilki od tyłu wtyczki) albo ESP32 musi potwierdzać ramki.
Wybrano wariant B: w `leon.ino` dodane `#define AUTO_POTWIERDZA_RAMKI 1` (AUTO w TWAI_MODE_NORMAL, tylko ACK,
żadnych ramek z danymi), wgrane na AUTO 12.12.2026. Od razu widać wiele ID (151, 3C3, 531, 551, 359, 470, 62F, 65F).
**Zrobione 12.12.2026: `AUTO_POTWIERDZA_RAMKI 0` wgrane na AUTO** (razem z OTA; docelowo LISTEN_ONLY, radio wpięte).
**Wynik 2. podsłuchu (z ACK, log `podsluch-2026-12-12-115730.csv`): przyciski = ramka 0x5C1, 1 bajt,
puszczenie = 00.** vol− 07, ▶ 02, vol+ 06, ◀ 03, ⟳ 01, ▲▲ 04, 🔇 2B, ▼▼ 05. Kody Golfa 6 02/03 są w Leonie
pod ▶/◀, nie pod ▲▲/▼▼. Tabela PRZYCISKI poprawiona i wgrana na AUTO 12.12.2026 (przypisania akcji bez zmian:
▲▲ następny, ▼▼ poprzedni, ▶ play/pauza). Płytkę KIEROWNICA trzeba przeprogramować tym samym kodem.
**Test z iPhone'em w aucie 12.12.2026 działa** (po ponownym parowaniu: szyfr=1 bond=1). Nowe przypisanie
(wgrane na AUTO): ▶ następny, ◀ poprzedni, 🔇 play/pauza, vol± głośność telefonu, ▲▲/▼▼ wolne (Fast Forward/
Rewind 0xB3/0xB4 wysłane poprawnie, iOS ignoruje), ⟳ nic. Tabela w `docs/ustalenia.md`. Deskryptor HID ma
teraz 7 klawiszy (zmiana GATT = ponowne parowanie, zrobione).
**Ostatecznie (12.12.2026, sprawdzone z iPhone'em i Spotify):** ▲▲/▼▼ krótko następny/poprzedni, trzymane
przewijanie (klawisz trzymany do ramki 00, bezpiecznik 10 s); ▶ i 🔇 play/pauza; ◀ Siri (0xCF); vol± głośność
telefonu; ⟳ nic. Deskryptor HID: 8 klawiszy. **Płytkę KIEROWNICA przeprogramować tym kodem przed testami na biurku.**
**Wygaszanie CAN po wyłączeniu zapłonu (12.12.2026, radio wyjęte, ESP32 z ACK; log
`~/Documents/LeonCAN-logi/wygaszanie-2026-12-12.txt`):** kluczyk OFF ok. 12:36:41 (0x531 zmienia się z C320… na
0000…), ruch kończy się po ~1–2 s (ostatnia 42B `0B14…` = NM „idę spać”). Wyjęcie kluczyka / drzwi budzą
magistralę na ~11 s (12:36:45–56). Potem cisza 15 min; otwarcie auta pilotem budzi ją na ~12 s, drzwi na ~6 s.
Wniosek: magistrala zasypia prawie od razu. Z radiem wpiętym może trwać dłużej (radio grające bez kluczyka
może trzymać CAN), sprawdzić po montażu. Dla trybu uśpienia (zapas): „brak ramek przez ~30 s → sen”.

**Podsłuch w aucie zaplanowany na 12.12.2026:**

- **Zrobione 11–12.12.2026:** 3 kable ze szpilkami gotowe (przejście OK); **rezystor „121” wylutowany
  z modułu CAN płytki AUTO (MAC b4:a6:4a:73:01:34)**; oba moduły razem: 115 Ω (był 58 Ω), czyli
  został jeden 120 Ω (na module KIEROWNICY).
- Wieczór przed: przylutować 3 kable ze szpilkami (9 CAN-H, 10 CAN-L, 12 masa) i opisać je
  taśmą; wylutować rezystor „121” z modułu CAN do auta (OL między CANH i CANL); podłączyć obie
  płytki przez USB i wgrać firmware z podsłuchem + test na biurku.
- W aucie: ESP32 zasilany tylko z USB laptopa (bez 12 V z auta). Kolejność: masa (12), potem
  9 i 10. Zapłon bez odpalania, nawiew i światła wyłączone, sesja do ok. 30 min.

**Wiosna, w aucie:**

6. ~~Wysunąć radio, zdjęcia kostki, pomiary miernikiem~~ (zrobione 10–11.12.2026: 15 = 12,5 V stałe; 9 = 2,20 V, 10 = 2,80 V; opór 9↔10 = OL, czyli wolny CAN).
7. Podsłuch: prędkość magistrali, ID i kody przycisków. Uzupełnić `PRZYCISKI[]` w `leon.ino`.
8. Test z iPhone'em w aucie. Potem zasilanie po stacyjce (rozgałęźnik bezpiecznika, przewód za
   deską), przeniesienie odbiornika BT za radio (AUX: niebieski blok 8/9/2, potwierdzić piskiem)
   i montaż na stałe.

**Otwarte:**

- Commit zmian (czeka na zgodę).
- Dopisać do `docs/polaczenia.md` listę „zanim włączysz zasilanie” (zaproponowane, bez odpowiedzi).

## Zasady pracy z użytkownikiem

- Rozmowa po polsku, prosto, bez żargonu. Użytkownik dopiero uczy się elektroniki: tłumaczyć
  podstawy (napięcie, prąd, masa).
- Nie rozszerzać zakresu bez pytania. Luźne burze mózgów zapisywać tylko na prośbę.
- Nie kupować niczego i nie klikać „Kupuję”/„Zapłać” na Allegro/AliExpress; nie obchodzić
  zabezpieczeń antybotowych.

## 13.12.2026 wieczorem: auto, wyniki i otwarty problem
- W aucie działa wersja z 13.12 17:20 (słabsze nadawanie WiFi 8,5 dBm, przyczyna startu w linii `# WERSJA`).
  OTA z laptopa w aucie (internet przez iPhone USB) działa; czasem Mac kilka razy nie widzi Leon-OTA, wtedy ponowić.
- Podsłuch na postoju (zapłon ON, silnik wyłączony): 5 min, ok. 215 ramek/s, bez strat. Radio nie nadaje źródła
  po CAN (szczegóły w docs/notatki-bluetooth-audio.md).
- **Otwarte: przy pracującym silniku podsłuch WiFi staje po ok. 1 s** (3 próby). Płytka się nie restartuje
  (START ZASILANIE, przyciski działają), a Mac potem nie może dołączyć do Leon-OTA (błąd -3925 tmpErr).
- **Poprawione w domu 13.12 wieczorem (płytka na biurku z USB, czeka na wgranie do auta przez OTA):**
  - wysyłanie do laptopa bez czekania (`send(..., MSG_DONTWAIT)`); 5 s bez postępu = zamknięcie połączenia;
  - po odłączeniu laptopa (lub zastoju) płytka po 1 s restartuje swoją sieć. Powód: po zerwaniu sieć płytki
    nie wpuszczała już tego samego Maca (tmpErr, powód 209 = SA query/PMF), dopiero OTA OFF/ON pomagało;
  - linia `# WERSJA` podaje też `ODLACZEN`, `POWOD` (kod przyczyny z WiFi, np. 8 = laptop sam wyszedł,
    200 = brak sygnału) i `ZASTOJOW`; przez USB `DIAG WIFI LAPTOP ODLACZONY powod=…`, `DIAG WIFI RESTART SIECI`;
  - moc nadawania 15 dBm (8,5 było za mało, restartu z napięcia nigdy nie było);
  - `tools/podsluch-wifi.sh` po 6 s ciszy sam łączy się od nowa i dopisuje do tego samego pliku, przerwę
    opisuje linia `# LAPTOP PRZERWA`.
  - Po każdej przerwie skrypt wyłącza i włącza WiFi Maca (czyste dołączenie): inaczej Mac trzymał stary
    adres z sieci płytki i nowe połączenie zrywało się po 2 s.
  - Testy na biurku (wersja TEST_NA_BIURKU, 100 ramek/s): wyłączenie WiFi Maca na 10 s → przerwa ok. 15 s;
    **odcięcie zaporą pf na 15 s (łącze „bez pożegnania”, jak zanik sygnału) → jedna przerwa ok. 17 s**,
    płytka: ZASTOJ po 5 s, restart sieci, potem nagrywa dalej. Płytka przez cały czas odpowiadała po USB.
  - Następnie w aucie: OTA tej wersji, potem podsłuch w jeździe; z linii `# WERSJA`/`# LAPTOP PRZERWA`
    będzie widać, dlaczego łącze się zrywa przy pracującym silniku.
