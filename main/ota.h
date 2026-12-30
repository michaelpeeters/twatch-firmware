/*
 * ota.h — mise à jour du firmware par Wi-Fi, sans câble.
 *
 * La montre coupe le Bluetooth, ouvre son propre point d'accès WPA2
 * (« T-Watch-OTA », mot de passe fixe affiché à l'écran) et sert une page web
 * sur http://192.168.4.1 pour envoyer le fichier twatch2020v3-<version>-update.bin.
 *
 * Sécurité :
 *  - l'image est écrite dans l'autre emplacement (ota_0 / ota_1) ; l'actuel
 *    n'est jamais touché tant que la nouvelle n'est pas complète et vérifiée
 *    (en-tête ESP32, nom de projet « twatch », empreinte SHA-256) ;
 *  - au premier démarrage, la nouvelle image est « en attente » : si elle
 *    plante avant d'avoir tourné 30 s, le bootloader revient à l'ancienne ;
 *  - refus sous 30 % de batterie hors USB, abandon après 5 min sans envoi.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/* codes EV_OTA (champ a) */
#define OTA_EV_PROGRESS_MAX 100   /* 0..100 : pourcentage reçu */
#define OTA_EV_CLIENT       200   /* un appareil s'est connecté au point d'accès */
#define OTA_EV_DONE         300   /* image vérifiée, démarrage programmé */
#define OTA_EV_SAVED        400   /* réglages WebRX enregistrés */
#define OTA_EV_ERR_IMAGE    (-1)  /* pas un firmware T-Watch / image corrompue */
#define OTA_EV_ERR_WRITE    (-2)  /* erreur d'écriture flash */
#define OTA_EV_ERR_SIZE     (-3)  /* trop gros pour l'emplacement */
#define OTA_EV_ERR_NET      (-4)  /* transfert interrompu */
#define OTA_EV_TIMEOUT      (-5)  /* 5 min sans envoi : abandon */
/* update from GitHub (ota_online.h) */
#define OTA_EV_NET_STEP     500   /* new text in ota_online_text() */
#define OTA_EV_NET_FOUND    501   /* newer version: waits for ota_online_install() */
#define OTA_EV_NET_LATEST   502   /* last event: already the latest */
#define OTA_EV_NET_END      503   /* last event: cancelled, or no answer */
#define OTA_EV_NET_DONE     504   /* last event: installed, restart */
#define OTA_EV_NET_FAIL     (-6)  /* last event: reason in ota_online_text() */

#define OTA_MIN_BATT_PCT    30

void        ota_boot_check(void);          /* au démarrage : état de l'image courante */
void        ota_tick(void);                /* tâche app, périodique : validation après 30 s */
bool        ota_rolled_back(void);         /* l'image précédente avait échoué */

/* depuis la tâche app (UI) */
/* page servie sur http://192.168.4.1 (avant ota_start) ; l'autre reste
 * accessible par un lien */
enum { OTA_PAGE_UPDATE = 0, OTA_PAGE_WEBRX = 1, OTA_PAGE_REMOTE = 2 };
int ota_get_page(void);
void        ota_set_page(int page);
const char *ota_start(void);               /* NULL si démarré, sinon raison du refus */
void        ota_cancel(void);              /* abandon : redémarrage propre */
bool        ota_active(void);
const char *ota_ssid(void);
const char *ota_password(void);
const char *ota_new_version(void);         /* version de l'image reçue (après OTA_EV_DONE) */
void        ota_reboot_now(void);
/* first bytes of a file: NULL if it is this firmware (version in ver), otherwise an error code of the page */
const char *ota_image_head(const char *buf, size_t n, char *ver, size_t cap);
const char *ota_other_version(void);       /* version de l'autre emplacement, NULL si inutilisable */
const char *ota_boot_other(void);          /* y revenir (redémarre) ; sinon raison de l'échec */
