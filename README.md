# S.C.C.S. – Smart Cold Chain & Storage Monitoring System

Mini-projet Systèmes Programmables – 2GII (ENET'Com Sfax), 2026-2027.
Réalisé par **Anoir Gharsalli** (2GII2).

Surveillance d'une chambre froide sur **ESP32** (framework Arduino), développée avec **VS Code + PlatformIO** et simulée dans **Wokwi**.

- Simulation Wokwi : https://wokwi.com/projects/483197772671696897
- Dépôt GitHub : https://github.com/anwer-design/SCCS-ColdChain
- Rapport : `Rapport_SCCS_Anoir_Gharsalli.pdf`

## Structure

- `platformio.ini` : configuration PlatformIO (ESP32, Arduino, bibliothèques)
- `src/`, `include/` : code source modulaire (capteurs, affichage, alarme, contrôleur, accès, console, paramètres)
- `diagram.json`, `wokwi.toml` : circuit Wokwi et lien vers le firmware compilé
- `wokwi_online/` : mêmes sources au format du projet Wokwi en ligne
- `docs/` : résultats des tests et captures d'écran

## Compiler

```
pio run
```
