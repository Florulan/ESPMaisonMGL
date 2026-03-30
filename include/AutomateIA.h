#ifndef AUTOMATE_IA_H
#define AUTOMATE_IA_H

#include <Arduino.h>

class AutomateIA {
public:
    AutomateIA(int interval = 100);
    
    // Vérifie si c'est le moment d'enregistrer (tous les 100ms)
    bool canRecord(); 
    
    void record(String key, int value);
    void commit();
    void parseSequence(String msg);  // remplace parsePlayback
    void startPlayback();
    int getPlaybackState(int ioIndex);
    bool canStep();
    
    bool forceFirstStep = true;

    bool isCapturing = false;
    bool isPlaying = false;
    int indexPlayback = 0;

private:
    int _interval;
    unsigned long _lastMillis = 0;
    // On utilise un tableau fixe pour plus de stabilité sur ESP32
    String _sequences[10]; 
    int _seqCount = 0;
    bool _firstKey = true;
    unsigned long _lastPlaybackMillis = 0;
};

#endif