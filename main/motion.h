/*
 * motion.h — accéléromètre BMA423 : compteur de pas et « lever le poignet »
 * pour allumer l'écran, deux fonctions activables séparément (réglages).
 *
 * Steps run inside the sensor (Bosch firmware loaded at boot). Raise to wake
 * reads the acceleration 10 times a second with the screen off (5 at rest):
 * the CPU cannot light-sleep anyway while Bluetooth is on.
 * Aucune des deux activée : capteur en suspend (~2,5 µA), comme avant.
 *
 * Pas : total du jour = base persistée + compteur du capteur ; à minuit
 * (heure locale) le jour passe dans l'historique (7 jours) et le compteur
 * repart de zéro. Sauvegarde en NVS toutes les 15 min si ça a bougé, au
 * changement de jour, à la désactivation et avant un redémarrage.
 *
 * Tout est appelé depuis la tâche app (I2C partagé, pas de verrou ici),
 * sauf motion_init (power_init, au démarrage).
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#define MOTION_HIST_DAYS 7

esp_err_t motion_init(void);          /* power_init : suspend ou fonctions selon les réglages */
void      motion_apply(void);         /* après un changement des réglages */
/* Raise to wake (wrist_tilt.h), called every
 * motion_wrist_period_ms() (0 = switched off). True = the watch was raised.
 * Also with the screen on (lit): otherwise a second look right after the first is missed,
 * because the arm was lowered unseen.
 * sens: 0 low, 1 medium, 2 high. */
uint32_t  motion_wrist_period_ms(void);
bool      motion_wrist_poll(int sens, bool lit);
void      motion_button_wake(void);   /* the button lit the screen: counted per hour, perhaps a missed raise */
uint32_t  motion_wrist_count(void);   /* since boot, for the About screen */
void      motion_tick(void);          /* périodique : minuit, sauvegarde */

bool      motion_ok(void);            /* capteur et microcode prêts */
bool      motion_steps_on(void);
uint32_t  motion_steps_today(void);
/* h[0] = hier … h[6] = il y a 7 jours (0 si inconnu) */
void      motion_history(uint32_t h[MOTION_HIST_DAYS]);

/* Accéléromètre brut pour une app (inclinaison) : allume le capteur s'il dort,
 * lit x, y, z (±2 g, 1024 = 1 g, axes de la puce), puis rend l'état réglé. */
bool      motion_accel_begin(void);
bool      motion_accel_read(int16_t *x, int16_t *y, int16_t *z);
void      motion_accel_end(void);
