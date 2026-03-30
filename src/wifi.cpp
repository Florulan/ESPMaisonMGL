#include <WiFi.h>
#include <WiFiMulti.h> // Standard ESP32
#include "wifi.h"
#include "led.h"

WiFiMulti wifiMulti;

void wifi_init() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(100);
  Serial.println("WiFi Init...");
}

void wifi_setup_networks() {
  // Ajoutez vos réseaux ici
  wifiMulti.addAP("Tanguy_FBX_pop", "rvxsmqkkw5q4w37mqv7m4r");
  wifiMulti.addAP("ASUS_ROG_ZEPHYR 7194", "6283}S7y");
  wifiMulti.addAP("LAPTOP-CARALP", "Ispe5131");
  
  Serial.println("Réseaux configurés.");
}

void wifi_update() {
  static bool was_connected = false;
  static unsigned long last_check = 0;

  // Vérif connexion toutes les secondes
  if (millis() - last_check > 1000) {
    if(wifiMulti.run() == WL_CONNECTED) {
        // La librairie gère la connexion
    }
    last_check = millis();
  }

  bool is_connected = (WiFi.status() == WL_CONNECTED);

  if (is_connected != was_connected) {
    if (is_connected) {
      Serial.print("✓ Connecté ! IP: ");
      Serial.println(WiFi.localIP());
    } else {
      Serial.println("✗ Recherche réseau...");
    }
    was_connected = is_connected;
  }
}