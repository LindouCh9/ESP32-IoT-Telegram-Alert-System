# Surveillance Température et Humidité (ESP32 & Telegram)

Projet réalisé à l'**ISET Siliana** (Département Génie Électrique - AII32) — **Note : 19/20**.

## Ce que fait le projet
Ce système surveille en continu la température et l'humidité d'une pièce et prévient l'utilisateur en cas de dépassement :

1. **Mesure et affichage** : Un capteur **DHT22** lit la température et l'humidité. Les valeurs s'affichent en direct sur un **écran LCD** relié à une carte **ESP32**.
2. **Alerte sur place et à distance** : Si l'humidité dépasse **70 %** ou la température **32 °C**, un **buzzer** sonne et un message d'alerte est envoyé sur **Telegram** (via un programme **Python** sur PC).
3. **Annulation par réponse** : L'utilisateur a **60 secondes** pour répondre **`vu`** sur Telegram afin de couper l'alerte et annuler l'appel.
4. **Appel d'urgence** : S'il n'y a aucune réponse après 60 secondes, le système déclenche un **appel vocal Telegram** et une **alarme sonore + vocale** sur le PC.

## Branchements sur la carte ESP32

### 1. Écran LCD (I2C) — 4 fils
* **GND** (écran) → **GND** (ESP32)
* **VCC** (écran) → **VIN** (ESP32)
* **SDA** (écran) → **D21** (ESP32)
* **SCL** (écran) → **D22** (ESP32)

### 2. Capteur DHT22 — 3 fils
* **-** (moins / GND) → **GND** (ESP32)
* **+** (plus / VCC) → **3V3** (ESP32)
* **OUT** (signal) → **D4** (ESP32)

### 3. Buzzer — 2 fils
* **Patte longue (+)** → **D19** (ESP32)
* **Patte courte (-)** → **D25** (ESP32)

## Fichiers du projet
* **`firmware/esp32_alert_system.ino`** : Le programme installé sur la carte ESP32.
* **`gateway/relay_server.py`** : Le script Python qui relie l'ESP32 à Telegram et enregistre l'historique des alertes.
* **`Presentation_Projet_IoT_ESP32_Telegram-v2.pptx`** : Les diapositives de la soutenance.
