#include <Arduino.h>
#include <WiFi.h>
#include "wifi.h"
#include "weather.h"
#include "led.h"
#include "periph_extern.h"
#include "pwm.h"
#include "dashboard.h"
#include "time.h"
#include "Wire.h"
#include "Adafruit_INA260.h"
#include "AutomateIA.h"

extern class_LED WS2812_RGB;
Adafruit_INA260 ina260_solar = Adafruit_INA260();
Adafruit_INA260 ina260_batt = Adafruit_INA260();
extern bool ina260_initialized;

AutomateIA ia(100); 
const int PIN_ACQ = 4;  


extern motor motor_volet;

extern int light_state;
extern int mode_room1;
extern int mode_room2;

extern bool light_auto_sun;


#define SERIAL_BAUDRATE         115200
#define WIFI_UPDATE_INTERVAL    1000
#define WEATHER_UPDATE_INTERVAL 60000
//#define LCD_UPDATE_INTERVAL     1000

unsigned long last_weather = 0;
unsigned long last_lcd = 0;
bool first_run = true;
extern bool auto_sun_mode;

extern String time_auto_open;
extern String time_auto_close;
extern int shutter_state;

unsigned long last_time_check = 0;
char last_minute_checked[10] = "";

void setup()
{
  Serial.begin(SERIAL_BAUDRATE);
  delay(1000);
  Serial.println("\n\n=== DEMARRAGE SYSTEME ===");

  // Initialiser le bus I2C AVANT les capteurs
  Serial.println("Init I2C (SDA=6, SCL=7)...");
  Wire.begin(7, 6); //SDA : 6 & SCL : 7
  delay(200); // Délai critique : laisser le bus I2C se stabiliser

  // 1. Matériels
  WS2812_RGB.init();
  //lcd_user.init();
  motor_volet.init();
  sensors_init();  // Maintenant que le bus est stabilisé
  pinMode(PIN_LED_LUMIERE, OUTPUT);
  pinMode(PIN_ACQ, INPUT_PULLUP);
  
  // Diagnostic I2C (optionnel, pour vérifier les adresses détectées)
  delay(500);
  i2c_scanner();
  
  // 2. WiFi
  wifi_init();
  wifi_setup_networks();

  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.nist.gov");

  // 3. Serveur Web
  webserver_init();

  // 4. Init Météo (Sans update bloquant)
  weather_init();

  // lcd.setCursor(0, 0);
  // lcd.print("====== Maison ======");
}

