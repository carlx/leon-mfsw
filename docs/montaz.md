# Montaż w aucie (plan z 12.12.2026)

Stan na 12.12.2026: zasilanie po stacyjce jest już poprowadzone do komory radia, przetwornica
ustawiona i sprawdzona z ESP32 na biurku. Zostały luty przy kostce radia, spięcie płytek
i włożenie radia.

Lista do odhaczania w telefonie: https://claude.ai/artifact/2AmAb3hq6b5yY8jWcABd2y
Piny radia, bezpiecznik 42, moduł CAN i przetwornica na zdjęciach:
https://claude.ai/artifact/4mmTNDmiZsvKmiE98VNsVp

## Zanim zaczniesz

- **Kod radia (SAFE).** Po odłączeniu zasilania radio może poprosić o 4-cyfrowy kod. Mieć kartę
  radia (Radio Pass) albo kod z dokumentów auta.
- **Przedłużacz 230 V** do auta, dla stacji lutowniczej.
- **Program na płytce AUTO tylko słucha CAN** (`AUTO_POTWIERDZA_RAMKI 0`). Przyciski działają tylko
  przy wpiętym radiu, bo to radio potwierdza ramki. Bez radia magistrala w kółko powtarza jedną
  ramkę (pierwszy podsłuch 12.12.2026).

Do zabrania: lutownica, cyna, kalafonia, koszulki termokurczliwe, taśma samowulkanizująca, taśma
materiałowa do wiązek, opaski, miernik, szpilki, obcinaczki, opalarka lub zapalniczka, ESP32 AUTO
z modułem CAN, przetwornica MP1584 z przewodami, laptop z kablem USB.

## Kostka radia (czarny blok)

Od strony przewodów (tak, jak się lutuje) lewa kolumna od góry:

| Pin | Sygnał | Zapłon ON, czarny grot na 12 |
|---|---|---|
| 9 | CAN-H | ok. 2,2 V |
| 10 | CAN-L | ok. 2,8 V |
| 11 | puste | – |
| 12 | masa | – |

Od strony styków (wtyczka wyjęta z radia) to prawa kolumna, ta sama kolejność od góry.

![Przewody za kostką](kostka-przewody.jpg)

Kolory przewodów (zdjęcie 13.12.2026): **9 CAN-H cienki pomarańczowo-fioletowy, 10 CAN-L cienki
pomarańczowo-brązowy, 12 masa gruby brązowy.** Czerwono-żółty obok to 15, stałe +12 V: nie ruszać.
W komorze radia nie ma śrubki do masy, więc masa idzie z brązowego przewodu (żyła miedziana 1 mm²
do IN−). Taśmę wiązki odwinąć na 10–12 cm; od kostki: masa (min. 3 cm od plastiku, lutować pierwszą,
4–6 s), CAN-H, CAN-L, co 2–3 cm.

## Kolejność (kluczyk wyjęty)

1. **Sprawdzić piny miernikiem** przed lutowaniem (tabela wyżej), potem zapłon wyłączyć.
2. **Masa:** przewód auta z pinu 12 → **IN−** przetwornicy. Jedno połączenie wystarcza: w MP1584
   IN− i OUT− są połączone, więc ESP32 i moduł CAN dostają masę przez przetwornicę.
3. **CAN-H:** pin 9 → CANH modułu CAN. **CAN-L:** pin 10 → CANL. Przewody CAN skręcić ze sobą.
4. Luty na przewodach auta przesunięte względem siebie o 2–3 cm (nigdy obok siebie).
5. **Izolacja lutów na przewodach auta** (koszulki nie da się nasunąć, bo przewodu nie
   przecinamy): wygładzić lut, zmyć topnik alkoholem izopropylowym, taśmę samowulkanizującą
   naciągnąć ok. 2× i owijać z zakładką do połowy, 1–2 cm przed i za lutem. Na wierzch taśma
   materiałowa. Zwykła taśma PVC gorzej (w cieple się odkleja).
6. **Plus:** kabel z rozgałęźnika → **IN+** przetwornicy, lut i koszulka termokurczliwa
   (nasunąć przed lutowaniem).
7. **Odciążyć luty:** przypiąć swoje przewody opaską do wiązki kilka cm od lutów.

Prostsza alternatywa bez lutowania na przewodach auta: przejściówka quadlock 1:1, lutuje się do jej
przewodów.

