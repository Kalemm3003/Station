#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <time.h>
#include <Adafruit_SHT31.h>
#include <Preferences.h>
#include "esp_system.h"
#include "esp_wifi.h"
#include <esp_sntp.h>
#include <sys/time.h>

// --- Configuration PINS ---
#define PIN_BOUTON 3
#define PIN_POWER_OFF 21  

#define OLED_RESET 10
Adafruit_SSD1306 display(128, 64, &Wire, OLED_RESET);
Adafruit_SHT31 sht31 = Adafruit_SHT31();
Preferences preferences;

// --- Wi-Fi ---
const char* ssid = "**********";
const char* password = "***************";

IPAddress local_IP(192, 168, 1, 32);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress primaryDNS(8, 8, 8, 8);
IPAddress secondaryDNS(192, 168, 1, 1);


#define WIFI_TX_POWER WIFI_POWER_11dBm

// --- OTA ---
const char* OTA_HOSTNAME = "station-meteo";
const unsigned long OTA_PRESS_MS = 4000;                    
const unsigned long OTA_TIMEOUT_MS = 15UL * 60UL * 1000UL;  

bool modeFlashOTA = false;   
bool otaPret = false;        
bool otaEnCours = false;    
bool otaBoutonArme = false;  
unsigned long relacheDepuis = 0;
int otaPct = 0;
String otaLigne = "";       
unsigned long debutModeOTA = 0;


const char* METEO_URL_SANS_PROTOCOLE =
  "api.open-meteo.com/v1/forecast?latitude=47.3900&longitude=0.6888"
  "&current=temperature_2m,relative_humidity_2m,weather_code"
  "&hourly=temperature_2m,weather_code"
  "&forecast_days=2&timezone=Europe%2FParis";

// --- Variables Meteo ---
float tempExt = 0.0;
int humExt = 0;
int typeMeteo = 0;
bool donneesRecuperees = false;
bool chargement = true;                
String statutChargement = "WIFI...";
String erreurMsg = "";                 
bool ntpOk = false;
String heureApiStr = "";               
String apiTimeStr = "";                 
volatile bool ntpSynchro = false;     

float tempInt = 0.0;
int humInt = 0;
int pageActuelle = 0;
int pagePrecedente = 0;

int heurePv[24];
int tempPv[24];
int codePv[24];
int indexDecalagePv = 0;

String dateStr = "-- -- --";
String heureStr = "--:--";
int heureActuelle = 12;
int jourDuMois = 15;

unsigned long tempsEteindreEcran = 0;
unsigned long tempsSortiePrevisions = 0;
bool boutonRelache = true;
bool actionLongueFaite = false;
unsigned long appuiPressTime = 0;

const char* joursAbrev[] = {"DIM.", "LUN.", "MAR.", "MER.", "JEU.", "VEN.", "SAM."};
const char* moisAbrev[]  = {"", "JANV.", "FEVR.", "MARS", "AVR.", "MAI", "JUIN", "JUIL.", "AOUT", "SEPT.", "OCT.", "NOV.", "DEC."};

int convertirCodeMeteo(int code) {
  if (code == 0) return 0;
  if (code == 1 || code == 2) return 5;
  if (code == 3) return 1;
  if (code == 45 || code == 48) return 1;
  if (code >= 51 && code <= 67) return 2;
  if (code >= 71 && code <= 77) return 3;
  if (code >= 80 && code <= 82) return 2;
  if (code == 85 || code == 86) return 3;
  if (code >= 95 && code <= 99) return 4;
  return 1;
}

