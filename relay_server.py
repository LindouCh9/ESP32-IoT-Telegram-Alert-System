import time
import threading
import winsound
import subprocess
from datetime import datetime
from urllib.parse import urlparse, parse_qs
from http.server import BaseHTTPRequestHandler, HTTPServer
import requests

# ================= CONFIGURATION A RENSEIGNER =================
BOT_TOKEN = "VOTRE_BOT_TOKEN_TELEGRAM"
CHAT_ID = "VOTRE_CHAT_ID"
TELEGRAM_USERNAME = "@votre_username"

S = chr(47)
BASE_URL = "https:" + S + S + "api.telegram.org" + S + "bot" + BOT_TOKEN + S

reponse_vu = False
last_update_id = 0

def heure():
    return datetime.now().strftime("%H:%M:%S")

def enregistrer_log(texte):
    date_complete = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    print(f"[{heure()}] {texte}")
    with open("historique.txt", "a", encoding="utf-8") as f:
        f.write(f"[{date_complete}] {texte}\n")

def alarme_pc(texte_vocal):
    for _ in range(4):
        winsound.Beep(1200, 300)
        winsound.Beep(800, 300)
    cmd = f'PowerShell -Command "Add-Type -AssemblyName System.Speech; (New-Object System.Speech.Synthesis.SpeechSynthesizer).Speak(\'{texte_vocal}\');"'
    subprocess.Popen(cmd, shell=True)

def envoyer_message(texte):
    try:
        r = requests.get(BASE_URL + "sendMessage", params={"chat_id": CHAT_ID, "text": texte}, timeout=6)
        if r.status_code == 200:
            return True
    except Exception as e:
        print(f"[{heure()}] [ERREUR BOT] {e}")

    try:
        requests.get("http://callmebot.com", params={"user": TELEGRAM_USERNAME, "text": texte}, timeout=8)
    except Exception as e:
        print(f"[{heure()}] [ERREUR CALLMEBOT] {e}")
    return False

def lancer_appel(texte_vocal):
    threading.Thread(target=alarme_pc, args=(texte_vocal,), daemon=True).start()
    try:
        requests.get("http://callmebot.com", params={"user": TELEGRAM_USERNAME, "text": texte_vocal, "lang": "fr-FR-Standard-A"}, timeout=10)
    except Exception as e:
        print(f"[{heure()}] [ERREUR APPEL] {e}")

def ecouter_telegram():
    global reponse_vu, last_update_id
    while True:
        try:
            r = requests.get(BASE_URL + "getUpdates", params={"offset": last_update_id + 1, "timeout": 10}, timeout=15).json()
            for item in r.get("result", []):
                last_update_id = item["update_id"]
                msg = item.get("message", {})
                if str(msg.get("chat", {}).get("id", "")) == CHAT_ID and msg.get("text", "").strip().lower() == "vu":
                    reponse_vu = True
                    enregistrer_log("ACQUITTEMENT : Mot 'vu' recu -> Appel annule !")
                    envoyer_message(f"({heure()}) Accuse de reception 'vu' confirme. Appel annule.")
        except Exception as e:
            print(f"[{heure()}] [ERREUR ECOUTE] {e}")
            time.sleep(3)

class HandlerESP32(BaseHTTPRequestHandler):
    def do_GET(self):
        global reponse_vu
        parsed = urlparse(self.path)
        params = parse_qs(parsed.query)

        if parsed.path == "/reset":
            if reponse_vu:
                enregistrer_log("RETOUR A LA NORMALE : Valeurs sous les seuils.")
            reponse_vu = False
            self.send_response(200)
            self.end_headers()
            self.wfile.write(b"OK")

        elif parsed.path == "/alerte":
            t = params.get("t", ["?"])[0]
            h = params.get("h", ["?"])[0]
            enregistrer_log(f"ALERTE CAPTEUR : Limites depassees ! Temp={t}C, Hum={h}%")
            msg = f"ALERTE CAPTEUR ({heure()}) ! Temp: {t} C | Hum: {h} %. Repondez 'vu' ici sous 60s pour annuler l'appel."
            threading.Thread(target=envoyer_message, args=(msg,), daemon=True).start()
            self.send_response(200)
            self.end_headers()
            self.wfile.write(b"OK")

        elif parsed.path == "/appel":
            enregistrer_log("DELAI 60s DEPASSE -> Declenchement de l'alarme et appel vocal !")
            threading.Thread(target=envoyer_message, args=(f"({heure()}) Aucune reponse 'vu' apres 60s. Appel en cours...",), daemon=True).start()
            threading.Thread(target=lancer_appel, args=("Alerte critique. Seuil de temperature ou humidite depasse.",), daemon=True).start()
            self.send_response(200)
            self.end_headers()
            self.wfile.write(b"OK")

        elif parsed.path == "/check":
            self.send_response(200)
            self.end_headers()
            self.wfile.write(b"VU" if reponse_vu else b"NON")

    def log_message(self, format, *args):
        pass

if __name__ == "__main__":
    threading.Thread(target=ecouter_telegram, daemon=True).start()
    print(f"[{heure()}] Serveur passerelle IoT pret sur le port 5000...")
    HTTPServer(("0.0.0.0", 5000), HandlerESP32).serve_forever()
