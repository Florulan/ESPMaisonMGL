#ifndef LED_H
#define LED_H

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define LED_PIN  8
#define NUM_LEDS 1
#define PIN_LED_LUMIERE 3

typedef enum {
    LED_OFF,
    LED_RED,
    LED_GREEN,
    LED_BLUE,
    LED_YELLOW,
    LED_CYAN,
    LED_MAGENTA,
    LED_WHITE
} COLOR;

void led_update();

class class_LED {
    private:
        Adafruit_NeoPixel* pixels;
        bool state; // true = allumé, false = éteint

    public:
        class_LED(); // Constructeur

        void init();
        void set_color(COLOR color);
        void blink(COLOR color, uint16_t delay_ms);
        void off();
        void toggle();
        bool get_state();
}; 

// Déclaration de l'objet global
extern class_LED WS2812_RGB;

#endif // LED_H