void dessinerCadreTactique() {
  display.drawLine(0, 20, 0, 8, SSD1306_WHITE);
  display.drawLine(0, 8, 8, 0, SSD1306_WHITE);
  display.drawLine(8, 0, 25, 0, SSD1306_WHITE);

  display.drawLine(88, 0, 118, 0, SSD1306_WHITE);
  display.drawLine(118, 0, 127, 9, SSD1306_WHITE);
  display.drawLine(127, 9, 127, 26, SSD1306_WHITE);

  display.drawLine(0, 44, 0, 55, SSD1306_WHITE);
  display.drawLine(0, 55, 9, 63, SSD1306_WHITE);
  display.drawLine(9, 63, 30, 63, SSD1306_WHITE);

  display.drawLine(98, 63, 118, 63, SSD1306_WHITE);
  display.drawLine(118, 63, 127, 54, SSD1306_WHITE);
  display.drawLine(127, 54, 127, 42, SSD1306_WHITE);
}

void dessinerMaison(int x, int y) {
  display.drawLine(x, y - 7, x - 7, y, SSD1306_WHITE);
  display.drawLine(x, y - 7, x + 7, y, SSD1306_WHITE);
  display.drawLine(x - 7, y, x + 7, y, SSD1306_WHITE);
  display.drawRect(x - 5, y, 11, 7, SSD1306_WHITE);
  display.fillRect(x - 1, y + 2, 3, 5, SSD1306_WHITE);
}

void dessinerMeteo(int x, int y, int type, int heureRef) {
  if (type == 99) {
    dessinerMaison(x, y);
    return;
  }

  if ((heureRef >= 22 || heureRef < 6) && (type == 0 || type == 5)) {
    if (jourDuMois >= 8 && jourDuMois <= 22) {
      display.fillCircle(x, y, 5, SSD1306_WHITE);
    } else {
      display.fillCircle(x, y, 5, SSD1306_WHITE);
      display.fillCircle(x - 3, y - 1, 4, SSD1306_BLACK);
    }
    return;
  }

  if (type == 0) {
    display.fillCircle(x, y, 3, SSD1306_WHITE);
    display.drawLine(x - 6, y, x - 4, y, SSD1306_WHITE);
    display.drawLine(x + 4, y, x + 6, y, SSD1306_WHITE);
    display.drawLine(x, y - 6, x, y - 4, SSD1306_WHITE);
    display.drawLine(x, y + 4, x, y + 6, SSD1306_WHITE);
    display.drawLine(x - 4, y - 4, x - 3, y - 3, SSD1306_WHITE);
    display.drawLine(x + 3, y + 3, x + 4, y + 4, SSD1306_WHITE);
    display.drawLine(x + 3, y - 3, x + 4, y - 4, SSD1306_WHITE);
    display.drawLine(x - 4, y + 4, x - 3, y + 3, SSD1306_WHITE);
  }
  else if (type == 1) {
    display.fillRoundRect(x - 6, y - 1, 12, 6, 2, SSD1306_WHITE);
    display.fillCircle(x - 2, y - 3, 3, SSD1306_WHITE);
    display.fillCircle(x + 2, y - 2, 2, SSD1306_WHITE);
  }
  else if (type == 2) {
    display.fillRoundRect(x - 6, y - 5, 12, 5, 2, SSD1306_WHITE);
    display.fillCircle(x - 2, y - 6, 3, SSD1306_WHITE);
    display.drawLine(x - 4, y + 1, x - 5, y + 4, SSD1306_WHITE);
    display.drawLine(x, y + 1, x - 1, y + 4, SSD1306_WHITE);
    display.drawLine(x + 4, y + 1, x + 3, y + 4, SSD1306_WHITE);
  }
  else if (type == 3) {
    display.drawLine(x - 6, y, x + 6, y, SSD1306_WHITE);
    display.drawLine(x, y - 6, x, y + 6, SSD1306_WHITE);
    display.drawLine(x - 4, y - 4, x + 4, y + 4, SSD1306_WHITE);
    display.drawLine(x + 4, y - 4, x - 4, y + 4, SSD1306_WHITE);
  }
  else if (type == 4) {
    display.fillRoundRect(x - 6, y - 6, 12, 5, 2, SSD1306_WHITE);
    display.fillCircle(x - 2, y - 7, 3, SSD1306_WHITE);
    display.fillCircle(x + 2, y - 6, 2, SSD1306_WHITE);
    display.drawLine(x + 1, y, x - 2, y + 3, SSD1306_WHITE);
    display.drawLine(x - 2, y + 3, x + 1, y + 3, SSD1306_WHITE);
    display.drawLine(x + 1, y + 3, x - 2, y + 6, SSD1306_WHITE);
  }
  else if (type == 5) {
    display.drawCircle(x - 3, y - 3, 2, SSD1306_WHITE);
    display.drawLine(x - 3, y - 6, x - 3, y - 5, SSD1306_WHITE);
    display.drawLine(x - 6, y - 3, x - 5, y - 3, SSD1306_WHITE);
    display.fillRect(x - 4, y - 1, 10, 5, SSD1306_BLACK);
    display.fillRoundRect(x - 4, y - 1, 10, 5, 2, SSD1306_WHITE);
    display.fillCircle(x, y - 2, 2, SSD1306_WHITE);
  }
}


