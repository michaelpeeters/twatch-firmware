/*
 * profile.h — the fixed set of settings this watch should have.
 *
 * Applied once to the saved settings when PROFILE_REV is higher than the
 * revision stored on the watch (NVS "prof"), and used as defaults on an empty
 * watch. Afterwards the menus stay in charge: a choice made on the watch is
 * kept until PROFILE_REV is raised again.
 *
 * To change the set: edit the values, add 1 to PROFILE_REV, build, flash.
 * Not in the profile, so never overwritten: language, brightness, time zone,
 * Bluetooth pairing.
 */
#pragma once

#define PROFILE_REV            2

#define PROFILE_FACE           5       /* 0 Retro, 1 Digital, 2 Pub, 3 Earth, 4 Words, 5 Trek */
#define PROFILE_SOUND          false   /* the speaker is never powered */
#define PROFILE_VIBRATE        true
#define PROFILE_NOTIF_WAKE     true    /* a notification lights the screen */
#define PROFILE_STEP_COUNT     true
#define PROFILE_WRIST_WAKE     true    /* raise to wake */
#define PROFILE_WRIST_SENS     1       /* 0 low, 1 medium, 2 high: 1 also asks for a watch held still, facing up */
#define PROFILE_GLANCE         true    /* raise to wake lights dimmed and briefly; a touch wakes fully */
#define PROFILE_GLANCE_PCT     25
#define PROFILE_GLANCE_S       4
#define PROFILE_SCREEN_TMO_S   8
#define PROFILE_TAP_WAKE       false   /* double tap: off, so the touch chip hibernates with the screen */
