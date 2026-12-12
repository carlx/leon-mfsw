# Schemat: test CAN na biurku

Dwa zestawy ESP32 + moduł CAN (Waveshare SN65HVD230) połączone ze sobą jak przyciski kierownicy
z radiem. Zestaw 1 udaje kierownicę, zestaw 2 to urządzenie docelowe do Leona. Wszystkie
przewody to Dupont żeńsko-żeńskie (F-F), razem 11 sztuk. Oba ESP32 zasilane z USB (Mac, hub).

Sprawdzone 27.11.2026: ramki 0x5C1 z zestawu 1 docierają do zestawu 2 bez błędów
(program `firmware/can-test`).

> **12.12.2026 role zamienione:** KIEROWNICA = MAC 64:89:14:4d:0a:24, AUTO = MAC b4:a6:4a:73:01:34
> (przy AUTO moduł CAN z wylutowanym rezystorem 120 Ω).

## Diagram

```mermaid
flowchart LR
  subgraph Z1["Zestaw 1 – kierownica (MAC 64:89:14:4d:0a:24)"]
    E1["ESP32 1"]
    M1["Moduł CAN 1<br/>SN65HVD230, 120 Ω"]
  end
  subgraph Z2["Zestaw 2 – auto (MAC b4:a6:4a:73:01:34, moduł CAN bez 120 Ω)"]
    M2["Moduł CAN 2<br/>SN65HVD230, BEZ 120 Ω (wylutowany 12.12.2026)"]
    E2["ESP32 2"]
  end

  E1 -- "3V3 → 3.3V" --- M1
  E1 -- "GND → GND" --- M1
  E1 -- "D5 → CAN TX" --> M1
  M1 -- "CAN RX → D4" --> E1

  M1 -- "CANH" --- M2
  M1 -- "CANL" --- M2

  M2 -- "3.3V ← 3V3" --- E2
  M2 -- "GND ← GND" --- E2
  E2 -- "D5 → CAN TX" --> M2
  M2 -- "CAN RX → D4" --> E2

  E1 -- "GND – wspólna masa" --- E2

  linkStyle 0,6 stroke:#d32f2f,stroke-width:3px
  linkStyle 1,7,10 stroke:#424242,stroke-width:3px
  linkStyle 2,8 stroke:#f9a825,stroke-width:3px
  linkStyle 3,9 stroke:#2e7d32,stroke-width:3px
  linkStyle 4 stroke:#7b1fa2,stroke-width:3px
  linkStyle 5 stroke:#ef6c00,stroke-width:3px
```

Kolory linii odpowiadają kolorom przewodów (czarny przewód masy narysowany ciemnoszarą linią).

## Schemat ASCII

```
        ZESTAW 1 – „KIEROWNICA”                                     ZESTAW 2 – „AUTO”
        MAC 64:89:14:4d:0a:24                                       MAC b4:a6:4a:73:01:34

   ┌──────────┐            ┌──────────┐              ┌──────────┐            ┌──────────┐
   │ ESP32 1  │            │ MODUŁ    │              │ MODUŁ    │            │ ESP32 2  │
   │          │            │ CAN 1    │              │ CAN 2    │            │          │
   │      3V3 ├─czerwony───┤ 3.3V     │              │     3.3V ├───czerwony─┤ 3V3      │
   │      GND ├─czarny─────┤ GND      │              │      GND ├─────czarny─┤ GND      │
   │       D5 ├─żółty──────┤ CAN TX   │              │   CAN TX ├──────żółty─┤ D5       │
   │       D4 ├─zielony────┤ CAN RX   │              │   CAN RX ├────zielony─┤ D4       │
   │          │            │     CANH ├─fioletowy────┤ CANH     │            │          │
   │          │            │     CANL ├─pomarańczowy─┤ CANL     │            │          │
   │          │            │  [120 Ω] │              │ [120 Ω]  │            │          │
   └────┬─────┘            └──────────┘              └──────────┘            └────┬─────┘
        │ GND                                                                     │ GND
        └───────────────────────── czarny – wspólna masa ─────────────────────────┘
```

## Lista połączeń

| Skąd | Dokąd | Kolor |
|---|---|---|
| ESP32 **3V3** | moduł **3.3V** | czerwony |
| ESP32 **GND** | moduł **GND** | czarny |
| ESP32 **D5** (GPIO 5) | moduł **CAN TX** | żółty |
| ESP32 **D4** (GPIO 4) | moduł **CAN RX** | zielony |
| moduł 1 **CANH** | moduł 2 **CANH** | fioletowy |
| moduł 1 **CANL** | moduł 2 **CANL** | pomarańczowy |
| ESP32 1 **GND** | ESP32 2 **GND** | czarny |

Pierwsze cztery wiersze: osobno w każdym zestawie. Ostatnie trzy: między zestawami.

## Uwagi

- **CAN TX / CAN RX**: D5 nadaje do modułu (CAN TX), moduł oddaje odebrane dane na D4 (CAN RX).
  Zamiana żółtego z zielonym to najczęstszy błąd: wtedy nic nie przechodzi.
- **Nie podłączać** do VIN (5 V), TX0/RX0 (komunikacja z Makiem) ani TX2/RX2 (łatwo pomylić z D4/D5).
- **Przewody nasunięte do końca**: gniazdko Dupont założone do połowy nie styka (tak było przy
  pierwszym teście: GPIO 4 „wisiał”).
- **[120 Ω]**: rezystor wbudowany w moduł Waveshare. Na biurku zostaje (po jednym na każdym końcu
  magistrali). Przed podłączeniem do auta usunąć go z modułu 2, patrz [Części i połączenia](polaczenia.md).
- **W Leonie** zostaje tylko zestaw 2: fioletowy, pomarańczowy i czarny idą do CAN-H, CAN-L i masy
  za radiem (Posi-Tap).
- Nazwy portów na Macu (`/dev/cu.usbserial-…`) zmieniają się po przełożeniu kabli; płytki
  rozróżnia MAC.
