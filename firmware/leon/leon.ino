// Leon MFSW -> Spotify. Ten sam program na obu płytkach, rolę wybiera MAC:
//
//  KIEROWNICA (tylko na biurku): przyjmuje z USB polecenia "BTN <NAZWA>" i nadaje na CAN ramkę
//    0x5C1 z kodem przycisku (naciśnięcie, po 150 ms puszczenie). Tryb NO_ACK, bo druga płytka
//    nic nie nadaje.
//  AUTO (docelowa, do Leona): CAN tylko nasłuch (LISTEN_ONLY), rozpoznaje przycisk i wysyła do
//    telefonu klawisz multimedialny przez Bluetooth LE (HID "consumer control", bez aplikacji
//    na telefonie). Przez USB wypisuje podgląd dla aplikacji na Maca.
//
// Protokół USB (115200, linie tekstu):
//   Mac -> płytka:  WHO | BTN NEXT|PREV|RIGHT|LEFT|VOLUP|VOLDOWN|MUTE|MODE
//                   SPEED 50|100|125|250|500|AUTO              (obie: prędkość CAN w kbit/s)
//                   SNIFF ON|OFF                               (auto: podsłuch wszystkich ramek)
//                   SZUM ON|OFF                                (kierownica: udawany ruch auta)
//                   OTA ON|OFF                                 (obie: sieć WiFi do aktualizacji
//                                                               i podsłuchu przez WiFi, port 2323)
//   płytka -> Mac:  ROLE KIEROWNICA|AUTO
//                   TX <NAZWA> <OK|blad>                       (kierownica)
//                   RX <dane hex> <NAZWA|?> <AKCJA|-> <BT|NOBT> (auto)
//                   BT ON|OFF                                  (auto: telefon połączony / nie)
//                   DIAG CRX OK|ZLE                            (obie: okablowanie modułu CAN)
//                   SPEED <kbit/s> USTAWIONA|OK|BRAK, SPEED SZUKAM
//                   SNIFF ON|OFF, SZUM ON|OFF
//   podsłuch (auto, SNIFF ON):
//                   F <ID hex> <dane hex|->   ramka, gdy jej dane się zmieniły (i pierwsza z danym ID)
//                   N <ID hex> <ile>          co sekundę: ile ramek z tym ID w ostatniej sekundzie
//                   S <ramek> <pominięte> <ile ID>   co sekundę: podsumowanie
//   Wysyłane są tylko zmiany, bo 115200 bit/s przez USB to za mało na każdą ramkę z auta.
//
// Przyciski na kierownicy Leona (zdjęcia 22.11.2026): lewe ramię vol−, ▶, vol+, ◀; prawe ⟳ (źródło),
// ▲▲, 🔇, ▼▼. Kody w tabeli PRZYCISKI potwierdzone podsłuchem w Leonie 12.12.2026.

#include <Arduino.h>
#include <BLE.h>
#include <hid/HIDTypes.h>
#include "driver/twai.h"
#include "esp_mac.h"
#include <WiFi.h>
#include <ArduinoOTA.h>
#include "esp_ota_ops.h"
#include <lwip/sockets.h>
#include "sekrety.h"   // HASLO_OTA (poza gitem, wzór: sekrety.h.przyklad)

// Test na biurku (płytka KIEROWNICA): 1 = udaje płytkę AUTO i co 10 ms podsuwa zmyśloną ramkę
// 0x123, żeby sprawdzić podsłuch przez WiFi i potwierdzanie wersji bez auta. Do auta zawsze 0.
#define TEST_NA_BIURKU 0

static const gpio_num_t PIN_TX = GPIO_NUM_5;   // -> CAN TX modułu
static const gpio_num_t PIN_RX = GPIO_NUM_4;   // <- CAN RX modułu
static const uint32_t ID_PRZYCISKI = 0x5C1;
static const uint8_t MAC_KIEROWNICA[6] = {0x64, 0x89, 0x14, 0x4d, 0x0a, 0x24};  // zamienione 12.12.2026 (było b4:a6:4a:73:01:34)
static const char *NAZWA_BT = "Kierownica Leon";

// Akcja w telefonie: bity raportu consumer control (kolejność jak w deskryptorze niżej).
enum Akcja : uint8_t {
  BRAK = 0, NASTEPNY = 1 << 0, POPRZEDNI = 1 << 1, PLAY_PAUZA = 1 << 2,
  GLOSNIEJ = 1 << 3, CICHEJ = 1 << 4,
  DO_PRZODU = 1 << 5, DO_TYLU = 1 << 6, // przewijanie (Fast Forward / Rewind): iOS ignoruje
  SIRI = 1 << 7                         // Voice Command (0xCF): na iOS włącza Siri
};

struct Przycisk {
  const char *nazwa;
  uint8_t kod;    // bajt 0 ramki 0x5C1
  Akcja akcja;    // co wysłać do telefonu
  bool trzymaj;   // klawisz w telefonie wciśnięty tak długo, jak przycisk na kierownicy (próba przewijania)
};

