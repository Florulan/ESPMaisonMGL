import json
import numpy as np
import os
from sklearn.neural_network import MLPClassifier

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
INPUT_FILE = os.path.join(BASE_DIR, "acquisition.json")
OUTPUT_FILE = os.path.join(BASE_DIR, "prediction.json")
WINDOW_SIZE = 5  # L'IA regarde les 0.5 dernières secondes

def encode_time(ms, cycle_ms=10000):
    """ Encodage Sin/Cos pour que l'IA comprenne la circularité du temps """
    angle = 2 * np.pi * (ms % cycle_ms) / cycle_ms
    return [np.sin(angle), np.cos(angle)]

def main():
    if not os.path.exists(INPUT_FILE):
        print(f"[!] Erreur : {INPUT_FILE} introuvable.")
        return

    with open(INPUT_FILE, "r") as f:
        data = json.load(f)

    io_keys = sorted([k for k in data[0].keys() if k.startswith("io")])
    
    # 1. Préparation des données (Features)
    X, Y = [], []
    for i in range(len(data) - WINDOW_SIZE):
        # On crée un vecteur plat avec le temps + les états passés
        features = []
        for j in range(WINDOW_SIZE):
            features += encode_time(data[i+j]["time"])
            features += [data[i+j][k] for k in io_keys]
        X.append(features)
        Y.append([data[i+WINDOW_SIZE][k] for k in io_keys])

    # 2. Entraînement du Réseau de Neurones (MLP)
    # C'est l'équivalent d'un cerveau compact
    clf = MLPClassifier(hidden_layer_sizes=(32, 16), max_iter=500, activation='relu')
    
    print("[*] Entraînement de l'IA en cours...")
    clf.fit(X, Y)

    # 3. Génération de la séquence
    predictions = []
    for i in range(len(data)):
        # Pour la démo, on utilise les mêmes timestamps
        # Mais on pourrait générer pour n'importe quel moment futur
        if i < WINDOW_SIZE:
            # On recopie le début
            entry = {k: data[i][k] for k in io_keys}
        else:
            # On prépare les features pour prédire
            feat = []
            for j in range(i - WINDOW_SIZE, i):
                feat += encode_time(data[j]["time"])
                feat += [data[j][k] for k in io_keys]
            
            pred = clf.predict([feat])[0]
            entry = {io_keys[idx]: int(pred[idx]) for idx in range(len(io_keys))}
        
        entry["time"] = data[i]["time"]
        predictions.append(entry)

    with open(OUTPUT_FILE, "w") as f:
        json.dump(predictions, f, indent=2)
    
    print(f"[OK] Fichier {OUTPUT_FILE} généré avec succès !")

if __name__ == "__main__":
    main()