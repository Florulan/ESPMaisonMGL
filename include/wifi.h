#ifndef WIFI_H
#define WIFI_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiMulti.h> // Nécessaire pour gérer plusieurs réseaux

void wifi_init();
void wifi_setup_networks();   // Remplace wifi_connect
void wifi_update();

#endif // WIFI_H
