#ifndef WEATHER_H
#define WEATHER_H

#include <Arduino.h>

struct WeatherData {
    char city[50];
    float temperature;
    char description[50];
    int humidity;
    int pressure;
    char icon[128];       
    float visibility_km;
    char sunrise[10];
    char sunset[10];

    // Tableaux pour le graphique du dashboard
    float hourly_temps[24]; 
    char hourly_icons[24][128]; 
    
};

// On rend la variable accessible partout
extern WeatherData current_weather;
extern const char *WEATHER_API_KEY; 
extern char WEATHER_CITY[50];

void weather_init();
void weather_update();

#endif