// Radio i tak reaguje na każdy przycisk (ESP32 tylko słucha), więc akcje w telefonie są tylko pod
// przyciskami, które w trybie AUX nic nie robią w radiu (ustalenia.md). Głośność, wyciszenie
// i źródło zostają w radiu.
// Kody potwierdzone podsłuchem w Leonie 12.12.2026 (ramka 0x5C1, 1 bajt, puszczenie = 00).
// Przypisanie po teście z iPhone'em 12.12.2026 (decyzje użytkownika): ▲▲/▼▼ krótko utwory, trzymane
// przewijanie; ▶ i wyciszenie play/pauza; vol± także w telefonie (radio też zmienia głośność);
// ◀ Siri (działa); źródło zostaje w radiu.
static const Przycisk PRZYCISKI[] = {
  {"NEXT", 0x04, NASTEPNY, true},   // ▲▲  krótko: następny, trzymany: przewijanie (sprawdzone)
  {"PREV", 0x05, POPRZEDNI, true},  // ▼▼  krótko: poprzedni, trzymany: przewijanie do tyłu
  {"VOLUP", 0x06, GLOSNIEJ},    // vol+ (radio i telefon)
  {"VOLDOWN", 0x07, CICHEJ},    // vol− (radio i telefon)
  {"RIGHT", 0x02, PLAY_PAUZA},  // ▶   play / pauza
  {"LEFT", 0x03, SIRI, true},   // ◀   Siri (sprawdzone 12.12.2026)
  {"MUTE", 0x2B, PLAY_PAUZA},   // 🔇  play / pauza
  {"MODE", 0x01, BRAK},         // ⟳  (źródło: radio / CD / AUX)
};

static const Przycisk *poKodzie(uint8_t kod) {
  for (auto &p : PRZYCISKI) if (p.kod == kod) return &p;
  return nullptr;
}

static const Przycisk *poNazwie(const String &nazwa) {
  for (auto &p : PRZYCISKI) if (nazwa.equalsIgnoreCase(p.nazwa)) return &p;
  return nullptr;
}

static const char *nazwaAkcji(Akcja a) {
  switch (a) {
    case NASTEPNY: return "NASTEPNY";
    case POPRZEDNI: return "POPRZEDNI";
    case PLAY_PAUZA: return "PLAY_PAUZA";
    case GLOSNIEJ: return "GLOSNIEJ";
    case CICHEJ: return "CICHEJ";
    case DO_PRZODU: return "DO_PRZODU";
    case DO_TYLU: return "DO_TYLU";
    case SIRI: return "SIRI";
    default: return "-";
  }
}

static bool kierownica = false;

// ---------------------------------------------------------------- CAN

static bool diagnostykaCrx() {
  // Wolna magistrala: moduł podaje na CAN RX stan wysoki. Podciąganie w górę i w dół odróżnia
  // pin sterowany przez moduł od wiszącego przewodu.
  pinMode(PIN_TX, OUTPUT);
  digitalWrite(PIN_TX, HIGH);
  delay(5);
  pinMode(PIN_RX, INPUT_PULLUP);   delay(5); int gora = digitalRead(PIN_RX);
  pinMode(PIN_RX, INPUT_PULLDOWN); delay(5); int dol = digitalRead(PIN_RX);
  pinMode(PIN_RX, INPUT);
  return gora && dol;
}

// TYMCZASOWO (12.12.2026, podsłuch przy wyjętym radiu): AUTO potwierdza ramki (ACK), bo bez radia
// nikt inny ich nie potwierdza i bramka w kółko powtarza jedną ramkę. Nadal nic nie wysyła z danymi.
// Po podsłuchu ustawić 0 i wgrać ponownie (docelowo tylko LISTEN_ONLY).
#define AUTO_POTWIERDZA_RAMKI 0   // 12.12.2026 przywrócone 0 (docelowo radio wpięte, ESP32 tylko słucha)

static const int PREDKOSCI[] = {100, 500, 125, 250, 50};   // kbit/s, w kolejności szukania
static int predkosc = 100;
static bool canDziala = false;

static bool znanaPredkosc(int k) {
  for (int p : PREDKOSCI) if (p == k) return true;
  return false;
}

static twai_timing_config_t ustawieniaPredkosci(int k) {
  switch (k) {
    case 50: return TWAI_TIMING_CONFIG_50KBITS();
    case 125: return TWAI_TIMING_CONFIG_125KBITS();
    case 250: return TWAI_TIMING_CONFIG_250KBITS();
    case 500: return TWAI_TIMING_CONFIG_500KBITS();
    default: return TWAI_TIMING_CONFIG_100KBITS();
  }
}

// (Ponowne) uruchomienie kontrolera CAN z daną prędkością.
static bool uruchomCan(int k) {
  if (canDziala) {
    twai_stop();
    twai_driver_uninstall();
    canDziala = false;
  }
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(
      PIN_TX, PIN_RX, kierownica ? TWAI_MODE_NO_ACK : (AUTO_POTWIERDZA_RAMKI ? TWAI_MODE_NORMAL : TWAI_MODE_LISTEN_ONLY));
  g.rx_queue_len = 128;   // w aucie ramek jest dużo: domyślne 5 szybko by się przepełniło
  twai_timing_config_t t = ustawieniaPredkosci(k);
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  if (twai_driver_install(&g, &t, &f) != ESP_OK || twai_start() != ESP_OK) {
    Serial.println("DIAG CAN START BLAD");
    return false;
  }
  canDziala = true;
  predkosc = k;
  return true;
}

static void startCan() {
  bool ok = diagnostykaCrx();
  Serial.printf("DIAG CRX %s\n", ok ? "OK" : "ZLE");
  uruchomCan(predkosc);
}