bool lireHeureLocale() {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10)) {
    char hBuf[6];
    sprintf(hBuf, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
    heureStr = String(hBuf);
    heureActuelle = timeinfo.tm_hour;
    jourDuMois = timeinfo.tm_mday;
    dateStr = String(joursAbrev[timeinfo.tm_wday]) + " " + String(timeinfo.tm_mday) + " " + String(moisAbrev[timeinfo.tm_mon + 1]);
    return true;
  }
  return false;
}

static void onNtpSync(struct timeval* tv) {
  ntpSynchro = true;
}


void demarrerNTP() {
  ntpSynchro = false;
  sntp_set_time_sync_notification_cb(onNtpSync);
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.nist.gov", "time.google.com");
}


void appliquerHeureApi() {
  int y, mo, d, h, mi;
  if (apiTimeStr.length() < 16) return;
  if (sscanf(apiTimeStr.c_str(), "%d-%d-%dT%d:%d", &y, &mo, &d, &h, &mi) != 5) return;

  struct tm t = {};
  t.tm_year = y - 1900;
  t.tm_mon = mo - 1;
  t.tm_mday = d;
  t.tm_hour = h;
  t.tm_min = mi;
  t.tm_sec = 0;
  t.tm_isdst = -1;               
  time_t epoch = mktime(&t);

  struct timeval tv;
  tv.tv_sec = epoch;
  tv.tv_usec = 0;
  settimeofday(&tv, NULL);
}


static bool attendreConnexion(unsigned long dureeMs) {
  unsigned long debut = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - debut) < dureeMs) {
    delay(20);
  }
  return WiFi.status() == WL_CONNECTED;
}

static void sauverCacheWiFi() {
  int32_t canal = WiFi.channel();
  uint8_t bssid[6];
  memcpy(bssid, WiFi.BSSID(), 6);

  uint8_t ancien[6] = {0};
  preferences.begin("wifi-store", false);
  int32_t ancienCanal = preferences.getInt("channel", 0);
  size_t lenAncien = preferences.getBytes("bssid", ancien, 6);
  bool identique = preferences.getBool("valide", false) && ancienCanal == canal &&
                   lenAncien == 6 && memcmp(ancien, bssid, 6) == 0;
  if (!identique) {  // n'ecrit en flash que si quelque chose a change
    preferences.putBool("valide", true);
    preferences.putInt("channel", canal);
    preferences.putBytes("bssid", bssid, 6);
  }
  preferences.end();
}

static void effacerCacheWiFi() {
  preferences.begin("wifi-store", false);
  preferences.putBool("valide", false);
  preferences.end();
}

