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

## Do sprawdzenia

1. Zdjęcie kostki quadlock za radiem: które przewody to AUX (L, P, masa) i czy jest przewód
   wykrywania wtyczki.
2. Czy radio samo przełącza się na AUX po włożeniu wtyczki, czy trzeba wybrać źródło ręcznie.
3. Skąd wziąć 12 V po stacyjce za radiem (to samo co dla ESP32).