// Przy złej prędkości nie przychodzi żadna poprawna ramka. Słucha po 1,5 s na każdej prędkości
// i zostaje na pierwszej, na której coś odebrał. Tylko słuchanie: niczego nie nadaje.
static void szukajPredkosci() {
  Serial.println("SPEED SZUKAM");
  for (int k : PREDKOSCI) {
    if (!uruchomCan(k)) continue;
    int ramki = 0;
    twai_message_t m;
    uint32_t start = millis();
    while (millis() - start < 1500) {
      if (twai_receive(&m, pdMS_TO_TICKS(50)) == ESP_OK) ramki++;
    }
    Serial.printf("DIAG SPEED %d ramek=%d\n", k, ramki);
    if (ramki >= 3) {
      Serial.printf("SPEED %d OK\n", k);
      return;
    }
  }
  uruchomCan(100);
  Serial.println("SPEED 100 BRAK");   // na żadnej prędkości nic nie przyszło
}

// Po błędach magistrali (np. odłączony przewód) kontroler przechodzi w BUS-OFF: wróć do pracy.
static void pilnujCan() {
  if (!canDziala) return;
  twai_status_info_t s;
  if (twai_get_status_info(&s) != ESP_OK) return;
  if (s.state == TWAI_STATE_BUS_OFF) twai_initiate_recovery();
  else if (s.state == TWAI_STATE_STOPPED) twai_start();
}

static esp_err_t nadaj(uint8_t kod) {
  twai_message_t m = {};
  m.identifier = ID_PRZYCISKI;
  m.data_length_code = 2;
  m.data[0] = kod;
  m.data[1] = 0x00;
  return twai_transmit(&m, pdMS_TO_TICKS(100));
}

// KIEROWNICA, tylko do testu podsłuchu na biurku: udaje ruch w aucie. Co 100 ms kilka ramek:
// jedna zmienia się ciągle (jak obroty), jedna powoli (jak temperatura), jedna stoi (jak drzwi)
// i 0x5C1 „nic nie wciśnięte”. Wszystkie ID poza 0x5C1 są zmyślone.
static bool szum = false;

static void nadajRamke(uint32_t id, const uint8_t *dane, uint8_t dlc) {
  twai_message_t m = {};
  m.identifier = id;
  m.data_length_code = dlc;
  memcpy(m.data, dane, dlc);
  twai_transmit(&m, pdMS_TO_TICKS(20));
}

static void nadajSzum() {
  static uint32_t ostatnio = 0;
  static uint8_t licznik = 0;
  if (!szum || millis() - ostatnio < 100) return;
  ostatnio = millis();
  licznik++;
  const uint8_t obroty[8] = {0x12, licznik, (uint8_t)(0x40 + (licznik & 0x0F)), 0, 0, 0, 0, (uint8_t)(licznik ^ 0x5A)};
  const uint8_t temperatura[2] = {0x55, (uint8_t)(0x30 + licznik / 64)};
  const uint8_t drzwi[4] = {0x00, 0x00, 0x08, 0x00};
  const uint8_t przyciski[2] = {0x00, 0x00};
  nadajRamke(0x280, obroty, 8);
  nadajRamke(0x35B, temperatura, 2);
  nadajRamke(0x470, drzwi, 4);
  nadajRamke(ID_PRZYCISKI, przyciski, 2);
}

// ---------------------------------------------------------------- Bluetooth (tylko AUTO)

// Deskryptor HID: wyłącznie klawisze multimedialne (bez klawiatury, żeby iOS nie chował
// klawiatury ekranowej). 5 przycisków po 1 bicie + 3 bity wypełnienia.
// clang-format off
static const uint8_t RAPORT_HID[] = {
  USAGE_PAGE(1),      0x0C,  // Consumer
  USAGE(1),           0x01,  // Consumer Control
  COLLECTION(1),      0x01,  // Application
  REPORT_ID(1),       0x01,
  LOGICAL_MINIMUM(1), 0x00,
  LOGICAL_MAXIMUM(1), 0x01,
  REPORT_SIZE(1),     0x01,
  REPORT_COUNT(1),    0x08,
  USAGE(1),           0xB5,  // Scan Next Track
  USAGE(1),           0xB6,  // Scan Previous Track
  USAGE(1),           0xCD,  // Play/Pause
  USAGE(1),           0xE9,  // Volume Increment
  USAGE(1),           0xEA,  // Volume Decrement
  USAGE(1),           0xB3,  // Fast Forward
  USAGE(1),           0xB4,  // Rewind
  USAGE(1),           0xCF,  // Voice Command (Siri)
  HIDINPUT(1),        0x02,  // Data, Variable, Absolute
  END_COLLECTION(0)
};
// clang-format on

static BLECharacteristic raportMedia;
static volatile bool btPolaczony = false;
static volatile bool btZmiana = false;