bool connecterWiFi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_TX_POWER);

  preferences.begin("wifi-store", true);
  bool cacheOk = preferences.getBool("valide", false);
  int32_t canal = preferences.getInt("channel", 0);
  uint8_t bssid[6] = {0};
  size_t len = preferences.getBytes("bssid", bssid, 6);
  preferences.end();

  // 1) Rapide
  if (cacheOk && len == 6 && canal > 0) {
    WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS);
    WiFi.begin(ssid, password, canal, bssid, true);
    if (attendreConnexion(5000)) {
      sauverCacheWiFi();
      return true;
    }
    WiFi.disconnect();
    delay(100);
    effacerCacheWiFi();
  }

  // 2) Normale, IP fixe
  WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS);
  WiFi.begin(ssid, password);
  if (attendreConnexion(8000)) {
    sauverCacheWiFi();
    return true;
  }
  WiFi.disconnect();
  delay(100);

  // 3) Normale, DHCP
  WiFi.config(IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0));
  WiFi.begin(ssid, password);
  if (attendreConnexion(10000)) {
    sauverCacheWiFi();
    return true;
  }

  erreurMsg = "WIFI";
  return false;
}

void couperWiFi() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}


static int telechargerMeteo(bool https, String& payload) {
  String url = String(https ? "https://" : "http://") + METEO_URL_SANS_PROTOCOLE;
  HTTPClient http;
  http.setTimeout(8000);
  int code;

  if (https) {
    WiFiClientSecure client;
    client.setInsecure();
    if (!http.begin(client, url)) return -100;
    code = http.GET();
    if (code == HTTP_CODE_OK) payload = http.getString();
    http.end();
  } else {
    WiFiClient client;
    if (!http.begin(client, url)) return -100;
    code = http.GET();
    if (code == HTTP_CODE_OK) payload = http.getString();
    http.end();
  }
  return code;
}

bool recupererMeteoExt() {
  donneesRecuperees = false;

  for (int essai = 0; essai < 3 && !donneesRecuperees; essai++) {
    if (essai > 0) delay(500);

    if (WiFi.status() != WL_CONNECTED) {
      erreurMsg = "WIFI";
      return false;
    }

    String payload;
    int httpCode = telechargerMeteo(essai > 0, payload);  
    if (httpCode != HTTP_CODE_OK) {
      erreurMsg = "HTTP " + String(httpCode);
      continue;
    }

    JsonDocument filter;
    filter["current"]["time"] = true;
    filter["current"]["temperature_2m"] = true;
    filter["current"]["relative_humidity_2m"] = true;
    filter["current"]["weather_code"] = true;
    filter["hourly"]["time"] = true;
    filter["hourly"]["temperature_2m"] = true;
    filter["hourly"]["weather_code"] = true;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
    if (err) {
      erreurMsg = "JSON";
      continue;
    }
    if (doc["current"].isNull() || doc["hourly"]["time"].isNull()) {
      erreurMsg = "DONNEES";
      continue;
    }

    tempExt = doc["current"]["temperature_2m"].as<float>();
    humExt = doc["current"]["relative_humidity_2m"].as<int>();
    typeMeteo = convertirCodeMeteo(doc["current"]["weather_code"].as<int>());

    
    const char* cTime = doc["current"]["time"];
    int hCur = heureActuelle;
    if (cTime && strlen(cTime) >= 16) {
      hCur = (cTime[11] - '0') * 10 + (cTime[12] - '0');
      heureApiStr = String(cTime).substring(11, 16);
      apiTimeStr = String(cTime);
      if (!ntpOk) heureActuelle = hCur;
    }

    JsonArray hourlyTime = doc["hourly"]["time"];
    JsonArray hourlyTemp = doc["hourly"]["temperature_2m"];
    JsonArray hourlyCode = doc["hourly"]["weather_code"];

    for (size_t i = 0; i < hourlyTime.size(); i++) {
      const char* tStr = hourlyTime[i];
      if (!tStr || strlen(tStr) < 13) continue;
      int hSlot = (tStr[11] - '0') * 10 + (tStr[12] - '0');
      if (hSlot == hCur) {
        for (int p = 0; p < 24 && (i + p) < hourlyTime.size(); p++) {
          const char* futureTStr = hourlyTime[i + p];
          heurePv[p] = (futureTStr[11] - '0') * 10 + (futureTStr[12] - '0');
          tempPv[p] = (int)lroundf(hourlyTemp[i + p].as<float>());
          codePv[p] = convertirCodeMeteo(hourlyCode[i + p].as<int>());
        }
        break;
      }
    }

    donneesRecuperees = true;
    erreurMsg = "";
  }
  return donneesRecuperees;
}

