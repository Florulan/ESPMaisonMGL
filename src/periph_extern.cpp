#include <Arduino.h>
#include "periph_extern.h"
#include <Wire.h>
#include <WiFi.h>
#include "Adafruit_INA260.h"
#include "AutomateIA.h"
extern AutomateIA ia;


extern Adafruit_INA260 ina260_solar;
extern Adafruit_INA260 ina260_batt;
bool ina_solar_ok = false;
bool ina_batt_ok = false;

// --- Variables pour le Dashboard ---
int batt_level = 75;
float solar_power = 0.0;      // Puissance solaire en Watts
bool ina_solar_error = false; // Erreur spécifique au panneau solaire
bool ina_batt_error = false;  // Erreur spécifique à la batterie
bool ina_error = false;       // Erreur générale (au moins un capteur en erreur)

LiquidCrystal_I2C lcd(0x27, 20, 4);

display_LCD lcd_user; // Instance de la classe d'affichage

display_LCD::display_LCD() {}

void display_LCD::init() {
    lcd.init();      
    lcd.backlight(); 
    lcd.clear();     
}

void display_LCD::send_string(const char *str) { 
    lcd.print(str); 
}

void display_LCD::put_cur(int row, int col) { 
    lcd.setCursor(col, row); 
}

void display_LCD::clear() { 
    lcd.clear(); 
}

void display_LCD::clear_line(int row) { 
    lcd.setCursor(0, row); 
    lcd.print("                    "); // 20 espaces pour effacer
    lcd.setCursor(0, row); 
}

void display_LCD::display_IP(int row, int col) {
    static String lastIP = "";
    if (WiFi.status() == WL_CONNECTED) {
        String ip = WiFi.localIP().toString();
        if (ip != lastIP) {
            put_cur(row, col); 
            lcd.print("IP: " + ip);
            lastIP = ip;
        }
    } else if (lastIP != "") {
        clear_line(row); 
        put_cur(row, col);
        lcd.print("IP: ..."); 
        lastIP = "";
    }
}

void display_LCD::display_reseau(int row, int col) {
    static String lastSSID = "";
    String ssid = (WiFi.status() == WL_CONNECTED) ? WiFi.SSID() : "No Wifi";
    if (ssid != lastSSID) {
        clear_line(row); 
        put_cur(row, col);
        lcd.print("WiFi: " + ssid.substring(0, 14));
        lastSSID = ssid;
    }
}

void sensors_init() {
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db); 
    pinMode(ADC_PIN_TEMP_1, INPUT);
    pinMode(ADC_PIN_TEMP_2, INPUT);

    delay(100);
    
    // Initialisation explicite du bus I2C avec SDA=7 et SCL=6
    Wire.begin(7, 6);
    Serial.println("\nBus I2C initialisé (SDA=7, SCL=6) - Scan capteurs INA260...");

    // ON INVERSE LES ADRESSES ICI SELON TON CÂBLAGE PHYSIQUE
    ina_solar_ok = ina260_solar.begin(0x41, &Wire); // Solaire est physiquement en 0x41
    if (!ina_solar_ok) {
        Serial.println("❌ ERREUR : INA260 Panneau Solaire (0x41) NON DÉTECTÉ !");
    } else {
        Serial.println("✓ INA260 Panneau Solaire (0x41) détecté");
    }

    ina_batt_ok = ina260_batt.begin(0x40, &Wire); // Batterie est physiquement en 0x40
    if (!ina_batt_ok) {
        Serial.println("❌ ERREUR : INA260 Batterie (0x40) NON DÉTECTÉ !");
    } else {
        Serial.println("✓ INA260 Batterie (0x40) détecté");
    }
}