static void startBluetooth() {
  if (!BLE.begin(NAZWA_BT)) {
    Serial.println("DIAG BT START BLAD");
    return;
  }
  // HID wymaga szyfrowanego połączenia: parowanie "Just Works" (bez PIN), z zapamiętaniem.
  BLESecurity sec = BLE.getSecurity();
  sec.setIOCapability(BLEIOCapability::NoInputNoOutput);
  sec.setAuthenticationMode(true, false, true);
  sec.onAuthenticationComplete([](const BLEConnInfo &c, bool ok) {
    Serial.printf("DIAG BT PAROWANIE %s szyfr=%d bond=%d\n", ok ? "OK" : "BLAD", c.isEncrypted(), c.isBonded());
  });

  BLEServer server = BLE.createServer();
  server.onConnect([](BLEServer, const BLEConnInfo &c) {
    btPolaczony = true;
    btZmiana = true;
    Serial.printf("DIAG BT POLACZENIE %s szyfr=%d bond=%d\n", c.getAddress().toString().c_str(),
                  c.isEncrypted(), c.isBonded());
    // iOS przekazuje przyciski z HID dopiero po sparowaniu (szyfrowane łącze). Bez tego łączy się,
    // zapisuje na powiadomienia, ale naciśnięcia do Spotify nie docierają: poproś telefon o parowanie.
    if (!c.isEncrypted()) BLE.getSecurity().startSecurity(c);
  });
  server.onDisconnect([](BLEServer, const BLEConnInfo &, uint8_t) {
    btPolaczony = false;
    btZmiana = true;
    BLE.startAdvertising();
  });

  BLEHIDDevice hid(server);
  hid.manufacturer("leon-mfsw");
  hid.pnp(0x02, 0x303A, 0x4C45, 0x0100);   // 0x303A: Espressif
  hid.hidInfo(0x00, 0x01);
  hid.reportMap(RAPORT_HID, sizeof(RAPORT_HID));
  hid.setBatteryLevel(100);
  raportMedia = hid.inputReport(1);
  raportMedia.onSubscribe([](BLECharacteristic &, const BLEConnInfo &, uint16_t v) {
    Serial.printf("DIAG BT SUBSKRYPCJA %u\n", v);   // 1 = telefon odbiera przyciski
  });
  raportMedia.onStatus([](BLECharacteristic &, BLECharacteristic::NotifyStatus s, uint32_t code) {
    Serial.printf("DIAG BT WYSYLKA status=%d kod=%lu\n", (int)s, (unsigned long)code);
  });
  server.start();

  BLEAdvertising adv = BLE.getAdvertising();
  adv.setName(NAZWA_BT);   // bez nazwy w ogłoszeniu iPhone nie pokazuje płytki w Ustawieniach → Bluetooth
  adv.setAppearance(BLE_APPEARANCE_HID_GENERIC);
  adv.setScanResponse(true);
  adv.start();
}

static void ustawKlawisze(uint8_t bity) {
  raportMedia.setValue(&bity, 1);
  raportMedia.notify();
}

static void wyslijDoTelefonu(Akcja a) {
  uint8_t bity = a;
  raportMedia.setValue(&bity, 1);
  raportMedia.notify();
  delay(100);
  bity = 0;   // puszczenie klawisza
  raportMedia.setValue(&bity, 1);
  raportMedia.notify();
}

// ---------------------------------------------------------------- AUTO: podsłuch wszystkich ramek

struct Slot {
  uint32_t klucz;   // ID; najwyższy bit = ID rozszerzone (29-bitowe)
  uint8_t dlc;
  uint8_t dane[8];
  uint16_t licznik;   // ramek w bieżącej sekundzie
  bool zgloszony;     // aplikacja zna już dane tego ID
};
static const int MAX_ID = 128;
static Slot tabela[MAX_ID];
static int ileId = 0;
static bool podsluch = false;
static uint32_t ramekSek = 0, pominiete = 0, ostatniRaport = 0;

static int zapiszId(char *buf, size_t n, uint32_t klucz) {
  return klucz & 0x80000000u ? snprintf(buf, n, "%08lX", (unsigned long)(klucz & 0x1FFFFFFF))
                             : snprintf(buf, n, "%03lX", (unsigned long)klucz);
}

// Indeks w tabeli (nowy, jeśli ID jeszcze nie było), -1 gdy tabela pełna.
static int indeksId(uint32_t klucz) {
  for (int i = 0; i < ileId; i++) if (tabela[i].klucz == klucz) return i;
  if (ileId >= MAX_ID) return -1;
  tabela[ileId] = {};
  tabela[ileId].klucz = klucz;
  return ileId++;
}

static void wlaczPodsluch(bool wl) {
  podsluch = wl;
  ileId = 0;   // od nowa: aplikacja dostanie pierwszą ramkę każdego ID
  ramekSek = pominiete = 0;
  ostatniRaport = millis();
  Serial.printf("SNIFF %s\n", wl ? "ON" : "OFF");
}

static void zglosRamke(const twai_message_t &m) {
  if (m.rtr) return;
  ramekSek++;
  int i = indeksId(m.identifier | (m.extd ? 0x80000000u : 0));
  if (i < 0) {   // ponad 128 różnych ID: w Leonie raczej niemożliwe
    pominiete++;
    return;
  }
  Slot *s = &tabela[i];
  s->licznik++;
  uint8_t dlc = m.data_length_code > 8 ? 8 : m.data_length_code;
  if (s->zgloszony && dlc == s->dlc && memcmp(s->dane, m.data, dlc) == 0) return;   // bez zmian

  char linia[40] = "F ";
  int n = 2;
  n += zapiszId(linia + n, sizeof linia - n, s->klucz);
  linia[n++] = ' ';
  for (int i = 0; i < dlc; i++) n += snprintf(linia + n, sizeof linia - n, "%02X", m.data[i]);
  if (dlc == 0) linia[n++] = '-';
  linia[n++] = '\n';
  // USB nie nadąża: nie wysyłaj teraz, nie zapamiętuj, więc zmiana wyjdzie przy następnej ramce.
  if (Serial.availableForWrite() < n) {
    pominiete++;
    return;
  }
  Serial.write((const uint8_t *)linia, n);
  s->zgloszony = true;
  s->dlc = dlc;
  memcpy(s->dane, m.data, dlc);
}