void lireCapteurMaison() {
  float t = sht31.readTemperature();
  float h = sht31.readHumidity();
  if (!isnan(t) && !isnan(h)) {
    tempInt = t;
    humInt = (int)h;
  }
}

int trouverIndexHeureActuelle() {
  for (int i = 0; i < 24; i++) {
    if (heurePv[i] == heureActuelle) return i;
  }
  return 0;
}

void afficherHUD() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  dessinerCadreTactique();

  display.setTextSize(1);
  display.setCursor(10, 3);
  display.print(dateStr);
  display.drawLine(8, 12, 83, 12, SSD1306_WHITE);
  display.drawLine(83, 12, 87, 0, SSD1306_WHITE);

  display.setCursor(88, 4);
  display.print(heureStr);

  
  if (modeFlashOTA) {
    display.setTextSize(2);
    display.setCursor(16, 17);
    display.print("MODE OTA");

    display.setTextSize(1);
    display.setCursor(14, 38);
    display.print(otaLigne);           

    if (otaEnCours) {
      display.drawRect(14, 49, 100, 9, SSD1306_WHITE);
      display.fillRect(14, 49, otaPct, 9, SSD1306_WHITE);
    } else {
      display.setCursor(14, 50);
      display.print("APPUI = ANNULER");
    }
    display.display();
    return;
  }

  if (pageActuelle == 0) {
    display.setCursor(10, 15);
    display.print("TOURS");
    display.setTextSize(2);
    display.setCursor(18, 28);

    if (donneesRecuperees) {
      display.print(tempExt, 1);
      display.setTextSize(1);
      display.setCursor(68, 27); display.print("o");
      display.setCursor(74, 28); display.print("C");
    } else if (chargement) {
      display.setTextSize(1);
      display.setCursor(18, 30);
      display.print(statutChargement);     
    } else {
      display.setTextSize(1);
      display.setCursor(18, 28);
      display.print("ERR RESEAU");
      display.setCursor(18, 39);
      display.print(erreurMsg);            
    }

    if (donneesRecuperees || !chargement) {
      dessinerMeteo(98, 34, typeMeteo, heureActuelle);
    }

    display.setTextSize(1);
    display.setCursor(14, 50);
    display.print("HUMIDITE : ");
    if (donneesRecuperees) {
      display.print(humExt);
      display.print(" %");
    } else {
      display.print("-- %");
    }
  }
  else if (pageActuelle == 1) {
    display.setCursor(10, 15);
    display.print("MAISON");
    display.setTextSize(2);
    display.setCursor(18, 28);
    display.print(tempInt, 1);
    display.setTextSize(1);
    display.setCursor(68, 27); display.print("o");
    display.setCursor(74, 28); display.print("C");

    dessinerMaison(98, 34);

    display.setCursor(14, 50);
    display.print("HUMIDITE : ");
    display.print(humInt);
    display.print(" %");
  }
  else if (pageActuelle == 2) {
    int largeurCol = 32;
    int indexDepart = (trouverIndexHeureActuelle() + indexDecalagePv) % 24;

    for (int i = 0; i < 4; i++) {
      int idx = (indexDepart + i) % 24;
      int xCol = i * largeurCol;

      display.setTextSize(1);
      display.setCursor(xCol + 5, 18);
      if (heurePv[idx] < 10) display.print("0");
      display.print(heurePv[idx]);
      display.print("h");

      dessinerMeteo(xCol + 16, 36, codePv[idx], heurePv[idx]);

      int valTemp = tempPv[idx];
      int largeurChiffres = (valTemp < 10 && valTemp > -10) ? 6 : 12;

      display.setTextSize(1);
      display.setCursor(xCol + 4, 50);
      display.print(valTemp);

      display.setCursor(xCol + 4 + largeurChiffres + 1, 48); display.print("o");
      display.setCursor(xCol + 4 + largeurChiffres + 7, 50); display.print("C");
    }
  }

  display.display();
}