void loop()
{
  // Gestionnaires critiques
  wifi_update();
  webserver_handle(); 
  motor_volet.update();
  update_energy();
  led_update();

  // ========================== GESTION IA & BOUTON ==========================

  // 1. Bouton Physique d'Acquisition
  static bool lastAcq = HIGH;
  bool currentAcq = digitalRead(PIN_ACQ);

  if (currentAcq == LOW && lastAcq == HIGH) {
    ia.isCapturing = !ia.isCapturing;
    if (ia.isCapturing) {
        ia.isPlaying = false;
        Serial.println("START_JSON");
    } else {
        Serial.println("STOP_JSON");
    }
    delay(200);
  }
  lastAcq = currentAcq;

  // 2. Écoute des commandes Série
  if (Serial.available() > 0) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();
    if (msg.startsWith("SEQ")) {
        ia.parseSequence(msg);
    } else if (msg == "PLAYSTART") {
        ia.startPlayback();
    }
  }

  // 3. Mode Enregistrement
  if (ia.canRecord()) {
    ia.record("io0", shutter_state);
    ia.record("io1", light_state);
    ia.record("io2", (mode_room1 == 1) ? 1 : 0);
    ia.record("io3", (mode_room2 == 1) ? 1 : 0);
    ia.commit(); 
  }

  // 4. Mode Playback
  if (ia.isPlaying && ia.canStep()) {
    int iaShutter  = ia.getPlaybackState(0);
    int iaLight    = ia.getPlaybackState(1);
    int iaHeat1    = ia.getPlaybackState(2);
    int iaHeat2    = ia.getPlaybackState(3);

    // Log de l'état courant
    Serial.printf("STEP %d -> io0:%d io1:%d io2:%d io3:%d\n",
                  ia.indexPlayback, iaShutter, iaLight, iaHeat1, iaHeat2);

    // Pilotage Volet
    if (iaShutter != -1 && (ia.forceFirstStep || iaShutter != shutter_state)) {
        shutter_state = iaShutter;
        auto_sun_mode = false;
        if (shutter_state == 1) motor_volet.move_for_time(255, 5000);
        else motor_volet.move_for_time(-255, 5000);
    }

    // Pilotage Lumière
    if (iaLight != -1 && (ia.forceFirstStep || iaLight != light_state)) {
        light_state = iaLight;
        light_auto_sun = false;
        digitalWrite(PIN_LED_LUMIERE, light_state ? HIGH : LOW);
    }

    // Pilotage Chauffage 1
    if (iaHeat1 != -1 && (ia.forceFirstStep || iaHeat1 != (mode_room1 == 1 ? 1 : 0))) {
        mode_room1 = (iaHeat1 == 1) ? 1 : 0;
    }

    // Pilotage Chauffage 2
    if (iaHeat2 != -1 && (ia.forceFirstStep || iaHeat2 != (mode_room2 == 1 ? 1 : 0))) {
        mode_room2 = (iaHeat2 == 1) ? 1 : 0;
    }

    ia.forceFirstStep = false;
    ia.indexPlayback++;

    if (ia.getPlaybackState(0) == -1) {
        ia.isPlaying = false;
        Serial.println("Fin du playback");
    }
  }
  // =========================================================================

  if (auto_sun_mode && String(current_weather.sunrise) != "")
  {
    time_auto_open = String(current_weather.sunrise);
    time_auto_close = String(current_weather.sunset);
  }

  if (millis() - last_time_check > 5000)
  {
    last_time_check = millis();
    struct tm timeinfo;

    if (getLocalTime(&timeinfo))
    {
      char current_time[10];
      sprintf(current_time, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);

      if (strcmp(current_time, last_minute_checked) != 0)
      {
        strcpy(last_minute_checked, current_time);

        if (String(current_time) == time_auto_open)
        {
          motor_volet.move_for_time(255, 10000);
          shutter_state = 1;
        }
        else if (String(current_time) == time_auto_close)
        {
          motor_volet.move_for_time(-255, 10000);
          shutter_state = 0;
        }
      }
    }
  }

  // Météo (bloquée pendant le playback)
  if (!ia.isPlaying && (first_run || (millis() - last_weather > WEATHER_UPDATE_INTERVAL)))
  {
    if (WiFi.status() == WL_CONNECTED)
    {
      Serial.println("Loop: Update Meteo...");
      WS2812_RGB.set_color(LED_BLUE);
      weather_update();
      if (WiFi.status() != WL_CONNECTED)
        WS2812_RGB.off();
      last_weather = millis();
      first_run = false;
    }
  }
}
  /*
  
  // 2. LCD (Toutes les secondes)
  if (ina260_initialized) {
    float tension = ina260.readBusVoltage(); // En millivolts (mV)
    float courant = ina260.readCurrent();    // En milliampères (mA)
    float puissance = ina260.readPower();    // En milliwatts (mW)

    if (millis() - last_lcd > LCD_UPDATE_INTERVAL)
    {
      // Affichage propre dans la console
      Serial.print("Tension Batterie : "); 
      Serial.print(tension / 1000.0); // Conversion en Volts
      Serial.println(" V");

      Serial.print("Courant consomme : "); 
      Serial.print(courant / 1000.0); // Conversion en Ampères
      Serial.println(" A");

      Serial.print("Puissance totale : "); 
      Serial.print(puissance / 1000.0); // Conversion en Watts
      Serial.println(" W");

      Serial.println("---------------------------"); 
      
      last_lcd = millis();
    }
  } else {
    if (millis() - last_lcd > LCD_UPDATE_INTERVAL) {
      Serial.println("Capteur INA260 non initialisé - vérifiez les connexions.");
      last_lcd = millis();
    }
  }
    */


////-------------------------scan INA-------------------------

// #include <Arduino.h>
// #include <Wire.h>

// void setup() {
//   Serial.begin(115200);
//   delay(5000); // On attend 5s pour que tu ouvres le Moniteur Série
  
//   Serial.println("\n--- Juge de Paix I2C ---");
  
//   // On ouvre la ligne sur tes broches ESP32-C6
//   Wire.begin(6, 7); 
  
//   byte error, address;
//   int nDevices = 0;

//   for(address = 1; address < 127; address++ ) {
//     Wire.beginTransmission(address);
//     error = Wire.endTransmission();

//     if (error == 0) {
//       Serial.print("-> CAPTEUR TROUVÉ À L'ADRESSE : 0x");
//       if (address < 16) Serial.print("0");
//       Serial.println(address, HEX);
//       nDevices++;
//     }
//   }
  
//   if (nDevices == 0) {
//     Serial.println("Rien trouvé du tout. Le bus I2C est planté.");
//   } else {
//     Serial.print("Scan terminé. Total trouvé : ");
//     Serial.println(nDevices);
//   }
// }

// void loop() {}