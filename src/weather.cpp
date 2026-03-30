#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h> 
#include "weather.h"

// --- CONFIGURATION ---
const char *WEATHER_API_KEY = "14e769861c6f4af28634504a1d76d9ca"; 
char WEATHER_CITY[50] = "Toulouse";

WeatherData current_weather;

void weather_init() {
    // Nettoyage complet de la structure au démarrage
    memset(&current_weather, 0, sizeof(WeatherData));
    
    // Nettoyage spécifique des tableaux (au cas où)
    for(int i=0; i<24; i++) {
        current_weather.hourly_temps[i] = 0.0;
        strcpy(current_weather.hourly_icons[i], ""); 
    }
}

// Convertit timestamp Unix en heure HH:MM avec le fuseau horaire exact de l'API
void time_t_to_string(long epoch, long timezone_offset, char* buffer) {
    time_t rawtime = epoch + timezone_offset; 
    struct tm * ti;
    ti = gmtime(&rawtime); // gmtime calcule l'heure absolue sans conflit avec l'ESP32
    sprintf(buffer, "%02d:%02d", ti->tm_hour, ti->tm_min);
}

void weather_update() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("Météo: WiFi déconnecté.");
        return;
    }

    HTTPClient http;
    WiFiClient client; 

    // 1. MÉTÉO ACTUELLE
    String urlCurrent = "http://api.openweathermap.org/data/2.5/weather?q=" + String(WEATHER_CITY) + "&appid=" + String(WEATHER_API_KEY) + "&units=metric&lang=fr";
    
    Serial.println("Mise à jour météo...");
    http.begin(client, urlCurrent);
    int httpCode = http.GET();

    if (httpCode == 200) {
        String payload = http.getString();
        JsonDocument doc; 
        DeserializationError error = deserializeJson(doc, payload);

        if (!error) {
            current_weather.temperature = doc["main"]["temp"];
            current_weather.pressure = doc["main"]["pressure"]; 
            current_weather.humidity = doc["main"]["humidity"];
            current_weather.visibility_km = (float)doc["visibility"] / 1000.0;
            
            const char* desc = doc["weather"][0]["description"];
            strncpy(current_weather.description, desc, sizeof(current_weather.description) - 1);
            current_weather.description[sizeof(current_weather.description) - 1] = '\0';
            
            const char* icon = doc["weather"][0]["icon"];
            sprintf(current_weather.icon, "http://openweathermap.org/img/wn/%s@2x.png", icon);

            // ---> CORRECTION DU FUSEAU HORAIRE ICI <---
            long timezone_offset = doc["timezone"]; // Le décalage exact (ex: 3600 hiver, 7200 été)
            long rise = doc["sys"]["sunrise"];
            long set = doc["sys"]["sunset"];
            
            // On ajoute le fuseau horaire à notre fonction
            time_t_to_string(rise, timezone_offset, current_weather.sunrise);
            time_t_to_string(set, timezone_offset, current_weather.sunset);
            
            strcpy(current_weather.city, WEATHER_CITY);
            Serial.printf("Actuel -> Temp: %.1f C, Pres: %d hPa\n", current_weather.temperature, current_weather.pressure);
        } else {
            Serial.print("Erreur JSON Actuel: "); Serial.println(error.c_str());
        }
    } else {
        Serial.printf("Erreur HTTP Actuel: %d\n", httpCode);
    }
    http.end();

    // 2. PRÉVISIONS (Pour le graphique)
    String urlForecast = "http://api.openweathermap.org/data/2.5/forecast?q=" + String(WEATHER_CITY) + "&appid=" + String(WEATHER_API_KEY) + "&units=metric&lang=fr&cnt=8"; 

    http.begin(client, urlForecast);
    httpCode = http.GET();

    if (httpCode == 200) {
        String payload = http.getString();
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, payload);

        if (!error) {
            JsonArray list = doc["list"];
            
            // ---> CORRECTION DU FUSEAU HORAIRE DES PRÉVISIONS <---
            long timezone_offset = doc["city"]["timezone"];
            
            for(int i=0; i<8; i++) { 
                float t = list[i]["main"]["temp"];
                const char* ic = list[i]["weather"][0]["icon"];
                long dt = list[i]["dt"];
                
                time_t rawtime = dt + timezone_offset; 
                struct tm * ti = gmtime(&rawtime);
                int hour = ti->tm_hour;

                // Remplissage intelligent sur 3h
                for(int k=0; k<3; k++) {
                    int targetHour = (hour + k) % 24;
                    current_weather.hourly_temps[targetHour] = t;
                    sprintf(current_weather.hourly_icons[targetHour], "http://openweathermap.org/img/wn/%s.png", ic);
                }
            }
            Serial.println("Prévisions à jour.");
        }
    }
    http.end();
}