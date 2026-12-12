# Résultats des tests dans Wokwi (12/12/2026)

Paramètres : alarme > 8,0 °C (hystérésis 0,5 °C), froid ON ≥ 5,0 °C / OFF ≤ 3,0 °C,
porte 30 s, fenêtre d'accès 15 s, code 1234.

| # | Scénario | Manipulation | Résultat observé | Verdict |
|---|----------|--------------|------------------|---------|
| 1 | Fonctionnement normal | DS18B20 à 4 °C, porte fermée | LCD « T: 4.0C NORMAL », voyant vert, aucune alarme | OK |
| 2 | Température élevée | DS18B20 à 9 °C | `[ALARME] Declenchement : TEMPERATURE_CRITIQUE`, LCD « ALARME / TEMP > 8.0C », rouge clignotant + buzzer, compresseur ON. Bouton ACK : buzzer coupé, rouge fixe. À 7,8 °C l'alarme reste (hystérésis), à 7,2 °C « Appuyer ACK » puis `ack` → retour à COOLING | OK |
| 3 | Refroidissement | 4 → 6 → 4 → 2,5 °C | ON à 6 °C (`T=6.0 >= 5.0`), reste ON à 4 °C, OFF à 2,5 °C (`T=2.5 <= 3.0`) | OK |
| 4 | Porte ouverte | Code 1234# puis porte ouverte > 30 s | « Acces autorise », état DOOR_OPEN avec compteur, puis `PORTE_OUVERTE_TROP_LONGTEMPS` et LCD « PORTE > 30s » | OK |
| 4b | Ouverture sans code | Porte ouverte sans saisir le code | `OUVERTURE_NON_AUTORISEE`, LCD « INTRUSION ! » immédiatement | OK |
| 5 | Retour à la normale | Porte refermée, appui ACK | `Fermee apres 36 s`, `Acquittee : retour a la normale`, `ALARM -> NORMAL` | OK |
| 6 | Réactivité | Température changée à 2,5 °C pendant que la porte est ouverte | Compresseur coupé et LCD mis à jour pendant le décompte de la porte (aucun blocage) | OK |
| + | Console série | `set on 9`, `set door 10`, `set code 4321` | Valeur incohérente refusée ; durée porte et code modifiés | OK |

Corrections apportées pendant les tests :
- fausse alerte « capteur HS » au démarrage (avant la 1re conversion DS18B20) → indicateur `storageReady` ;
- une lecture DS18B20 isolée ratée → capteur déclaré HS seulement après 3 échecs consécutifs ;
- appui bref sur ACK non détecté → détection du front immédiate avec verrouillage de 200 ms ;
- interrupteur de porte : position par défaut = porte fermée ; LDR par défaut à 5 lx (chambre fermée, sombre).