// ---------------------------------------------------------------------------
// OTA
// ---------------------------------------------------------------------------
void attendreRelacheBouton(unsigned long timeoutMs) {
  unsigned long t = millis();
  while (digitalRead(PIN_BOUTON) == LOW && (millis() - t) < timeoutMs) {
    delay(10);
  }
  delay(50);
}

void initialiserOTA() {
  ArduinoOTA.setHostname(OTA_HOSTNAME);


  ArduinoOTA.onStart([]() {
    otaEnCours = true;
    otaPct = 0;
    otaLigne = "RECEPTION 0%";
    afficherHUD();
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    int pct = (int)((unsigned long long)progress * 100ULL / (total ? total : 1));
    if (pct >= otaPct + 5 || pct == 100) {
      otaPct = pct;
      otaLigne = "RECEPTION " + String(pct) + "%";
      afficherHUD();
    }
  });
  ArduinoOTA.onEnd([]() {
    otaPct = 100;
    otaLigne = "OK - REDEMARRAGE";
    afficherHUD();
  });
  ArduinoOTA.onError([](ota_error_t error) {
    otaEnCours = false;
    otaLigne = "ERREUR OTA " + String((int)error);
    afficherHUD();
  });

  WiFi.setAutoReconnect(true);
  ArduinoOTA.begin();
  otaPret = true;
}


void entrerModeOTA() {
  modeFlashOTA = true;
  otaEnCours = false;
  otaPct = 0;
  otaBoutonArme = false;    
  relacheDepuis = 0;
  debutModeOTA = millis();

  otaLigne = "CONNEXION WIFI...";
  afficherHUD();             

  if (connecterWiFi()) {
    initialiserOTA();
    otaLigne = WiFi.localIP().toString();  
  } else {
    otaLigne = "PAS DE WIFI";
    couperWiFi();
  }
  debutModeOTA = millis();
  afficherHUD();
}


void annulerModeOTA() {
  modeFlashOTA = false;
  otaEnCours = false;
  if (otaPret) {
    ArduinoOTA.end();
    otaPret = false;
  }
  couperWiFi();

  attendreRelacheBouton(3000);
  boutonRelache = true;
  actionLongueFaite = false;
  pageActuelle = 0;
  tempsEteindreEcran = millis() + 10000;  
  afficherHUD();
}

void gererModeOTA() {
  if (otaPret) {
    ArduinoOTA.handle();  
  }
  if (otaEnCours) return; 


  if (digitalRead(PIN_BOUTON) == HIGH) {
    if (relacheDepuis == 0) relacheDepuis = millis();
    if (millis() - relacheDepuis > 150) otaBoutonArme = true;
  } else {
    relacheDepuis = 0;
    if (otaBoutonArme) {
      delay(50);
      if (digitalRead(PIN_BOUTON) == LOW) {   
        annulerModeOTA();
        return;
      }
    }
  }


  if (millis() - debutModeOTA > OTA_TIMEOUT_MS) {
    annulerModeOTA();
    return;
  }


  static unsigned long dernierRefresh = 0;
  if (millis() - dernierRefresh > 30000) {
    dernierRefresh = millis();
    lireHeureLocale();
    afficherHUD();
  }

  delay(5);
}

