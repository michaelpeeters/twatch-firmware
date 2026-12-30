/*
 * remote_test.h — control over USB, for testing. Only in a build with
 * CONFIG_TW_REMOTE_TEST (sdkconfig.test), never in a release: whoever has the
 * cable can then press buttons and see the screen. See tools/watchctl.py.
 */
#pragma once

void remote_test_start(void);        /* after ui_init */
void remote_test_run(void);          /* app task, on EV_TEST */

/* in ui.c */
void ui_test_screen(int id);
void ui_test_face(int face);
void ui_test_lang(int lang);
/* in power.c: pretend another battery level; -1 = the real one */
void power_test_percent(int pct);
