# Ustalenia

Data: 2026-11-22.

## Cel

- Przyciski kierownicy wielofunkcyjnej: **zmiana utworów w Spotify** (następny / poprzedni,
  ewentualnie pauza).
- **Głośność zostaje w radiu**: przyciski głośności na kierownicy już zmieniają głośność radia,
  także w trybie AUX. Gdyby ESP32 zmieniało też głośność telefonu, jedno naciśnięcie działałoby
  podwójnie. Wysyłanie głośności do telefonu: opcjonalnie, domyślnie wyłączone.
- Budżet: do 100 zł, części z AliExpress, lutuje znajomy.

## Auto i radio

- Seat Leon II (1P), rok 2008, przed liftingiem (lifting 2009).
- Fabryczne radio CD/MP3 **Seat 1P1035186** (zwykle wariant **B**), robione przez **Blaupunkt**
  (numery 7 646 546 366 / 7 646 636 366), opisywane jako **„SE 359 MP3 AUX”**.
- Gniazdo **AUX w podłokietniku**: muzyka z telefonu już przez nie gra.
- Brak CarPlay, brak Bluetootha do muzyki w radiu.

## Odrzucone warianty

| Wariant | Dlaczego nie |
|---|---|
| Gotowy moduł Bluetooth do gniazda zmieniarki CD (Yatour, BlueMusic, Connects2, Dension) | Do 100 zł tylko tanie przejściówki, zwykle bez sterowania utworami. Moduły dla RCD 310 nie muszą pasować do SE 359. Do tego zgłoszenia, że SE 359 nie pokazuje trybu zmieniarki po podłączeniu modułu. |
| Własny emulator zmieniarki CD (ESP32 udaje zmieniarkę, protokół VW CDC) | Z tego samego powodu: niepewne, czy SE 359 obsługuje zmieniarkę przez to złącze. Wymagałby też przetwornika audio i wtyczki 12-pin. |
| Raspberry Pi | Długi start (20–40 s), ryzyko uszkodzenia karty SD przy odcięciu zasilania, gorszy dźwięk z wyjścia słuchawkowego. |
| Przyciski multimediów przez Bluetooth radia (AVRCP) | Radio nie ma Bluetootha do muzyki. |

## Przyciski na kierownicy

Ze zdjęć (22.11.2026), 8 przycisków:
- lewe ramię: `vol −`, `▶`, `vol +`, `◀`;
- prawe ramię: `↻` (źródło), `▲▲`, wyciszenie, `▼▼`.

ESP32 tylko słucha, więc **każdy przycisk dalej robi to, co robi teraz** (w radiu lub w
komputerze pokładowym), a ESP32 może do tego dołożyć akcję w telefonie. Dlatego do Spotify
nadają się przyciski, które w trybie AUX nic nie robią.

