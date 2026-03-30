import serial
import json
import time
import os

# --- CONFIGURATION ---
PORT = 'COM3' 
BAUD = 115200
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
FILE_PREDICTION = os.path.join(BASE_DIR, "prediction.json")

def play_ai():
    print("=== DEMARRAGE DU MODULE DE LECTURE IA ===")
    
    try:
        with open(FILE_PREDICTION, "r") as f:
            predictions = json.load(f)
        
        if not predictions:
            print("[ERREUR] Fichier vide.")
            return

        all_keys = predictions[0].keys()
        io_keys = sorted([k for k in all_keys if k.startswith("io")])
        
        if not io_keys:
            print("[ERREUR] Aucune clé commençant par 'io' trouvée dans le JSON.")
            return

        print(f"[*] IO détectées : {io_keys}")

        # Construction des séquences
        sequences = []
        for key in io_keys:
            seq = "".join([str(p.get(key, 0)) for p in predictions])
            sequences.append(seq)

        # Normalisation des longueurs (sécurité)
        max_len = max(len(s) for s in sequences)
        sequences = [s.ljust(max_len, s[-1] if s else '0') for s in sequences]

        print(f"[OK] {len(io_keys)} séquences préparées ({max_len} points).")
        
    except Exception as e:
        print(f"[ERREUR] Lecture fichier : {e}")
        return

    ser = None
    try:
        print(f"[*] Connexion au port {PORT}...")
        ser = serial.Serial(PORT, BAUD, timeout=2)
        print("[*] Initialisation (pause de 2s)...")
        time.sleep(2)
        ser.reset_input_buffer()

        # Envoi séquence par séquence (évite la limite des 256 bytes du buffer série)
        for i, seq in enumerate(sequences):
            line = f"SEQ{i}:{seq}\n"
            print(f"[>>>] Envoi SEQ{i} ({len(seq)} points)...")
            ser.write(line.encode('utf-8'))
            ser.flush()
            time.sleep(0.2)  # Laisse l'ESP32 traiter chaque séquence

        # Signal de démarrage du playback
        print("[>>>] Envoi PLAYSTART...")
        ser.write(b"PLAYSTART\n")
        ser.flush()

        print("[*] Attente du signal de l'ESP32...")
        while True:
            if ser.in_waiting > 0:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                if line:
                    print(f"ESP32 >> {line}")
                if "Fin du playback" in line:
                    print("\n[OK] SEQUENCE TERMINEE.")
                    break

    except Exception as e:
        print(f"[ERREUR] Port serie : {e}")
    finally:
        if ser and ser.is_open:
            ser.close()
            print("[*] Port serie ferme.")

if __name__ == "__main__":
    play_ai()