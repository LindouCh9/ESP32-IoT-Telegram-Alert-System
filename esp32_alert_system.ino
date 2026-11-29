#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ================= 1. CONFIGURATION WIFI & PC RELAIS =================
const char* WIFI_SSID     = "VOTRE_SSID_WIFI";
const char* WIFI_PASSWORD = "VOTRE_MOT_DE_PASSE_WIFI";
String IP_DE_TON_PC       = "192.168.1.X";

// ================= 2. BROCHES ET SEUILS D'ALERTE =====================
#define DHTPIN 4
#define DHTTYPE DHT22
const int buzzerPin  = 19;  // Patte + du buzzer sur D19
const int fauxGndPin = 25;  // Patte - du buzzer sur D25 (masse virtuelle)
const int ledPin     = 2;   // LED bleue intégrée sur l'ESP32

const float SEUIL_HUMIDITE = 70.0; // Alerte si humidité > 70 %
const float SEUIL_TEMP     = 32.0; // Alerte si température > 32 °C

LiquidCrystal_I2C lcd(0x3F, 16, 2);
DHT dht(DHTPIN, DHTTYPE);

unsigned long dernierCapteur = 0;
unsigned long dernierCheckPC = 0;
unsigned long dernierBip     = 0;
unsigned long debutAlerte    = 0;

bool etatBip           = false;
bool alerteEnCours     = false;
bool appelEffectue     = false;
bool accuseReceptionVu = false;
bool wifiConnecte      = false;

float temp = 0;
float hum  = 0;

String appelerPC(String route) {
  if (WiFi.status() != WL_CONNECTED) return "ERR";
  HTTPClient http;
  http.begin("http://" + IP_DE_TON_PC + ":5000" + route);
  http.setTimeout(2000);
  int code = http.GET();
  String rep = (code == 200) ? http.getString() : "ERR";
  Serial.println("[PC " + route + "] Code: " + String(code) + " Rep: " + rep);
  http.end();
  return rep;
}

void setup() {
  Serial.begin(115200);

  pinMode(ledPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(fauxGndPin, OUTPUT);
  digitalWrite(fauxGndPin, LOW);

  lcd.init();
  lcd.backlight();
  dht.begin();

  lcd.setCursor(0, 0);
  lcd.print("Connexion WiFi..");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int tentatives = 0;
  while (WiFi.status() != WL_CONNECTED && tentatives < 20) {
    delay(500);
    tentatives++;
  }

  lcd.clear();
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnecte = true;
    String testPC = appelerPC("/reset");
    lcd.print(testPC == "OK" ? "PC Relais OK !" : "PC Introuvable!");
  } else {
    wifiConnecte = false;
    lcd.print("Mode Hors-Ligne");
  }
  delay(2000);
  lcd.clear();
}

void loop() {
  unsigned long maintenant = millis();
  wifiConnecte = (WiFi.status() == WL_CONNECTED);

  // 1. Lecture DHT22 toutes les 2 secondes
  if (maintenant - dernierCapteur >= 2000) {
    dernierCapteur = maintenant;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      temp = t;
      hum = h;
    }
  }

  bool depassement = (hum > SEUIL_HUMIDITE || temp > SEUIL_TEMP);

  // 2. Déclenchement d'une nouvelle alerte
  if (depassement && !alerteEnCours) {
    alerteEnCours     = true;
    accuseReceptionVu = false;
    appelEffectue     = false;
    debutAlerte       = maintenant;
    if (wifiConnecte) {
      appelerPC("/reset");
      appelerPC("/alerte?t=" + String(temp, 1) + "&h=" + String(hum, 1));
    }
  }

  // 3. Cycle d'alerte actif (maintenu jusqu'à réponse "vu" ou fin des 60s)
  if (alerteEnCours) {
    if (wifiConnecte && !accuseReceptionVu && !appelEffectue && (maintenant - dernierCheckPC >= 1500)) {
      dernierCheckPC = maintenant;
      if (appelerPC("/check") == "VU") {
        accuseReceptionVu = true;
        noTone(buzzerPin);
      }
    }

    if (depassement && !accuseReceptionVu) {
      digitalWrite(ledPin, HIGH);
      if (maintenant - dernierBip >= 300) {
        dernierBip = maintenant;
        etatBip = !etatBip;
        if (etatBip) tone(buzzerPin, 1000);
        else noTone(buzzerPin);
      }
    } else {
      digitalWrite(ledPin, LOW);
      noTone(buzzerPin);
      etatBip = false;
    }

    if (!accuseReceptionVu && !appelEffectue && (maintenant - debutAlerte >= 60000)) {
      appelEffectue = true;
      if (wifiConnecte) {
        appelerPC("/appel");
      }
    }

    if (!depassement && (accuseReceptionVu || appelEffectue)) {
      alerteEnCours     = false;
      accuseReceptionVu = false;
      appelEffectue     = false;
      if (wifiConnecte) {
        appelerPC("/reset");
      }
    }
  } else {
    digitalWrite(ledPin, LOW);
    noTone(buzzerPin);
    etatBip = false;
  }

  // 4. Affichage LCD
  lcd.setCursor(0, 0);
  lcd.print("T:"); lcd.print(temp, 1); lcd.print("C ");
  if (alerteEnCours) {
    lcd.print(accuseReceptionVu ? "VU OK  " : (appelEffectue ? "APPEL! " : "ALERTE!"));
  } else {
    lcd.print("NORMAL ");
  }

  lcd.setCursor(0, 1);
  lcd.print("H:"); lcd.print(hum, 1); lcd.print("% ");
  if (alerteEnCours && !accuseReceptionVu && !appelEffectue) {
    int reste = 60 - ((maintenant - debutAlerte) / 1000);
    lcd.print("T-"); lcd.print(reste > 0 ? reste : 0); lcd.print("s ");
  } else {
    lcd.print("       ");
  }
}