static void raportPodsluchu() {
  if (millis() - ostatniRaport < 1000) return;
  ostatniRaport = millis();
  char linia[32];
  for (int i = 0; i < ileId; i++) {
    Slot &s = tabela[i];
    if (!s.licznik) continue;
    int n = snprintf(linia, sizeof linia, "N ");
    n += zapiszId(linia + n, sizeof linia - n, s.klucz);
    n += snprintf(linia + n, sizeof linia - n, " %u\n", s.licznik);
    if (Serial.availableForWrite() >= n) Serial.write((const uint8_t *)linia, n);
    s.licznik = 0;
  }
  Serial.printf("S %lu %lu %d\n", (unsigned long)ramekSek, (unsigned long)pominiete, ileId);
  ramekSek = pominiete = 0;
}

// ---------------------------------------------------------------- aktualizacja przez WiFi (OTA)
// Na co dzień WiFi jest wyłączone. Przytrzymanie ⟳ przez 5 s (albo polecenie "OTA ON" z USB) włącza
// sieć „Leon-OTA” (płytka: 192.168.4.1, hasło w sekrety.h) i czeka na nowy program. Sieć sama się
// wyłącza po 10 minutach, jeśli nic nie zostało wgrane. Wgrywanie: espota.py na 192.168.4.1:3232.

static const char *NAZWA_WIFI = "Leon-OTA";
static const uint8_t KOD_OTA = 0x01;   // ⟳ (źródło): w telefonie nic nie robi
static const uint32_t OTA_TRZYMAJ_MS = 5000;
static const uint32_t OTA_CZAS_MS = 10UL * 60 * 1000;
static bool otaWl = false;
static volatile bool otaTrwa = false;
static uint32_t otaOd = 0;
static uint32_t przyciskOtaOd = 0;   // kiedy wciśnięto ⟳ (0 = nie jest trzymany)

// Podsłuch przez WiFi: w sieci „Leon-OTA” laptop łączy się z 192.168.4.1:2323 (tools/podsluch-wifi.sh)
// i dostaje KAŻDĄ ramkę CAN, linia "<ms> <ID> <dane hex|->", a co sekundę "# <ms> ramek=… pominiete=…
// bt=ON|OFF". Póki laptop jest połączony, sieć się nie wyłącza. Tylko słuchanie: nic nie nadaje na CAN.
static const uint16_t PORT_PODSLUCHU = 2323;
static WiFiServer serwerPodsluchu(PORT_PODSLUCHU);
static WiFiClient klientPodsluchu;
static char buforWifi[6144];
static size_t ileWifi = 0;
static uint32_t ramekWifi = 0, pominieteWifi = 0, ostatnioWifi = 0, raportWifi = 0;
static uint32_t postepWifi = 0;           // kiedy ostatnio coś faktycznie poszło do laptopa
static const uint32_t ZASTOJ_WIFI_MS = 5000;   // tyle bez postępu = laptop zniknął, zamknij połączenie
// Diagnostyka zerwań (podawana przy następnym połączeniu): ile razy laptop odłączył się od sieci
// płytki, kod przyczyny z WiFi przy ostatnim razie (np. 8 = laptop sam wyszedł, 200 = brak sygnału)
// i ile razy płytka zamknęła połączenie z powodu zastoju.
static volatile uint32_t odlaczenWifi = 0;
static volatile uint16_t powodOdlaczenia = 0;
static uint32_t zastojowWifi = 0;
static uint32_t restartSieciOd = 0;   // 0 = nie trzeba; inaczej kiedy laptop się odłączył
static bool restartMimoKlientow = false;   // po zastoju: restart nawet gdy laptop „wisi” w sieci

static bool podsluchWifi() { return otaWl && !otaTrwa && klientPodsluchu.connected(); }
static const char *stanWersji();
static const char *przyczynaStartu();

static void dopiszWifi(const char *linia, size_t n) {
  if (ileWifi + n > sizeof buforWifi) {
    pominieteWifi++;
    return;
  }
  memcpy(buforWifi + ileWifi, linia, n);
  ileWifi += n;
}

static void ramkaWifi(const twai_message_t &m) {
  if (!podsluchWifi() || m.rtr) return;
  char linia[48];
  int n = snprintf(linia, sizeof linia, m.extd ? "%lu %08lX " : "%lu %03lX ", (unsigned long)millis(),
                   (unsigned long)m.identifier);
  uint8_t dlc = m.data_length_code > 8 ? 8 : m.data_length_code;
  for (int i = 0; i < dlc; i++) n += snprintf(linia + n, sizeof linia - n, "%02X", m.data[i]);
  if (dlc == 0) linia[n++] = '-';
  linia[n++] = '\n';
  ramekWifi++;
  dopiszWifi(linia, n);
}

