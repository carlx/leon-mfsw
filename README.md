# Leon MFSW → Spotify

Przyciski kierownicy wielofunkcyjnej w Seacie Leonie II (1P, 2008) sterują Spotify na iPhonie:
następny / poprzedni utwór, pauza. ESP32 podsłuchuje magistralę CAN za radiem i wysyła do
telefonu klawisze multimedialne przez Bluetooth (jak pilot lub klawiatura z klawiszami „next”).

Muzyka dalej idzie przez gniazdo AUX w podłokietniku, tak jak teraz: ten projekt nie dotyka dźwięku.

- [Ustalenia](docs/ustalenia.md): co sprawdziliśmy i dlaczego taki plan.
- [Części i połączenia](docs/polaczenia.md): lista zakupów, schemat, instrukcja dla osoby, która lutuje.

## Jak to działa

```
 kierownica ──CAN──▶ radio SE 359 (1P1035186)            iPhone (Spotify)
                │                                          ▲
                └──▶ SN65HVD230 ──▶ ESP32 ──Bluetooth LE──┘
                     (tylko słucha)     (pilot multimediów)
```

1. Przycisk na kierownicy wysyła wiadomość na magistralę CAN (radio też ją dostaje i dalej
   obsługuje głośność).
2. ESP32 w trybie **tylko nasłuch** (nic nie nadaje, nie potwierdza ramek) rozpoznaje przycisk.
3. ESP32 jest sparowany z iPhone'em jako „Kierownica Leon” (Bluetooth LE, urządzenie HID typu
   „consumer control”): wysyła „następny utwór”, „poprzedni”, „play/pauza”. iOS przekazuje to
   aplikacji, która gra.

## Kolejność prac

1. **Zakupy** wg [listy](docs/polaczenia.md#lista-części) (ok. 50 zł).
2. **Zlutowanie** zestawu i ustawienie przetwornicy na 5 V przed podłączeniem ESP32.
3. **Podsłuch magistrali**: podłączenie do CAN za radiem, laptop przez USB,
   naciskanie przycisków → odczytanie identyfikatora i kodów przycisków.
4. **Firmware docelowy**: z odczytanymi kodami, parowanie z iPhone'em, test w aucie.
5. **Montaż na stałe** za radiem lub w konsoli, zasilanie po stacyjce przez bezpiecznik.

## Status

- [x] Plan i lista części
- [ ] Firmware: podsłuch CAN (wykrycie prędkości magistrali i kodów przycisków)
- [ ] Firmware: CAN → klawisze multimedialne BLE
- [ ] Zdjęcie złącza za radiem, potwierdzenie przewodów CAN-H / CAN-L
- [ ] Kody przycisków z prawdziwego auta
- [ ] Test z iPhone'em i Spotify
- [ ] Montaż na stałe
