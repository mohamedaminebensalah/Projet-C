# Contrôleur Intelligent de Température (IoT)

Projet ENSI - 1ère année ingénierie informatique.

Système de monitoring de température qui alerte et agit automatiquement
selon des seuils prédéfinis (simulation d'une serre, d'un serveur ou d'une maison).

## Objectifs
- Lire des données environnementales (DHT11 + ESP32, ou simulation)
- Prendre des décisions automatiques basées sur des règles
- Maintenir un journal des événements

## Matériel utilisé
ESP32, capteur DHT11, câbles dupont, câble USB.

Câblage : DHT11 VCC -> 3V3, DHT11 GND -> GND, DHT11 DATA -> GPIO 4

![Câblage](https://raw.githubusercontent.com/mohamedaminebensalah/Projet-C/main/images/cablage.jpg)

## Architecture
DHT11 -> ESP32 -> liaison série USB (115200 bauds) -> programme C (PC)
-> config.txt / journal.txt / rapport_journalier.txt

## Fonctionnalités (tâches de l'énoncé)
1. Gestion de la configuration : seuil_min, seuil_max, intervalle, lus et écrits dans config.txt
2. Capteur : simulé (mode=0) ou réel via ESP32 (mode=1)
3. Moteur de décision : comparaison de la température aux seuils, messages d'alerte
4. Journalisation : chaque mesure est écrite avec son horodatage dans journal.txt
5. Alertes à 3 niveaux, avec confirmation après plusieurs dépassements consécutifs
6. Rapport quotidien rapport_journalier.txt : moyenne, min, max, alertes par niveau, durée
7. Tâche supplémentaire : validation des mesures (rejet des lectures invalides ou
   hors plage 0-50 °C) et comptage des mesures invalides

## Niveaux d'alerte

| Niveau | Écart par rapport au seuil dépassé | Signification                       |
|--------|-------------------------------------|-------------------------------------|
| 0      | aucun                               | Normal                              |
| 1      | jusqu'à 2 °C                        | Avertissement                       |
| 2      | de 2 à 5 °C                         | Alerte modérée                      |
| 3      | plus de 5 °C                        | Critique (alerte immédiate)         |

Niveaux 1 et 2 : l'alerte n'est confirmée qu'après nb_consec mesures consécutives
hors seuils (anti fausses alarmes). Le niveau 3 est confirmé immédiatement.

## Installation et utilisation
1. Téléverser esp32/esp32_dht11/esp32_dht11.ino sur l'ESP32 avec l'Arduino IDE
2. Ouvrir un projet Code::Blocks (Console application, C) avec main.c
3. Adapter config.txt (mode, port COM, seuils)
4. Compiler et lancer (F9). Appuyer sur la touche q pour quitter et générer le rapport

## Exemples de résultats
Voir le dossier exemples/ et les captures dans images/.

## Auteur
Mohamed Amine Ben Salah / Mohamed Amine Chaari - ENSI / 1ère année ingénierie informatique
