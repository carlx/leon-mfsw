# Leon MFSW → Spotify

Przyciski kierownicy wielofunkcyjnej w Seacie Leonie II (1P, 2008) sterują Spotify na iPhonie:
następny / poprzedni utwór, pauza. ESP32 podsłuchuje magistralę CAN za radiem i wysyła do
telefonu klawisze multimedialne przez Bluetooth (jak pilot lub klawiatura z klawiszami „next”).

Muzyka dalej idzie przez gniazdo AUX w podłokietniku, tak jak teraz: ten projekt nie dotyka dźwięku.

- [Ustalenia](docs/ustalenia.md): co sprawdziliśmy i dlaczego taki plan.
- [Zamówienie](docs/zamowienie.md): wszystkie części w jednym zamówieniu (biurko, auto, wersja na stałe).
- [Części i połączenia](docs/polaczenia.md): schemat, instrukcja dla osoby, która lutuje.
- [Schemat testu na biurku](docs/schemat-biurko.md): dwa zestawy ESP32 + moduł CAN, kolory przewodów.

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

Najpierw całość **bez lutowania** (moduły połączone przewodami Dupont, zasilanie z USB), dopiero gdy działa:
wersja **polutowana** na stałe. Szczegóły: [Części i połączenia](docs/polaczenia.md).

1. **Zakupy** wg [listy](docs/polaczenia.md#lista-części) (etap 1 ok. 50 zł, etap 2 ok. 20 zł).
2. **Złożenie bez lutowania**: moduły połączone pin do pinu przewodami Dupont.
3. **Podsłuch magistrali**: podłączenie do CAN za radiem, ESP32 zasilane z laptopa przez USB,
   naciskanie przycisków → odczytanie identyfikatora i kodów przycisków.
4. **Firmware docelowy**: z odczytanymi kodami, parowanie z iPhone'em, test w aucie
   (zasilanie z ładowarki USB w zapalniczce).
5. **Wersja polutowana** (znajomy): płytka uniwersalna, przetwornica ustawiona na 5 V przed
   podłączeniem ESP32, bezpiecznik.
6. **Montaż na stałe** za radiem lub w konsoli, zasilanie po stacyjce przez bezpiecznik.

## Status

- [x] Plan i lista części
- [ ] Firmware: podsłuch CAN (wykrycie prędkości magistrali i kodów przycisków)
- [ ] Firmware: CAN → klawisze multimedialne BLE
- [ ] Zdjęcie złącza za radiem, potwierdzenie przewodów CAN-H / CAN-L
- [ ] Kody przycisków z prawdziwego auta
- [ ] Test z iPhone'em i Spotify (bez lutowania)
- [ ] Wersja polutowana
- [ ] Montaż na stałe
