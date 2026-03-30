from time import time

import serial
import json
import os

PORT = 'COM3' 
BAUD = 115200
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
FILENAME = os.path.join(BASE_DIR, "acquisition.json")

def collect_data():
    try:
        ser = serial.Serial(PORT, BAUD, timeout=1)
        print(f"Connecté sur {PORT}. Appuie sur le bouton d'acquisition...")

        recording = False
        captured_data = []

       
        
        while True:
            if ser.in_waiting > 0:
                # On décode et on nettoie agressivement la ligne
                raw_line = ser.readline().decode('utf-8', errors='ignore').strip()
                
                if not raw_line:
                    continue

                # Détection robuste des balises
                if "START_JSON" in raw_line:
                    print("\n!!! DÉBUT DE CAPTURE !!!")
                    recording = True
                    captured_data = []
                    continue
                
                if "STOP_JSON" in raw_line:
                    recording = False
                    with open(FILENAME, 'w') as f:
                        json.dump(captured_data, f, indent=2)
                    print(f"\nFichier '{FILENAME}' enregistré avec {len(captured_data)} points.")
                    ser.close()
                    break
                
                if recording:
                    try:
                        # On cherche le début et la fin du JSON dans la ligne
                        # au cas où il y aurait du texte avant ou après
                        start_idx = raw_line.find('{')
                        end_idx = raw_line.rfind('}') + 1
                        
                        if start_idx != -1 and end_idx != -1:
                            clean_json = raw_line[start_idx:end_idx]
                            data_point = json.loads(clean_json)
                            captured_data.append(data_point)
                            print(f"Points capturés : {len(captured_data)}", end="\r")
                    except json.JSONDecodeError:
                        # Si ce n'est pas du JSON, on l'affiche juste pour le debug
                        print(f"DEBUG hors capture -> {raw_line}")

    except Exception as e:
        print(f"Erreur : {e}")
    finally:
        if 'ser' in locals(): ser.close()

if __name__ == "__main__":
    collect_data()