# Części i połączenia

## Plan: najpierw bez lutowania, potem na stałe

1. **Etap 1, test bez lutowania**: moduły połączone pin do pinu przewodami Dupont (żeńsko-żeńskimi),
   zasilanie z USB (laptop na biurku, ładowarka do zapalniczki w aucie). Cel: potwierdzić, że
   odczyt przycisków z CAN i sterowanie Spotify działają.
2. **Etap 2, wersja polutowana**: dopiero gdy etap 1 działa. Te same ESP32 i moduł CAN,
   przeniesione na płytkę uniwersalną, zasilanie po stacyjce przez przetwornicę i bezpiecznik,
   montaż za radiem.

## Lista części

### Etap 1: test bez lutowania

| Część | Szukaj na AliExpress | Uwagi | Cena (ok.) |
|---|---|---|---|
| ESP32 DevKit WROOM-32 (38 pin lub 30 pin) | `ESP32 WROOM-32 DevKit` | z **przylutowanymi pinami** (sprawdzić na zdjęciu) | 20 zł |
| Transceiver CAN 3,3 V | `SN65HVD230 CAN module` | z **przylutowanymi pinami** („soldered”) lub zaciskami śrubowymi | 5–10 zł |
| Przewody Dupont | `dupont jumper wire female female` (oraz male-female) | | 5 zł |
| Złączki do wpięcia w przewody bez cięcia | `Posi-Tap` lub `T-tap connector` | do CAN-H, CAN-L, masy za radiem | 10 zł |
| Szybkozłączki | `Wago 221` | łączenie przewodu Dupont z Posi-Tap | 5 zł |
| Ładowarka USB do zapalniczki + kabel USB | | zasilanie w aucie w etapie 1 | (pewnie jest) |

Razem ok. 45 zł. Do pierwszego uruchomienia potrzebny laptop i kabel USB **do danych** (nie
tylko do ładowania).

### Etap 2: dokupić do wersji polutowanej

| Część | Szukaj na AliExpress | Cena (ok.) |
|---|---|---|
| Przetwornica 12 V → 5 V | `MP1584EN mini buck` (2 szt.: 1 + zapas) | 5 zł |
| Oprawka bezpiecznika w przewodzie + bezpiecznik 1 A | `inline fuse holder` | 5 zł |
| Płytka uniwersalna, gniazda goldpin | `perfboard 5x7`, `female header 2.54` | 8 zł |

Można zamówić od razu razem z etapem 1 (tanie, a przesyłka z AliExpress trwa).

## Etap 1: uwagi do testu bez lutowania

- **Połączenia modułów** jak w tabeli niżej, tylko bez przetwornicy i bezpiecznika: ESP32
  zasilane z USB, SN65HVD230 z pinu 3V3 ESP32.
- **Rezystor 120 Ω na module CAN**: przed podłączeniem do auta wyłączyć (patrz uwaga 2 niżej).
  Moduły to Waveshare SN65HVD230 (kod 3945). **Nie mają zworki** (sprawdzone na zdjęciach
  oferty 11.12.2026). 120 Ω to element SMD z napisem „121” między układem a pinami CANL/CANH.
  Dwa piny przy zacisku to drugie złącze CANL/CANH, nie zworka. Na module do auta rezystor
  „121” trzeba wylutować, a moduł na biurko zostaje z rezystorem.
  **Zrobione 12.12.2026:** rezystor wylutowany z modułu płytki AUTO, oba moduły razem: 115 Ω.
- **Moduł CAN**: piny 3.3V/GND/RX/TX przylutowane fabrycznie (kątowe), CANH/CANL na zacisku
  śrubowym: przewód Dupont wkłada się do zacisku końcówką męską albo z odciętą wtyczką.
  RX modułu → GPIO 4 ESP32, TX modułu → GPIO 5.
- **Dwa zestawy na biurku**: oprócz CANH–CANH i CANL–CANL połączyć też GND obu zestawów
  (konieczne, gdy jeden ESP32 jest zasilany z ładowarki, a drugi z laptopa).
- **Masa**: przewód od masy za radiem do pinu GND na ESP32, nawet gdy zasilanie idzie z
  ładowarki w zapalniczce.
