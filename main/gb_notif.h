/*
 * gb_notif.h — Gadgetbridge messages to the notification format of the UI
 * (pure C, tested on the PC).
 */
#pragma once
#include "gb_parse.h"
#include "ancs_types.h"

#define GB_CALL_UID 0xFFFFFFF0u          /* the one incoming call */
#define GB_FIND_UID 0xFFFFFFF1u          /* "find my watch" */

typedef enum { GB_ACT_NONE, GB_ACT_ADD, GB_ACT_REMOVE } gb_action_t;

/* "notify", "notify-", "call" and "find". ADD fills *n (without the date),
 * REMOVE fills n->uid only. */
gb_action_t gb_to_notif(const gb_msg_t *m, ancs_notif_t *n);
