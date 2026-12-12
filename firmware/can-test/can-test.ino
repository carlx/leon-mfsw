// Test magistrali CAN na biurku: dwa zestawy ESP32 + SN65HVD230.
// Ten sam program na obu płytkach; rolę wybiera MAC płytki:
//  - "kierownica" (płytka 1): co sekundę nadaje ramkę 0x5C1 jak przycisk kierownicy.
//    Tryb bez potwierdzeń (NO_ACK), bo druga płytka tylko słucha.
//  - "auto" (płytka 2): tylko słucha (LISTEN_ONLY, jak potem w Leonie) i wypisuje ramki.
// Prędkość 100 kbit/s (magistrala infotainment w PQ35). GPIO 5 -> CTX, GPIO 4 <- CRX.

#include <Arduino.h>
#include "driver/twai.h"
#include "esp_mac.h"

static const gpio_num_t PIN_TX = GPIO_NUM_5;
static const gpio_num_t PIN_RX = GPIO_NUM_4;
static const uint8_t MAC_KIEROWNICA[6] = {0xb4, 0xa6, 0x4a, 0x73, 0x01, 0x34};
static const uint32_t ID_PRZYCISKI = 0x5C1;

static bool kierownica = false;
static uint32_t licznik = 0;

static void wypiszStatus() {
  twai_status_info_t s;
  if (twai_get_status_info(&s) != ESP_OK) return;
  const char *stan = s.state == TWAI_STATE_RUNNING ? "dziala"
                   : s.state == TWAI_STATE_BUS_OFF ? "BUS-OFF"
                   : s.state == TWAI_STATE_RECOVERING ? "odzyskiwanie" : "zatrzymany";
  Serial.printf("  [status] stan=%s bledy_tx=%lu bledy_rx=%lu bledy_magistrali=%lu nieudane_tx=%lu\n",
                stan, (unsigned long)s.tx_error_counter, (unsigned long)s.rx_error_counter,
                (unsigned long)s.bus_error_count, (unsigned long)s.tx_failed_count);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  uint8_t mac[6];
  esp_efuse_mac_get_default(mac);
  kierownica = memcmp(mac, MAC_KIEROWNICA, 6) == 0;

  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(
      PIN_TX, PIN_RX, kierownica ? TWAI_MODE_NO_ACK : TWAI_MODE_LISTEN_ONLY);
  twai_timing_config_t t = TWAI_TIMING_CONFIG_100KBITS();
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();

  Serial.printf("\n=== test CAN: rola=%s MAC=%02x:%02x:%02x:%02x:%02x:%02x 100 kbit/s ===\n",
                kierownica ? "KIEROWNICA (nadaje)" : "AUTO (tylko slucha)",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

  // Diagnostyka okablowania przed startem CAN: przy wolnej magistrali moduł podaje na CRX
  // stan wysoki. Odczyt z podciąganiem w górę i w dół odróżnia pin podłączony od wiszącego.
  pinMode(PIN_TX, OUTPUT);
  digitalWrite(PIN_TX, HIGH);   // stan "recesywny": nic nie nadajemy
  delay(5);
  pinMode(PIN_RX, INPUT_PULLUP);   delay(5); int zPodciaganiem = digitalRead(PIN_RX);
  pinMode(PIN_RX, INPUT_PULLDOWN); delay(5); int zesciaganiem = digitalRead(PIN_RX);
  pinMode(PIN_RX, INPUT);
  const char *ocena = (zPodciaganiem && zesciaganiem)    ? "OK: modul podaje stan wysoki (wolna magistrala)"
                    : (!zPodciaganiem && !zesciaganiem)  ? "ZLE: CRX stale nisko (modul bez zasilania, zamienione CTX/CRX albo zwarta magistrala)"
                    : "ZLE: GPIO4 do niczego nie podlaczony (luzny przewod CRX albo zly pin)";
  Serial.printf("diagnostyka GPIO4(CRX): pullup=%d pulldown=%d -> %s\n", zPodciaganiem, zesciaganiem, ocena);

  if (twai_driver_install(&g, &t, &f) != ESP_OK || twai_start() != ESP_OK) {
    Serial.println("BLAD: nie udalo sie uruchomic kontrolera CAN");
    while (true) delay(1000);
  }
  Serial.println("kontroler CAN uruchomiony");
}

void loop() {
  if (kierownica) {
    twai_message_t m = {};
    m.identifier = ID_PRZYCISKI;
    m.data_length_code = 2;
    m.data[0] = (uint8_t)(licznik % 8);   // "kod przycisku" testowy
    m.data[1] = (uint8_t)licznik;
    esp_err_t r = twai_transmit(&m, pdMS_TO_TICKS(100));
    Serial.printf("nadano #%lu id=0x%03lX dane=%02X %02X -> %s\n", (unsigned long)licznik,
                  (unsigned long)m.identifier, m.data[0], m.data[1],
                  r == ESP_OK ? "OK" : esp_err_to_name(r));
    if (licznik % 5 == 0) wypiszStatus();
    licznik++;
    delay(1000);
    return;
  }

  twai_message_t m;
  if (twai_receive(&m, pdMS_TO_TICKS(3000)) == ESP_OK) {
    licznik++;
    Serial.printf("odebrano #%lu id=0x%03lX dlc=%d dane=", (unsigned long)licznik,
                  (unsigned long)m.identifier, m.data_length_code);
    for (int i = 0; i < m.data_length_code; i++) Serial.printf("%02X ", m.data[i]);
    Serial.println();
  } else {
    Serial.println("brak ramek od 3 s");
    wypiszStatus();
  }
}
