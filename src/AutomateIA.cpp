#include "AutomateIA.h"

AutomateIA::AutomateIA(int interval) : _interval(interval) {}

bool AutomateIA::canRecord() {
    if (!isCapturing) return false;
    return (millis() - _lastMillis >= _interval);
}

void AutomateIA::record(String key, int value) {
    if (_firstKey) {
        Serial.print("{ \"time\": "); Serial.print(millis());
        _firstKey = false;
    }
    Serial.print(", \""); Serial.print(key); Serial.print("\": "); Serial.print(value);
}

void AutomateIA::commit() {
    Serial.println(" }");
    _firstKey = true;
    _lastMillis = millis();
}

void AutomateIA::parseSequence(String msg) {
    // Format: "SEQ0:01010101..."
    int colonIdx = msg.indexOf(':');
    int idx = msg.substring(3, colonIdx).toInt(); // extrait le numéro
    if (idx < 10) {
        _sequences[idx] = msg.substring(colonIdx + 1);
        _seqCount = max(_seqCount, idx + 1);
        Serial.print("DEBUG: Sequence "); Serial.print(idx);
        Serial.print(" chargee (Taille: "); Serial.print(_sequences[idx].length()); Serial.println(")");
    }
}

void AutomateIA::startPlayback() {
    indexPlayback = 0;
    isPlaying = true;
    isCapturing = false;
    _lastPlaybackMillis = millis();
    Serial.println("Debut du playback");
}

int AutomateIA::getPlaybackState(int ioIndex) {
    if (ioIndex < _seqCount && indexPlayback < _sequences[ioIndex].length()) {
        return (_sequences[ioIndex][indexPlayback] == '1') ? 1 : 0;
    }
    return -1;
}

bool AutomateIA::canStep() {
    if (!isPlaying) return false;
    if (millis() - _lastPlaybackMillis >= _interval) {
        _lastPlaybackMillis = millis();
        return true;
    }
    return false;
}