void update_energy() {
    static unsigned long last_read_time = 0;
    static unsigned long last_reconnect_time = 0;

    // Lecture toutes les 2 secondes
    if (millis() - last_read_time < 2000) return; 
    last_read_time = millis();

    // --- TENTATIVE DE RECONNEXION AUTO-RÉPARANTE ---
    if ((millis() - last_reconnect_time > 10000) && (!ina_solar_ok || !ina_batt_ok)) {
        if (!ina_solar_ok) ina_solar_ok = ina260_solar.begin(0x41, &Wire);
        if (!ina_batt_ok) ina_batt_ok = ina260_batt.begin(0x40, &Wire);
        last_reconnect_time = millis();
    }

    float v_solar = 0.0, c_solar = 0.0;
    float v_batt = 0.0, c_batt = 0.0;
    solar_power = 0.0; 

    // --- CONDITION DE SILENCE POUR L'IA ---
    // On n'affiche les messages que si l'IA ne joue pas (pour ne pas perturber le player.py)
    bool show_debug = !ia.isPlaying;

    if (show_debug) Serial.println("\n=== DEBUG ENERGIE ===");

    // --- CAPTEUR SOLAIRE (0x41) ---
    if (ina_solar_ok) {
        v_solar = abs(ina260_solar.readBusVoltage()); 
        c_solar = abs(ina260_solar.readCurrent()); 
        solar_power = v_solar * c_solar; 

        if (show_debug) {
            Serial.print("☀️ Panneau Solaire -> Tension: "); Serial.print(v_solar, 2); Serial.print(" V | ");
            Serial.print("Courant: "); Serial.print(c_solar, 3); Serial.print(" A | ");
            Serial.print("Puissance: "); Serial.print(solar_power, 3); Serial.println(" W");
        }
    } else if (show_debug) {
        Serial.println("☀️ Panneau Solaire -> Capteur DÉCONNECTÉ (Erreur I2C)");
    }

    // --- CAPTEUR BATTERIE (0x40) ---
    if (ina_batt_ok) {
        v_batt = ina260_batt.readBusVoltage() / 1000.0;  
        c_batt = ina260_batt.readCurrent() / 1000.0;

        // Calcul du pourcentage (4.1V = 100%, 3.3V = 0%)
        float pourcentage = ((v_batt - 3.3) / (4.1 - 3.3)) * 100.0;
        if (pourcentage > 100.0) pourcentage = 100.0;
        if (pourcentage < 0.0) pourcentage = 0.0;
        
        batt_level = (int)pourcentage; 

        if (show_debug) {
            Serial.print("🔋 Batterie         -> Tension: "); Serial.print(v_batt, 2); Serial.print(" V | ");
            Serial.print("Courant: "); Serial.print(c_batt, 3); Serial.print(" A | ");
            Serial.print("Niveau: "); Serial.print(batt_level); Serial.println(" %");
        }
    } else if (show_debug) {
        Serial.println("🔋 Batterie         -> Capteur DÉCONNECTÉ (Erreur I2C)");
    }
    
    if (show_debug) Serial.println("=====================");

    // --- MISE À JOUR DES ÉTATS D'ERREUR ---
    ina_solar_error = !ina_solar_ok;
    ina_batt_error = !ina_batt_ok;
    ina_error = (ina_solar_error || ina_batt_error);  
}

float get_temperature(float &t1, float &t2) {
    long mv1 = 0;
    long mv2 = 0;

    for(int i=0; i<10; i++) {
        mv1 += analogReadMilliVolts(ADC_PIN_TEMP_1);
        mv2 += analogReadMilliVolts(ADC_PIN_TEMP_2);
    }
    
    float voltage_mv1 = mv1 / 10.0;
    float voltage_mv2 = mv2 / 10.0;

    t1 = (voltage_mv1 - 500.0) / 10.0;
    t2 = (voltage_mv2 - 500.0) / 10.0;     

    return 0.0; 
}

// Fonction de diagnostic
void i2c_scanner() {
    Serial.println("\n========== I2C SCANNER ==========");
    byte error, address;
    int nDevices = 0;

    for (address = 1; address < 127; address++) {
        Wire.beginTransmission(address);
        error = Wire.endTransmission();

        if (error == 0) {
            Serial.print("Capteur détecté à l'adresse I2C : 0x");
            if (address < 16) Serial.print("0");
            Serial.println(address, HEX);
            nDevices++;
        }
    }
    if (nDevices == 0) Serial.println("Aucun périphérique I2C trouvé.");
    Serial.println("=================================\n");
}