void couperAlimentation() {
  display.clearDisplay();
  display.display();
  display.ssd1306_command(SSD1306_DISPLAYOFF);

  couperWiFi();


  pinMode(PIN_BOUTON, INPUT);

  digitalWrite(PIN_POWER_OFF, HIGH);

  while (true) {
    delay(100);
  }
}

void setup() {

  pinMode(PIN_POWER_OFF, OUTPUT);
  digitalWrite(PIN_POWER_OFF, LOW);

  pinMode(PIN_BOUTON, INPUT_PULLUP);

  delay(200);  


  Wire.begin(8, 9);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  }
  display.ssd1306_command(SSD1306_DISPLAYON);

  for (int i = 0; i < 24; i++) {
    heurePv[i] = i;
    tempPv[i] = 0;
    codePv[i] = 1;
  }

  chargement = true;
  statutChargement = "WIFI...";
  afficherHUD();            

  // ---- Capteur interieur ----
  sht31.begin(0x44);
  lireCapteurMaison();

  // ---- Wi-Fi, NTP en parallele, meteo ----
  bool wifiOk = connecterWiFi();
  if (wifiOk) {
    demarrerNTP();                 
    statutChargement = "METEO...";
    afficherHUD();

    recupererMeteoExt();

    chargement = false;
    if (!ntpSynchro) appliquerHeureApi();  
    lireHeureLocale();
    afficherHUD();                         

    if (!ntpSynchro) {                     
      unsigned long debutAttente = millis();
      while (!ntpSynchro && (millis() - debutAttente) < 3000) {
        delay(20);
      }
      if (ntpSynchro) {
        lireHeureLocale();
        afficherHUD();
      }
    }
    ntpOk = ntpSynchro;
  } else {
    chargement = false;
    afficherHUD();                
  }
  couperWiFi();

  tempsEteindreEcran = millis() + 10000;
  boutonRelache = true;
}

void loop() {

  if (modeFlashOTA) {
    gererModeOTA();
    return;
  }


  if (digitalRead(PIN_BOUTON) == LOW) {
    delay(50);
    if (digitalRead(PIN_BOUTON) == LOW && boutonRelache) {
      appuiPressTime = millis();
      boutonRelache = false;
      actionLongueFaite = false;
    }
    else if (!boutonRelache && !actionLongueFaite && (millis() - appuiPressTime > 700)) {

      if (pageActuelle != 2) {
        pagePrecedente = pageActuelle;
        pageActuelle = 2;
        indexDecalagePv = 0;
        tempsSortiePrevisions = millis() + 5000;
      } else {
        pageActuelle = pagePrecedente;
      }
      actionLongueFaite = true;
      tempsEteindreEcran = millis() + 10000;
      afficherHUD();
    }
    else if (!boutonRelache && (millis() - appuiPressTime > OTA_PRESS_MS)) {
 
      entrerModeOTA();
      return;
    }
  } else {
    if (!boutonRelache) {
      unsigned long dureeAppui = millis() - appuiPressTime;
      if (dureeAppui < 700 && !actionLongueFaite) {
        if (pageActuelle == 2) {
          indexDecalagePv++;
          if (indexDecalagePv > 8) indexDecalagePv = 0;
          tempsSortiePrevisions = millis() + 5000;
        } else {
          pageActuelle = (pageActuelle == 0) ? 1 : 0;
        }
        tempsEteindreEcran = millis() + 10000;
        afficherHUD();
      }
      boutonRelache = true;
    }
  }

  if (pageActuelle == 2 && millis() >= tempsSortiePrevisions) {
    pageActuelle = pagePrecedente;
    tempsEteindreEcran = millis() + 10000;
    afficherHUD();
  }

  if (millis() >= tempsEteindreEcran) {
    couperAlimentation();
  }

  delay(30);
}