- **Zapalniczka**: sprawdzić, czy gaśnie po wyłączeniu zapłonu. Jeśli nie, wyciągać ładowarkę
  po jeździe (ESP32 rozładowywałoby akumulator).
- **Przewody Dupont w aucie** tylko na czas testów: przy wibracjach mogą się zsuwać z pinów.
- Do Posi-Tap i Wago: zdjąć ok. 1 cm izolacji z przewodu Dupont (nożyk lub ściągacz izolacji).

## Schemat (etap 2, wersja polutowana)

```
                    ZŁĄCZE ZA RADIEM (SE 359)
        +12 V po stacyjce ──[bezpiecznik 1 A]──┐
        masa ─────────────────────────┐        │
        CAN-H ─────────────┐          │        │
        CAN-L ───────────┐ │          │        │
                         │ │          │        │
                     ┌───┴─┴───┐  ┌───┴────────┴───┐
                     │ L     H │  │ IN-  MP1584  IN+│
                     │SN65HVD230│  │ OUT-       OUT+│  ← ustawić 5,0 V przed podłączeniem ESP32!
                     │3V3 GND  │  └───┬────────┬───┘
                     │ TX   RX │      │        │
                     └┬──┬──┬─┬┘      │        │
                      │  │  │ │       │        │
   ESP32:   3V3 ──────┘  │  │ │       │        │
            GND ─────────┴──┼─┼───────┘        │
            GPIO 5 (TX) ────┘ │                │
            GPIO 4 (RX) ──────┘                │
            VIN / 5V ──────────────────────────┘
```

| Z | Do |
|---|---|
| +12 V po stacyjce (radio) → bezpiecznik 1 A | MP1584 IN+ |
| masa (radio) | MP1584 IN−, ESP32 GND, SN65HVD230 GND |
| MP1584 OUT+ (5,0 V) | ESP32 VIN (oznaczany też 5V) |
| ESP32 3V3 | SN65HVD230 3V3 |
| ESP32 GPIO 5 | SN65HVD230 CTX (TX) |
| ESP32 GPIO 4 | SN65HVD230 CRX (RX) |
| CAN-H (radio) | SN65HVD230 CANH |
| CAN-L (radio) | SN65HVD230 CANL |

## Uwagi dla osoby, która lutuje (dotyczą też etapu 1: punkty 2, 3 i 5)

1. **Przetwornicę ustawić na 5,0 V przed podłączeniem ESP32.** Podłączyć do zasilacza 12 V
   (lub akumulatora), kręcić potencjometrem i mierzyć na wyjściu. Fabrycznie bywa ustawiona
   na inne napięcie i może spalić ESP32.
2. **Wylutować rezystor 120 Ω (element „121”) z modułu SN65HVD230, który idzie do auta.**
   Zworki nie ma. CAN w aucie to wolny CAN odporny na błędy, bez 120 Ω między H i L
   (zmierzone: OL), więc dodatkowy opornik obciążałby magistralę.
   Sprawdzić miernikiem między CANH i CANL na samym module: przed wylutowaniem ok. 120 Ω,
   po wylutowaniu OL.
3. **Nie podłączać według rozkładu pinów z internetu.** Najpierw zrobić zdjęcie złącza, potem
   zmierzyć miernikiem przy włączonym zapłonie:
   - +12 V po stacyjce: 12 V tylko przy włączonym zapłonie (inaczej ESP32 będzie rozładowywać
     akumulator).
   - CAN-H ok. 2,6–3,5 V, CAN-L ok. 1,5–2,4 V względem masy. Przewody CAN są skręcone w parę.
     W VAG zwykle CAN-L pomarańczowo-brązowy, CAN-H pomarańczowo-fioletowy (infotainment).
4. **Bezpiecznik jak najbliżej miejsca wpięcia w +12 V.**
5. **Najpierw zasilanie z USB laptopa**, bez przewodu +12 V: do podsłuchu magistrali wystarczy masa,
   CAN-H i CAN-L. Masa ESP32 musi być połączona z masą auta, inaczej odczyt CAN nie zadziała.
6. Na koniec: moduły w gniazdach goldpin (łatwa wymiana), całość w obudowie lub
   termokurczce, przymocowane, żeby nic nie latało przy nierównościach.
