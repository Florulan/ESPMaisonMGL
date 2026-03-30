#include "pwm.h"
#include <string.h>

motor motor_volet(MOTOR_ENABLE, MOTOR_IN_1, MOTOR_IN_2);

motor::motor(uint8_t en, uint8_t in1, uint8_t in2){
  pin_en = en;
  pin_in_1 = in1; 
  pin_in_2 = in2;
  current_speed = 0;
  is_moving = false;
}

void motor::init() {
    pinMode(pin_en, OUTPUT);
    pinMode(pin_in_1, OUTPUT);
    pinMode(pin_in_2, OUTPUT);
    stop();
}

void motor::set_speed(int speed){
    current_speed = speed;
    int abs_speed = abs(speed);
    if(abs_speed > 255) abs_speed = 255;

    if(speed > 0){
        digitalWrite(pin_in_1,HIGH);
        digitalWrite(pin_in_2,LOW);  
    }
    else if (speed < 0){
        digitalWrite(pin_in_1,LOW);
        digitalWrite(pin_in_2,HIGH);
    }
    else {
        stop();
        return;
    }
    analogWrite(pin_en,abs_speed);
}

// Fonction qui lance le chrono
void motor::move_for_time(int speed, unsigned long duration_ms) {
    time_start_move = millis();
    duration_move = duration_ms;
    is_moving = true;
    set_speed(speed);
}

void motor::stop(){
    current_speed = 0;
    is_moving = false;
    digitalWrite(pin_in_1,LOW);
    digitalWrite(pin_in_2,LOW);
    analogWrite(pin_en, 0);
}

void motor::update() {
    if (is_moving) {
        if (millis() - time_start_move >= duration_move) {
            stop(); 
        }
    }
}

void motor::auto_check_sun(const char* heure_actuelle, const char* heure_lever, const char* heure_coucher) {
    if (strlen(heure_actuelle) < 4 || strlen(heure_lever) < 4 || strlen(heure_coucher) < 4) return;

    if (strcmp(heure_actuelle, heure_lever) == 0) {
        move_for_time(255, 10000); 
    }
    else if (strcmp(heure_actuelle, heure_coucher) == 0) {
        move_for_time(-255, 10000);
    }
}