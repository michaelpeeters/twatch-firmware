#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "daylight.h"

#define BRIGHT_MIN 2          /* of 255: for a dark bedroom (was 10) */

typedef struct {
    uint8_t brightness;       /* 10..255 */
    bool    bright_auto;      /* brighter by day (daylight.h); brightness = night level */
    uint8_t screen_timeout_s; /* 5..60 */
    bool    vibrate;
    bool    ble_enabled;      /* false = mode avion (light sleep réel) */
    int16_t tz_offset_min;    /* fuseau + DST */
    uint8_t watchface;        /* 0 Retro, 1 Digital, 2 Pub, 3 Earth, 4 Words, 5 Console */
    bool    tap_wake;         /* double tap sur l'écran éteint = réveil */
    bool    notif_wake;       /* false = notif : vibre seulement, bouton pour voir */
    uint8_t lang;             /* 0 = français, 1 = anglais, 2 = néerlandais (i18n.h) */
    bool    sound;            /* false = the speaker is never powered */
    bool    dnd;              /* ne pas déranger : ni vibration ni allumage (sauf appels) */
    bool    saver;            /* quiet mode started to save power: the charger ends it */
    bool    step_count;       /* compteur de pas (BMA423) */
    bool    wrist_wake;       /* lever le poignet = allumer l'écran (BMA423) */
    uint8_t wrist_sens;       /* 0 basse, 1 moyenne, 2 haute (geste Bosch seul) */
    bool    glance;           /* poignet : affichage bref, CPU au minimum, toucher = réveil complet */
    uint8_t glance_s;         /* durée du coup d'œil, s */
    place_t place;            /* from the phone's GPS, on request (daylight.h) */
} settings_t;

void        settings_load(void);
void        settings_save(void);
settings_t *settings_get(void);
void        settings_place(double *lat, double *lon);   /* where the watch is now, see place_now() */