static void pilnujPodsluchuWifi() {
  static uint32_t znaneOdlaczenia = 0;
  if (odlaczenWifi != znaneOdlaczenia) {   // zdarzenie WiFi tylko liczy, wypisujemy tutaj
    znaneOdlaczenia = odlaczenWifi;
    Serial.printf("DIAG WIFI LAPTOP ODLACZONY powod=%u (razem %lu)\n", (unsigned)powodOdlaczenia,
                  (unsigned long)znaneOdlaczenia);
    restartSieciOd = millis();
  }
  if (serwerPodsluchu.hasClient()) {
    WiFiClient nowy = serwerPodsluchu.accept();
    if (klientPodsluchu.connected()) {
      nowy.stop();   // jeden laptop naraz
    } else {
      klientPodsluchu = nowy;
      klientPodsluchu.setNoDelay(true);
      ileWifi = ramekWifi = pominieteWifi = 0;
      raportWifi = postepWifi = millis();
      Serial.println("DIAG PODSLUCH WIFI POLACZONY");
      char linia[160];   // pierwsza linia: która wersja programu działa (sprawdzenie po wgraniu)
      int n = snprintf(linia, sizeof linia,
                       "# WERSJA %s %s %s %s START %s PO %lu s ODLACZEN %lu POWOD %u ZASTOJOW %lu\n",
                       __DATE__, __TIME__, esp_ota_get_running_partition()->label, stanWersji(),
                       przyczynaStartu(), (unsigned long)(millis() / 1000), (unsigned long)odlaczenWifi,
                       (unsigned)powodOdlaczenia, (unsigned long)zastojowWifi);
      dopiszWifi(linia, n);
    }
  }
  if (!podsluchWifi()) return;
  otaOd = millis();   // laptop słucha: nie wyłączaj sieci
  if (millis() - postepWifi > ZASTOJ_WIFI_MS) {
    // Laptop nic nie odbiera (np. wypadł z sieci): zamknij, żeby mógł połączyć się od nowa.
    zastojowWifi++;
    Serial.printf("DIAG PODSLUCH WIFI ZASTOJ, zamykam (zostalo %u B)\n", (unsigned)ileWifi);
    klientPodsluchu.stop();
    ileWifi = 0;
    restartSieciOd = millis();   // laptop mógł wypaść bez pożegnania: odśwież sieć
    restartMimoKlientow = true;
    return;
  }
  if (millis() - raportWifi >= 1000) {
    raportWifi = millis();
    char linia[80];
    int n = snprintf(linia, sizeof linia, "# %lu ramek=%lu pominiete=%lu bt=%s\n", (unsigned long)millis(),
                     (unsigned long)ramekWifi, (unsigned long)pominieteWifi, btPolaczony ? "ON" : "OFF");
    ramekWifi = pominieteWifi = 0;
    dopiszWifi(linia, n);
  }
  if (ileWifi && (ileWifi > 2048 || millis() - ostatnioWifi >= 50)) {
    // Bez czekania: wyślij tyle, ile się zmieści, resztę zostaw na następny raz. Zwykłe write() potrafi
    // czekać na laptopa kilkanaście sekund, a wtedy stoi cała pętla (przyciski!). W aucie przy pracującym
    // silniku podsłuch stawał po ok. 1 s (13.12.2026).
    ostatnioWifi = millis();
    int wyslane = send(klientPodsluchu.fd(), buforWifi, ileWifi, MSG_DONTWAIT);
    if (wyslane > 0) {
      memmove(buforWifi, buforWifi + wyslane, ileWifi - wyslane);
      ileWifi -= wyslane;
      postepWifi = millis();
    } else if (wyslane < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
      Serial.printf("DIAG PODSLUCH WIFI BLAD %d, zamykam\n", errno);
      klientPodsluchu.stop();
      ileWifi = 0;
    }
  } else if (!ileWifi) {
    postepWifi = millis();   // nic do wysłania to nie zastój
  }
}

static void wlaczOta() {
  if (otaWl) return;
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(NAZWA_WIFI, HASLO_OTA)) {
    Serial.println("DIAG OTA WIFI BLAD");
    WiFi.mode(WIFI_OFF);
    return;
  }
  // Nadawanie trochę słabsze niż pełne (19,5 dBm): mniejsze skoki prądu, a zasięg wystarcza na kabinę.
  // 8,5 dBm (13.12.2026) okazało się za słabe zza deski przy pracującym silniku; restartu ze spadku
  // napięcia nie było (przyczyna startu w linii # WERSJA).
  WiFi.setTxPower(WIFI_POWER_15dBm);
  ArduinoOTA.setHostname("leon");
  ArduinoOTA.setPassword(HASLO_OTA);
  // Na czas wgrywania Bluetooth wyłączony: radio ESP32 dzieli się między WiFi i BLE, a przy zapisie do
  // pamięci łącze z laptopem potrafiło się zerwać (test na biurku 13.12.2026, 7%, broken pipe).
  // Po wgraniu płytka i tak się restartuje; po błędzie też restart, żeby Bluetooth wrócił.
  ArduinoOTA.setTimeout(3000);
  ArduinoOTA.onStart([]() {
    otaTrwa = true;
    Serial.println("OTA START");
    if (!kierownica) BLE.end();
  });
  ArduinoOTA.onEnd([]() { Serial.println("OTA KONIEC"); });
  ArduinoOTA.onError([](ota_error_t e) {
    otaTrwa = false;
    Serial.printf("OTA BLAD %u\n", (unsigned)e);
    if (!kierownica) {
      Serial.flush();
      ESP.restart();
    }
  });
  static bool zdarzenia = false;
  if (!zdarzenia) {
    zdarzenia = true;
    WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
      odlaczenWifi++;
      powodOdlaczenia = info.wifi_ap_stadisconnected.reason;
    }, ARDUINO_EVENT_WIFI_AP_STADISCONNECTED);
  }
  ArduinoOTA.begin();
  serwerPodsluchu.begin();
  otaWl = true;
  otaOd = millis();
  Serial.printf("OTA ON %s %s\n", NAZWA_WIFI, WiFi.softAPIP().toString().c_str());
}

static void wylaczOta() {
  if (!otaWl) return;
  klientPodsluchu.stop();
  serwerPodsluchu.end();
  ArduinoOTA.end();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  otaWl = false;
  otaTrwa = false;
  Serial.println("OTA OFF");
}

