/*
================================================================================
   ESP32 - Dedicated Beacon Spammer
   Floods the area with 100 fake Wi-Fi networks at maximum power.
   Created by Jules.
================================================================================
*/

#include <WiFi.h>
#include "esp_wifi.h"
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>

// ================================================================================
// CONFIGURAZIONE HARDWARE
// ================================================================================
#define TFT_CS     15
#define TFT_DC     2
#define TFT_RST    4
Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);

// ================================================================================
// CONFIGURAZIONE BEACON SPAMMER
// ================================================================================
#define NUM_NETWORKS 100
#define SSID_LEN 16

char network_ssids[NUM_NETWORKS][SSID_LEN + 1];
uint8_t network_macs[NUM_NETWORKS][6];

uint8_t beacon_packet[] = {
    0x80, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, // Source MAC
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, // BSSID
    0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x64, 0x00, 0x31, 0x04, 0x00, 0x00, // SSID Length placeholder
    // SSID will be appended here
    0x01, 0x08, 0x82, 0x84, 0x8b, 0x96, 0x24, 0x30, 0x48, 0x6c,
    0x03, 0x01, 0x01 // Channel
};

// ================================================================================
// FUNZIONI HELPER
// ================================================================================
void generate_random_mac(uint8_t *mac) {
    for(int i = 0; i < 6; i++) mac[i] = random(256);
}

void generate_random_ssid(char *ssid, int len) {
    const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    for (int i = 0; i < len; i++) ssid[i] = charset[random(sizeof(charset) - 1)];
    ssid[len] = '\0';
}

void generate_network_list() {
    for (int i = 0; i < NUM_NETWORKS; i++) {
        generate_random_ssid(network_ssids[i], SSID_LEN);
        generate_random_mac(network_macs[i]);
    }
}

// ================================================================================
// SETUP
// ================================================================================
void setup() {
    Serial.begin(115200);

    // Inizializza il display e mostra il messaggio
    tft.init(170, 320);
    tft.setRotation(3);
    tft.fillScreen(ST77XX_BLACK);
    tft.setTextSize(3);
    tft.setTextColor(0x780F); // Viola
    tft.setCursor(20, 80);
    tft.println("Beacon Spammer");
    tft.setCursor(20, 120);
    tft.println("   ATTIVO");

    // Inizializza il Wi-Fi
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);
    esp_wifi_set_storage(WIFI_STORAGE_RAM);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();

    // Imposta massima potenza e canale
    esp_wifi_set_max_tx_power(84); // Max power (~+20 dBm)
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

    // Genera la lista di reti da spammare
    generate_network_list();

    Serial.println("Beacon Spammer Dedicato Avviato.");
}

// ================================================================================
// LOOP PRINCIPALE
// ================================================================================
void loop() {
    // Itera sulla lista di reti e invia un beacon per ciascuna
    for (int i = 0; i < NUM_NETWORKS; i++) {
        uint8_t packet[128];
        memcpy(packet, beacon_packet, sizeof(beacon_packet));

        // Imposta il MAC address e l'SSID dalla nostra lista
        memcpy(&packet[10], network_macs[i], 6);
        memcpy(&packet[16], network_macs[i], 6);
        int ssid_len = strlen(network_ssids[i]);
        packet[37] = ssid_len;
        memcpy(&packet[38], network_ssids[i], ssid_len);

        // Calcola la dimensione totale del pacchetto
        int packet_size = sizeof(beacon_packet) + ssid_len;

        // Invia il pacchetto
        esp_wifi_80211_tx(WIFI_IF_STA, packet, packet_size, false);
        delay(1); // Ritardo minimo per massima aggressività
    }
}