## Przetwornica MP1584

![Spód MP1584](mp1584-spod.jpg) ![Wierzch MP1584](mp1584-wierzch.jpg)

- Napisy są tylko od spodu: **IN+ lewy górny, IN− lewy dolny, OUT+ prawy górny, OUT− prawy dolny**.
  Od wierzchu strony są zamienione (wejście po prawej).
- Każde pole ma 2 połączone otwory. Drugi otwór OUT+/OUT− może zasilić odbiornik Bluetooth.
- Ustawiona na **5,07 V** (fabrycznie ok. 10 V). Śrubkę potencjometru zabezpieczyć lakierem.
- Wyjście: Dupont czerwony OUT+ → **VIN** ESP32 (1. pin od USB), czarny OUT− → **GND** (2. pin).
  Wejście: miedziany przewód 1 mm², nie Dupont.

## Spięcie i obudowa

- Duponty na pinach ESP32 i modułu CAN zabezpieczyć taśmą albo kroplą kleju na gorąco.
- **Przetwornica:** koszulka termokurczliwa ok. 20–25 mm na całość albo pianka pod spód
  i owinięcie taśmą izolacyjną + materiałową. Nie zwykła taśma biurowa (w cieple się odkleja).
  Przy < 0,5 A prawie się nie grzeje, może być szczelnie zamknięta.
- **ESP32 z modułem CAN:** koszulka ok. 40–50 mm albo małe plastikowe pudełko z pianką.
  Antena BLE (wężyk na końcu ESP32, z dala od USB) nie może być przykryta metalem ani folią.
- Całość przypiąć opaską, z dala od ostrych krawędzi i radiatora radia.

## Test przed wsunięciem radia

1. Nigdzie gołej miedzi.
2. Kostka wpięta do radia (radio jeszcze nie wsunięte).
3. Zapłon: dioda ESP32 świeci (VIN–GND ok. 5 V).
4. Radio gra (ewentualnie kod).
5. iPhone: „Kierownica Leon” połączona.
6. Przyciski: ▶ i 🔇 play/pauza, ▲▲/▼▼ krótko utwór, przytrzymane przewijanie, vol± głośność, ◀ Siri.
7. **Przytrzymać ⟳ 5 s:** na laptopie pojawia się sieć „Leon-OTA” (sprawdzone w aucie 13.12.2026).
8. Kluczyk OFF: dioda ESP32 gaśnie.

Potem wsunąć radio bez przygniatania przewodów i powtórzyć krótki test.

## Aktualizacja programu po montażu (WiFi)

1. Zapłon ON, przytrzymać ⟳ 5 s (albo przez USB polecenie `OTA ON`).
2. Na laptopie: `tools/wgraj-przez-wifi.sh` (kompiluje, łączy z „Leon-OTA”, wgrywa, wraca do WiFi).
3. Hasło sieci w `firmware/leon/sekrety.h` (poza gitem). Sieć sama znika po 10 min.
4. Nowa wersja potwierdza się sama po 20 s pracy z zapłonem. Jeśli się zawiesi wcześniej, po
   ponownym włączeniu zapłonu ESP32 wraca do poprzedniej wersji.
5. **Podsłuch przez WiFi:** zapłon ON, ⟳ 5 s, na laptopie `tools/podsluch-wifi.sh 600`
   (10 minut, Ctrl+C wcześniej). Plik w `~/Documents/LeonCAN-logi`.

## Zrobione wcześniej (12.12.2026)

- Kody przycisków z podsłuchu (ramka 0x5C1) i przypisanie akcji: `docs/ustalenia.md`.
- CAN gaśnie 1–2 s po wyłączeniu zapłonu; otwarcie auta budzi go na ok. 10 s (`HANDOFF.md`).
- Zasilanie: rozgałęźnik w gnieździe 42 (siedzi odwrotnie, działa; brak miejsca na obrócenie),
  bezpiecznik 7,5 A (docelowo 2–3 A), kabel głośnikowy 1 mm² miedziany do komory radia, na końcu
  12 V przy zapłonie i 0 V bez kluczyka. Przewód fabryczny rozgałęźnika jest aluminiowy (CCA), lut
  Cu–CCA zostawiony; przy restartach ESP32 sprawdzić go najpierw.
- Zakupy: https://claude.ai/artifact/RbuqGTyLVN6MATNTJgeFrj