static void pilnujOta() {
  if (przyciskOtaOd && millis() - przyciskOtaOd > OTA_TRZYMAJ_MS) {
    przyciskOtaOd = 0;
    wlaczOta();
  }
  if (!otaWl) return;
  ArduinoOTA.handle();
  pilnujPodsluchuWifi();
  // Po zerwaniu (np. laptop wypadł z zasięgu) sieć płytki potrafi już nie wpuścić tego samego laptopa,
  // aż do jej restartu (test na biurku 13.12.2026: Mac dostawał tmpErr, po OTA OFF/ON od razu wszedł).
  // Więc gdy nikt nie został w sieci, uruchom ją od nowa; skrypty na Macu same ponawiają łączenie.
  if (restartSieciOd && millis() - restartSieciOd > 1000) {
    restartSieciOd = 0;
    bool wymus = restartMimoKlientow;
    restartMimoKlientow = false;
    if (!otaTrwa && (wymus || WiFi.softAPgetStationNum() == 0)) {
      Serial.println("DIAG WIFI RESTART SIECI");
      wylaczOta();
      wlaczOta();
      return;
    }
  }
  if (!otaTrwa && millis() - otaOd > OTA_CZAS_MS) wylaczOta();
}

// ---------------------------------------------------------------- powrót do poprzedniej wersji
// Program wgrany przez WiFi startuje jako „do sprawdzenia”. Potwierdza się sam po 20 s pracy, jeśli
// w tym czasie przyszła choć jedna ramka CAN (w aucie przy zapłonie zawsze). Jeśli nowa wersja się
// zawiesi albo zrestartuje wcześniej, przy następnym starcie ESP32 wraca do poprzedniej wersji.
// Wgrana przez USB nie wymaga potwierdzenia.
extern "C" bool verifyRollbackLater() { return true; }

static uint32_t ramekCan = 0;
static bool wersjaPotwierdzona = false;
static const uint32_t POTWIERDZ_PO_MS = TEST_NA_BIURKU ? 120000 : 20000;   // na biurku czas na test powrotu

static const char *przyczynaStartu() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "ZASILANIE";
    case ESP_RST_SW: return "PROGRAM";
    case ESP_RST_PANIC: return "PANIC";
    case ESP_RST_INT_WDT: return "INT_WDT";
    case ESP_RST_TASK_WDT: return "TASK_WDT";
    case ESP_RST_WDT: return "WDT";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_EXT: return "PIN_EN";
    default: return "INNA";
  }
}

static const char *stanWersji() {
  esp_ota_img_states_t s;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &s) != ESP_OK) return "USB";
  return s == ESP_OTA_IMG_PENDING_VERIFY ? "DO_SPRAWDZENIA" : "OK";
}

static void potwierdzWersje() {
  if (wersjaPotwierdzona || millis() < POTWIERDZ_PO_MS) return;
  if (!kierownica && ramekCan == 0) return;   // AUTO: CAN musi działać
  wersjaPotwierdzona = true;
  esp_ota_img_states_t s;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &s) == ESP_OK && s == ESP_OTA_IMG_PENDING_VERIFY) {
    esp_ota_mark_app_valid_cancel_rollback();
    Serial.println("DIAG WERSJA POTWIERDZONA");
  }
}

// ---------------------------------------------------------------- USB

static void przedstawSie() {
  Serial.printf("ROLE %s\n", kierownica ? "KIEROWNICA" : "AUTO");
  Serial.printf("SPEED %d USTAWIONA\n", predkosc);
  if (kierownica) {
    Serial.printf("SZUM %s\n", szum ? "ON" : "OFF");
  } else {
    Serial.printf("BT %s\n", btPolaczony ? "ON" : "OFF");
    Serial.printf("SNIFF %s\n", podsluch ? "ON" : "OFF");
    Serial.printf("DIAG ACK %s\n", AUTO_POTWIERDZA_RAMKI ? "ON" : "OFF");
  }
  Serial.printf("OTA %s\n", otaWl ? "ON" : "OFF");
  Serial.printf("WERSJA %s %s %s %s START %s\n", __DATE__, __TIME__, esp_ota_get_running_partition()->label,
                stanWersji(), przyczynaStartu());
}

static void obsluzPolecenie(String linia) {
  linia.trim();
  if (linia.equalsIgnoreCase("WHO")) {
    przedstawSie();
    return;
  }
  if (linia.startsWith("SPEED ")) {
    String v = linia.substring(6);
    if (v == "AUTO") {
      szukajPredkosci();
    } else if (znanaPredkosc(v.toInt())) {
      uruchomCan(v.toInt());
      Serial.printf("SPEED %d USTAWIONA\n", predkosc);
    }
    if (podsluch) wlaczPodsluch(true);   // nowa prędkość = nowa lista ramek
    return;
  }
  if (!kierownica && linia.startsWith("SNIFF ")) {
    wlaczPodsluch(linia.endsWith("ON"));
    return;
  }
  if (kierownica && linia.startsWith("SZUM ")) {
    szum = linia.endsWith("ON");
    Serial.printf("SZUM %s\n", szum ? "ON" : "OFF");
    return;
  }
  if (linia.startsWith("OTA ")) {
    if (linia.endsWith("ON")) wlaczOta(); else wylaczOta();
    return;
  }
  // Diagnostyka (AUTO): wyślij klawisz do telefonu z pominięciem CAN, np. "TEST NASTEPNY".
  if (!kierownica && linia.startsWith("TEST ")) {
    String a = linia.substring(5);
    Akcja akcja = a == "NASTEPNY" ? NASTEPNY : a == "POPRZEDNI" ? POPRZEDNI : a == "PLAY_PAUZA" ? PLAY_PAUZA
                : a == "GLOSNIEJ" ? GLOSNIEJ : a == "CICHEJ" ? CICHEJ
                : a == "DO_PRZODU" ? DO_PRZODU : a == "DO_TYLU" ? DO_TYLU : a == "SIRI" ? SIRI : BRAK;
    if (akcja != BRAK && btPolaczony) wyslijDoTelefonu(akcja);
    Serial.printf("DIAG TEST %s %s\n", nazwaAkcji(akcja), btPolaczony ? "BT" : "NOBT");
    return;
  }
  if (!kierownica || !linia.startsWith("BTN ")) return;
  String nazwa = linia.substring(4);
  const Przycisk *p = poNazwie(nazwa);
  if (!p) {
    Serial.printf("TX %s NIEZNANY\n", nazwa.c_str());
    return;
  }
  esp_err_t r = nadaj(p->kod);
  delay(150);
  if (r == ESP_OK) r = nadaj(0x00);   // puszczenie przycisku
  Serial.printf("TX %s %s\n", p->nazwa, r == ESP_OK ? "OK" : esp_err_to_name(r));
}

