#ifndef PWM_H
#define PWM_H

#include <Arduino.h>

#define MOTOR_ENABLE 18
#define MOTOR_IN_1   14
#define MOTOR_IN_2   9

class motor{
    private :
        int current_speed;
        uint8_t pin_in_1;
        uint8_t pin_in_2;
        uint8_t pin_en;

        // Variables pour le chronomètre
        unsigned long time_start_move;
        unsigned long duration_move;
        bool is_moving;

    public :
        motor(uint8_t en, uint8_t in1, uint8_t in2);
        void init();
        void set_speed(int speed);
        void stop();
        
        // Nouvelles fonctions temporelles
        void move_for_time(int speed, unsigned long duration_ms);
        void update(); 
        void auto_check_sun(const char* heure_actuelle, const char* heure_lever, const char* heure_coucher);
};

extern motor motor_volet;

#endif