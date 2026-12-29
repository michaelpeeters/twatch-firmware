/*
 * alarm.h — wake-up alarms: one set on the watch, the others in Gadgetbridge
 * ("Configure alarms"). They ring by vibration, also with Bluetooth off, and
 * stopping one ends quiet mode. App task only, except alarm_phone_line().
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "alarm_calc.h"

#define ALARM_SNOOZE_MIN 10

void     alarm_init(void);
alarm_t *alarm_own(void);                 /* the one set on the watch; then alarm_changed() */
void     alarm_changed(void);
/* next ring: local time in seconds, 0 = none; from_phone: set in Gadgetbridge */
int64_t  alarm_next_ring(bool *from_phone);
void     alarm_text(char *b, size_t n);  /* "Tue 06:30" or "" (app_alarm.c) */
bool     alarm_ringing(void);
void     alarm_snooze(void);
void     alarm_stop(void);
int64_t  alarm_snoozed_until(void);       /* local time, 0 = no */
/* Every turn of the app task. Returns the longest wait until the next call, ms. */
uint32_t alarm_tick(void);
/* Bluetooth task: a line from the phone; true if it was the alarm list */
bool     alarm_phone_line(const char *line, size_t len);