static void czytajUsb() {
  static String bufor;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (bufor.length()) obsluzPolecenie(bufor);
      bufor = "";
    } else if (bufor.length() < 64) {
      bufor += c;
    }
  }
}

// ---------------------------------------------------------------- AUTO: odbiór z CAN

static void odbierzCan() {
  static uint8_t poprzedniKod = 0;
  static Akcja trzymana = BRAK;        // klawisz trzymany w telefonie (przyciski z trzymaj = true)
  static uint32_t trzymanaOd = 0;
  // Bezpiecznik: gdyby ramka puszczenia (00) zginęła, puść klawisz po 10 s.
  if (trzymana != BRAK && millis() - trzymanaOd > 10000) {
    ustawKlawisze(0);
    trzymana = BRAK;
    Serial.println("DIAG PUSZCZONY PO CZASIE");
  }
  twai_message_t m;
#if TEST_NA_BIURKU
  static uint32_t ostatniaTestowa = 0;
  if (millis() - ostatniaTestowa >= 10) {   // zmyślona ramka zamiast auta
    ostatniaTestowa = millis();
    twai_message_t t = {};
    t.identifier = 0x123;
    t.data_length_code = 2;
    t.data[0] = (uint8_t)(millis() / 1000);
    t.data[1] = (uint8_t)(millis() / 10);
    ramekCan++;
    ramkaWifi(t);
  }
#endif
  while (twai_receive(&m, 0) == ESP_OK) {
    ramekCan++;
    ramkaWifi(m);
    if (podsluch) zglosRamke(m);
    if (m.identifier != ID_PRZYCISKI || m.extd || m.rtr || m.data_length_code < 1) continue;
    uint8_t kod = m.data[0];
    bool zmiana = kod != poprzedniKod;   // reaguj na naciśnięcie i puszczenie, nie na powtórki
    poprzedniKod = kod;
    if (!zmiana) continue;
    przyciskOtaOd = kod == KOD_OTA ? millis() : 0;   // trzymane ⟳ przez 5 s = OTA (pilnujOta)

    if (trzymana != BRAK) {   // każda zmiana (zwykle 00 = puszczenie) puszcza trzymany klawisz
      if (btPolaczony) ustawKlawisze(0);
      Serial.printf("RX PUSZCZONY %s\n", nazwaAkcji(trzymana));
      trzymana = BRAK;
    }
    if (kod == 0) continue;

    const Przycisk *p = poKodzie(kod);
    Akcja a = p ? p->akcja : BRAK;
    if (a != BRAK && btPolaczony) {
      if (p->trzymaj) {
        ustawKlawisze(a);   // wciśnięty, puści go ramka 00
        trzymana = a;
        trzymanaOd = millis();
      } else {
        wyslijDoTelefonu(a);
      }
    }

    Serial.print("RX");
    for (int i = 0; i < m.data_length_code; i++) Serial.printf(" %02X", m.data[i]);
    Serial.printf(" %s %s %s\n", p ? p->nazwa : "?", nazwaAkcji(a), btPolaczony ? "BT" : "NOBT");
  }
}

// ---------------------------------------------------------------- start

void setup() {
  Serial.setTxBufferSize(8192);   // zapas na podsłuch (musi być przed begin)
  Serial.begin(115200);
  delay(200);
  // Pierwszy printf tutaj, w zwykłym zadaniu: inaczej sterownik WiFi, logując coś w trakcie zapisu
  // nowego programu (OTA), tworzył blokadę stdout w niedozwolonym momencie i płytka robiła abort()
  // przy ok. 1–11% wgrywania (test na biurku 13.12.2026). Komunikaty WiFi i tak są niepotrzebne.
  printf("\n");
  fflush(stdout);
  esp_log_level_set("wifi", ESP_LOG_NONE);
  uint8_t mac[6];
  esp_efuse_mac_get_default(mac);
  kierownica = !TEST_NA_BIURKU && memcmp(mac, MAC_KIEROWNICA, 6) == 0;

  startCan();
  if (!kierownica) startBluetooth();
  przedstawSie();
}

void loop() {
  czytajUsb();
  pilnujCan();
  pilnujOta();
  potwierdzWersje();
  if (kierownica) {
    nadajSzum();
  } else {
    odbierzCan();
    if (podsluch) raportPodsluchu();
    if (btZmiana) {
      btZmiana = false;
      Serial.printf("BT %s\n", btPolaczony ? "ON" : "OFF");
    }
  }
  delay(podsluch ? 1 : 5);
}
