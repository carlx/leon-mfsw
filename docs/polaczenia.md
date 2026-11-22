# Części i połączenia

## Lista części

| Część | Szukaj na AliExpress | Cena (ok.) |
|---|---|---|
| ESP32 DevKit WROOM-32 (38 pin lub 30 pin) | `ESP32 WROOM-32 DevKit` | 20 zł |
| Transceiver CAN 3,3 V | `SN65HVD230 CAN module` | 5 zł |
| Przetwornica 12 V → 5 V | `MP1584EN mini buck` (2–3 szt.) | 5 zł |
| Oprawka bezpiecznika w przewodzie + bezpiecznik 1 A | `inline fuse holder` | 5 zł |
| Złączki do wpięcia w przewody bez cięcia | `Posi-Tap` lub `T-tap connector` | 10 zł |
| Płytka uniwersalna, gniazda goldpin, przewody | `perfboard 5x7`, `female header 2.54` | 8 zł |

Razem ok. 50 zł. Do pierwszego uruchomienia potrzebny laptop i kabel USB do ESP32.

## Schemat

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

## Uwagi dla osoby, która lutuje

1. **Przetwornicę ustawić na 5,0 V przed podłączeniem ESP32.** Podłączyć do zasilacza 12 V
   (lub akumulatora), kręcić potencjometrem i mierzyć na wyjściu. Fabrycznie bywa ustawiona
   na inne napięcie i może spalić ESP32.
2. **Usunąć rezystor terminujący 120 Ω z modułu SN65HVD230** (zwykle mały element z
   oznaczeniem „121”, często R2, między CANH a CANL). Magistrala w aucie jest już zakończona
   na swoich końcach. Dodatkowe 120 Ω w środku może ją zakłócić. Sprawdzić miernikiem: między
   CANH i CANL na samym module, bez podłączenia, ma nie być ok. 120 Ω.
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
