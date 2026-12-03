# 🌦️ Station Météo — Système embarqué autonome et connecté

**Conception et développement d'une station météo intelligente basée sur ESP32.**

## 🎯 Présentation du projet

Ce projet consiste à concevoir et développer une station météo autonome autour d'un microcontrôleur ESP32.

Le système combine des capteurs environnementaux, un écran OLED et une connexion Wi-Fi afin de mesurer les conditions intérieures, récupérer les données météorologiques extérieures et afficher les prévisions horaires.

Une attention particulière est portée à la gestion de l'énergie, avec l'intégration d'un système de coupure d'alimentation de type **Power Latch**, permettant de limiter la consommation lorsque la station n'est pas utilisée.

## ⚡ Fonctionnalités développées

- 🌡️ **Mesure de température et d'humidité :** acquisition des données intérieures grâce à un capteur SHT31.
- 🌤️ **Données météorologiques extérieures :** récupération de la température, de l'humidité et des conditions météo via l'API Open-Meteo.
- 📊 **Prévisions horaires :** récupération et affichage des prévisions météorologiques.
- 🖥️ **Interface OLED :** affichage des mesures, de l'heure, de la date et des prévisions sur un écran SSD1306.
- 🕒 **Synchronisation horaire :** mise à jour automatique de l'heure grâce au protocole NTP.
- 📡 **Gestion Wi-Fi :** connexion au réseau avec stratégie de reconnexion et mémorisation du canal et du point d'accès.
- 🔋 **Gestion intelligente de l'énergie :** intégration d'un Power Latch pour contrôler l'alimentation du système.
- 🎛️ **Interface utilisateur physique :** navigation entre les différents écrans à l'aide d'un bouton.

## 🧰 Architecture matérielle

| Composant | Rôle |
|---|---|
| ESP32 | Unité de traitement et de communication |
| SHT31 | Mesure de température et d'humidité intérieures |
| SSD1306 OLED 128 × 64 | Affichage des informations |
| Bouton poussoir | Navigation entre les écrans |
| Power Latch LV | Gestion de l'alimentation |
| Alimentation | Alimentation du système embarqué |

## 💻 Environnement technique

| Domaine | Technologies |
|---|---|
| Programmation embarquée | C++ |
| Microcontrôleur | ESP32 |
| Framework | Arduino |
| Environnement de développement | PlatformIO |
| Communication capteurs | I²C |
| Communication réseau | Wi-Fi |
| Synchronisation horaire | NTP |
| Requêtes réseau | HTTP / HTTPS |
| Format de données | JSON |
| API météorologique | Open-Meteo |
| Affichage | Adafruit SSD1306 / GFX |

## 🏗️ Architecture logicielle

Le système repose sur plusieurs modules complémentaires :

**1. Acquisition des données intérieures**

Le capteur SHT31 communique avec l'ESP32 via le bus I²C. Les mesures de température et d'humidité sont ensuite exploitées par le firmware.

**2. Récupération des données météorologiques**

L'ESP32 se connecte au réseau Wi-Fi et interroge l'API Open-Meteo en HTTPS. Les données JSON reçues sont analysées afin d'extraire les conditions météorologiques et les prévisions horaires.

**3. Gestion de l'heure**

Le système utilise le protocole NTP pour synchroniser son horloge et adapter l'affichage à l'heure locale française, avec gestion du changement heure d'été / heure d'hiver.

**4. Interface d'affichage**

Un écran OLED SSD1306 permet de consulter plusieurs pages :
- Conditions météorologiques extérieures.
- Température et humidité intérieures.
- Prévisions météorologiques horaires.

**5. Gestion de l'alimentation**

Le firmware pilote un circuit Power Latch afin de maintenir l'alimentation du système et de permettre sa coupure lorsque la station n'est plus utilisée.

## 📊 Paramètres techniques

| Paramètre | Configuration |
|---|---|
| Microcontrôleur | ESP32 |
| Capteur environnemental | SHT31 |
| Adresse I²C du SHT31 | 0x44 |
| Écran | OLED SSD1306 |
| Résolution écran | 128 × 64 pixels |
| Bus de communication | I²C |
| Broches I²C | GPIO 8 / GPIO 9 |
| Bouton utilisateur | GPIO 3 |
| Commande Power Latch | GPIO 21 |
| API météo | Open-Meteo |
| Synchronisation horaire | NTP |
| Prévisions récupérées | 2 jours |

## 🧠 Compétences mises en œuvre

- Développement de firmware en C++.
- Programmation de systèmes embarqués ESP32.
- Intégration de capteurs et périphériques I²C.
- Acquisition et traitement de données environnementales.
- Communication Wi-Fi et requêtes HTTPS.
- Analyse et exploitation de données JSON.
- Synchronisation horaire avec NTP.
- Gestion de l'énergie et conception de systèmes autonomes.
- Développement d'une interface utilisateur embarquée.
- Gestion des erreurs réseau et des tentatives de reconnexion.

---

**Projet personnel — Électronique · IoT · C++ · ESP32 · Systèmes embarqués**