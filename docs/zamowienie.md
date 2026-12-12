# Zamówienie: wszystko w jednym (AliExpress)

Jedno zamówienie na: test na biurku (symulacja kierownicy), pierwszy test w aucie bez
lutowania i wersję polutowaną na stałe. Ceny orientacyjne.

## Elektronika

| # | Część | Ilość | Szukaj | Po co | Cena |
|---|---|---|---|---|---|
| 1 | ESP32 DevKit **WROOM-32**, z przylutowanymi pinami | **2** | `ESP32 WROOM-32 DevKit` | 1 symulator kierownicy, 1 docelowy do auta (po testach symulator zostaje jako zapas) | 40 zł |
| 2 | Moduł CAN **SN65HVD230**, z przylutowanymi pinami | **2** | `SN65HVD230 CAN module` | jak wyżej | 14 zł |
| 3 | Przetwornica 12 V → 5 V **MP1584EN** | 2 | `MP1584EN mini buck` | zasilanie w aucie, wersja polutowana (1 + 1 zapas) | 6 zł |
| 4 | Rezystory 120 Ω | 1 zestaw | `resistor 120 ohm 1/4W` | zapas; moduły mają 120 Ω przylutowane na stałe (bez zworki), więc na biurku zwykle niepotrzebne | 3 zł |

## Płytki i połączenia

| # | Część | Ilość | Szukaj | Po co | Cena |
|---|---|---|---|---|---|
| 7 | Przewody Dupont **F-F** (żeńsko-żeńskie) + M-F, po 40 szt. | po 1 | `dupont jumper wire 40pcs` | łączenie modułów bez lutowania, pin do pinu (bez płytki stykowej) | 10 zł |
| 8 | Płytka uniwersalna dwustronna 5×7 cm | 1 | `double sided perfboard 5x7` | wersja polutowana | 3 zł |
| 9 | Listwa gniazd goldpin 1×40, raster 2,54 | 1 | `female header 2.54 1x40` | moduły wpinane w płytkę (łatwa wymiana): 15 + 15 pinów pod ESP32, 4 pod moduł CAN | 2 zł |
| 10 | Przewód silikonowy 22 AWG, kilka kolorów | 1 zestaw | `22AWG silicone wire kit` | połączenia w wersji polutowanej | 15 zł |
| 11 | Koszulki termokurczliwe | 1 zestaw | `heat shrink tube kit` | izolacja | 8 zł |

## Do auta

| # | Część | Ilość | Szukaj | Po co | Cena |
|---|---|---|---|---|---|
| 12 | Złączki **Posi-Tap** na cienkie przewody (22–18 AWG) | 1 opak. | `Posi-Tap connector 22-18 AWG` | wpięcie w CAN-H, CAN-L, masę i +12 V za radiem bez cięcia | 15 zł |
| 13 | Szybkozłączki **Wago 221** | 1 opak. | `Wago 221-412` | łączenie przewodów bez lutowania (etap 1) | 8 zł |
| 14 | Oprawka bezpiecznika w przewodzie (mini) + bezpieczniki **1 A** | 1 + kilka | `inline mini blade fuse holder`, `mini blade fuse 1A` | ochrona instalacji przy zasilaniu po stacyjce | 6 zł |
| 15 | Klucze do wyjmowania radia VW/Seat | 1 para | `radio removal tool VW` | wyjęcie radia SE 359 | 5 zł |
| 16 | Mała obudowa plastikowa ok. 70×50×25 mm | 1 | `plastic project box 70x50x25` | wersja na stałe za radiem | 6 zł |
| 17 | Ładowarka USB do zapalniczki | 1 | `car usb charger` | zasilanie w pierwszym teście w aucie (pomiń, jeśli masz) | 10 zł |

## Razem

Ok. **155 zł** ze wszystkim. Zapasu nie trzeba: po testach ESP32 i moduł CAN z symulatora
kierownicy są wolne i służą za zapas (np. gdyby któryś moduł się uszkodził).

Przy wyborze ofert:

- ESP32: **WROOM-32** (32E / 32D też dobre), nie S2, S3, C3. Zwracać uwagę, który wariant jest
  zaznaczony pod linkiem.
- Kable USB do ESP32 (micro-USB lub USB-C, zależnie od płytki) muszą przesyłać dane, nie tylko
  ładować.

## Narzędzia

Kupione na Allegro 06.12.2026 (pełna lista w `HANDOFF.md`, sekcja „Narzędzia i dodatkowe
części”):

- [x] Multimetr UNI-T UT-33C+ + przewody z krokodylkami.
- [x] Stacja lutownicza WEP 937D, cyna Sn60Pb40 1 mm, kalafonia, czyścik grota, plecionka.
- [x] Klucze do wyjmowania radia (poz. 15 kupiona na Allegro zamiast AliExpress).
- [x] Oprawka bezpiecznika mini (poz. 14), **bez bezpiecznika**: dokupić mini 2–3 A.
- [ ] Ściągacz izolacji lub nożyk.
- [ ] Opaski zaciskowe i taśma dwustronna do przymocowania obudowy.

## Co do czego (etapy)

| Etap | Części |
|---|---|
| Test na biurku (symulacja kierownicy) | 1, 2, 7 + 2 kable USB (naciśnięcia przycisków wysyłane z laptopa) |
| Pierwszy test w aucie, bez lutowania | ESP32 i moduł CAN z biurka, 7, 12, 13, 15, 17 |
| Wersja polutowana na stałe | 3, 8, 9, 10, 11, 12, 14, 16 |
