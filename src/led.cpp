#include "led.h"

extern int shutter_state;
extern String time_auto_open;
extern String time_auto_close;
extern bool auto_sun_mode;

extern int light_state;
extern String light_time_on;
extern String light_time_off;
extern bool light_auto_sun;

// Création de l'instance globale
class_LED WS2812_RGB;

// Constructeur
class_LED::class_LED() {
    state = false;
    // On instancie l'objet Adafruit dynamiquement
    pixels = new Adafruit_NeoPixel(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
}

void class_LED::init() {
    pixels->begin();           // Démarrage librairie
    pixels->setBrightness(30); // Luminosité (0-255)
    off();                     // On commence éteint
}

void class_LED::set_color(COLOR color) {
    uint32_t c = pixels->Color(0, 0, 0); // Noir par défaut

    switch(color) {
        case LED_RED:    c = pixels->Color(255, 0, 0); break;
        case LED_GREEN:  c = pixels->Color(0, 255, 0); break;
        case LED_BLUE:   c = pixels->Color(0, 0, 255); break;
        case LED_YELLOW: c = pixels->Color(255, 255, 0); break;
        case LED_CYAN:   c = pixels->Color(0, 255, 255); break;
        case LED_MAGENTA:c = pixels->Color(255, 0, 255); break;
        case LED_WHITE:  c = pixels->Color(255, 255, 255); break;
        default:         c = pixels->Color(0, 0, 0); break;
    }

    pixels->setPixelColor(0, c);
    pixels->show();

    // Mise à jour de l'état
    state = (color != LED_OFF);
}

void class_LED::off() {
    set_color(LED_OFF);
}

void class_LED::toggle() {
    if(state) {
        off();
    } else {
        set_color(LED_WHITE);
    }
}

void class_LED::blink(COLOR color, uint16_t delay_ms) {
    static unsigned long last_times = 0;
    static bool toggle = false;
    if((millis() - last_times) >= delay_ms){
        last_times = millis();
        toggle = !toggle;
        if(toggle) {    
            set_color(color);
        } else {
            off();
        }
    }
}

bool class_LED::get_state() {
    return state;
}

void led_update(){
    struct tm timeinfo;
    // On récupère l'heure de l'ESP32
    if (!getLocalTime(&timeinfo)) {
        return; // Si l'heure n'est pas encore synchronisée avec le Wi-Fi, on attend
    }

    // On transforme l'heure au format "HH:MM"
    char timeStringBuff[6]; 
    strftime(timeStringBuff, sizeof(timeStringBuff), "%H:%M", &timeinfo);
    String current_time = String(timeStringBuff);

    // Sécurité : on s'assure de ne lancer l'ordre qu'une seule fois par minute
    static String last_triggered_time = "";
    if (current_time == last_triggered_time) {
        return;
    }
    
    // ---> LA CORRECTION EST ICI : Plus de "if (light_auto_sun)" ! 
    // L'horloge est absolue et s'exécute toujours à la bonne heure.
    
    // Si c'est l'heure d'allumer ET que la lumière est éteinte
    if (current_time == light_time_on && light_state == 0) {
        light_state = 1;
        digitalWrite(PIN_LED_LUMIERE, HIGH); // Allume la LED
        last_triggered_time = current_time;
    }
    // Si c'est l'heure d'éteindre ET que la lumière est allumée
    else if (current_time == light_time_off && light_state == 1) {
        light_state = 0;
        digitalWrite(PIN_LED_LUMIERE, LOW); // Éteint la LED
        last_triggered_time = current_time;
    }
}