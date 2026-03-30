#ifndef SENSORS_H
#define SENSORS_H


#include <LiquidCrystal_I2C.h>
#include <Wire.h>

#define ADC_PIN_TEMP_1 0
#define ADC_PIN_TEMP_2 1      
#define VREF 1.1f
#define ADC_MAX 4095.0f 
//#define LED_PIN 3


class display_LCD {
    public:
        display_LCD();

        void init();
        void send_string(const char *str);
        void put_cur(int row, int col);
        void clear();
        void clear_line(int row);
        void display_IP(int row, int col);
        void display_reseau(int row, int col);
};

void sensors_init();
void update_energy();
float get_temperature(float &t1, float &t2);
void i2c_scanner();  // Fonction de diagnostic I2C

extern display_LCD lcd_user;
extern LiquidCrystal_I2C lcd;
extern bool ina260_initialized;

// Variables d'état des capteurs I2C
extern bool ina_solar_ok;
extern bool ina_batt_ok;
extern bool ina_solar_error;
extern bool ina_batt_error;
extern bool ina_error;


#endif