**Przypisanie obowiązujące od 12.12.2026 (test z iPhone'em w aucie, decyzje użytkownika):**

| Przycisk | Kod 0x5C1 | ESP32 → telefon |
|---|---|---|
| `▲▲` | 04 | krótko **następny utwór**, przytrzymany **przewijanie do przodu** |
| `▼▼` | 05 | krótko **poprzedni utwór**, przytrzymany **przewijanie do tyłu** |
| `▶` | 02 | **play / pauza** |
| wyciszenie | 2B | **play / pauza** (radio też się wycisza) |
| `◀` | 03 | **Siri** (Voice Command 0xCF, klawisz trzymany jak przycisk boczny) |
| `vol +` / `vol −` | 06 / 07 | **głośność telefonu** (radio też zmienia głośność; użytkownik tak chce) |
| `↻` źródło | 01 | nic |

Przewijanie działa tylko jako przytrzymany klawisz „następny/poprzedni”: płytka trzyma klawisz w telefonie,
dopóki kierownica nie wyśle 00. Kody Fast Forward/Rewind (0xB3/0xB4) iOS ignoruje.

Poprzednie przypisanie (06.12.2026, nieaktualne):

| Przycisk | Teraz (przypuszczalnie) | ESP32 → telefon |
|---|---|---|
| `▲▲` | następna stacja / utwór CD, w AUX nic | **następny utwór** |
| `▼▼` | poprzednia stacja / utwór CD, w AUX nic | **poprzedni utwór** |
| `▶` | do sprawdzenia, w AUX prawdopodobnie nic | **play / pauza** |
| `◀` | do sprawdzenia | nic (wolny, np. na później) |
| wyciszenie | wycisza radio | nic |
| `↻` źródło | przełącza radio / CD / AUX | nic (**nie** na play/pauzę: wyłączyłby AUX) |
| `vol +` / `vol −` | głośność radia | nic (głośność zostaje w radiu) |

Do sprawdzenia w aucie: co robią `▶` i `◀` w trybie radia i w trybie AUX.

Możliwe później (firmware, bez zmian w aucie): podwójne kliknięcie i przytrzymanie. Koszt:
pojedyncze kliknięcie przycisku z podwójnym działa z opóźnieniem ok. 0,4 s. Przytrzymanie
wymaga, żeby kierownica powtarzała ramkę przy trzymaniu (sprawdzić podsłuchem).

## Wybrany plan

- **Dźwięk**: bez zmian, przez AUX.
- **Przyciski**: ESP32 z transceiverem CAN **SN65HVD230** podsłuchuje magistralę CAN, którą
  kierownica rozmawia z radiem (przewody CAN-H / CAN-L w złączu za radiem).
  - Kontroler CAN w ESP32 (TWAI) w trybie **listen-only**: nie nadaje i nie potwierdza ramek,
    więc nie może zakłócić pracy auta.
- **Telefon**: ESP32 jako urządzenie Bluetooth LE HID **tylko „consumer control”** (klawisze
  multimedialne), bez zwykłej klawiatury, żeby iOS nie chował klawiatury ekranowej.
  Nic nie trzeba instalować na iPhonie.

## Do potwierdzenia na aucie

1. **Czy radio jest na CAN** i które przewody to CAN-H / CAN-L. W VAG przewody CAN są skręcane
   parami. Zwykle CAN-L jest pomarańczowo-brązowy, a CAN-H infotainment pomarańczowo-fioletowy.
   Sprawdzić miernikiem przy włączonym zapłonie: CAN-H ok. 2,6–3,5 V, CAN-L ok. 1,5–2,4 V
   względem masy.
2. **Prędkość magistrali**: infotainment w tej platformie (PQ35) zwykle 100 kbit/s. Do wykrycia
   podsłuchem (próba 100, 125, 250, 500 kbit/s).
3. **Identyfikator i kody przycisków**. W autach na tej platformie (np. Golf V) przyciski
   kierownicy to zwykle wiadomość **0x5C1**, kod przycisku w pierwszym bajcie. To hipoteza:
   podsłuch magistrali pokaże prawdziwe wartości.
4. **Zachowanie iOS** z pilotem BLE: czy Spotify reaguje od razu i czy klawiatura ekranowa
   nadal się pokazuje.

## Źródła

- Radio 1P1035186B „SE 359 MP3 AUX”:
  [b-parts](https://www.b-parts.com/auto-parts/electrical-and-electronic/radio-seat-leon-1p1-1p1035186b-1p1035186b-7646636366-se-359-mp3-aux-2005-2006-2007-2008-2009-2010-2011-2012-2013-5023712),
  [eBay (Blaupunkt 7646546366)](https://www.ebay.co.uk/p/672124802)
- SE 359 nie pokazuje trybu zmieniarki z modułem Bluetooth:
  [seatcupra.net](https://www.seatcupra.net/forums/threads/se359-cd-radio-aux-in-cd-changer-help.437587/),
  [seatcupra.net (napis „changer” bez efektu)](https://www.seatcupra.net/forums/goto/post?id=2952058)
- Gotowe moduły rozważane wcześniej:
  [Connects2 CTASTBT002](https://www.carcommunications.co.uk/connects2-bluetooth-a2dp-interfaces-adaptor-for-seat-ctastbt002),
  [Dension Gateway Pro BT](https://www.carcommunications.co.uk/dension-gateway-pro-bt-gwp1v21-seat-alhambra-altea-leon-ipodiphoneusb-bluetooth-car-kit),
  [BlueMusic BM-VW12N](https://www.ebay.de/p/11030561608)
