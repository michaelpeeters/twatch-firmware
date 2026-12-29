# Guide for AI coding assistants

Firmware for one watch: LilyGo T-Watch 2020 **V3**, Android with Gadgetbridge. Read `docs/SPECS.md`
before touching hardware, power or the phone protocol; `docs/en/architecture.md` explains the original
design (V1 and iPhone, but the structure is the same).

## Commands

```bash
. $IDF_PATH/export.sh            # ESP-IDF 5.5.6 exactly
idf.py build                     # after adding a .c file: idf.py reconfigure build
host_tests/run.sh                # must pass; no watch needed
cd build && esptool --port /dev/ttyACM0 --baud 921600 write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 16MB 0x20000 twatch.bin
tools/make-share.sh              # zip for a friend
```

`sdkconfig` is generated: change `sdkconfig.defaults`, then delete `sdkconfig` and rebuild.

## Rules

1. Update by writing **only 0x20000**. Never erase the flash or write 0x9000: it holds the pairing keys and settings.
2. Opening the serial port **restarts the watch**. On USB it charges, so battery figures need the cable out.
3. No unexpected sound, ever. Vibration only.
4. Battery first: no periodic work with the screen off, no animation on a face. Measure, do not guess (method in SPECS).
5. Never switch off DCDC3: it powers the processor.
6. LVGL and I2C to the sensors belong to the app task. Other tasks post an event (`app_events.h`).
7. Text on screen: at least 14 px, 20 px for names. The user wants large, readable text and muted colours.
8. Keep secrets and personal data out of the repo: no flash dumps, addresses, names or phone data.
9. Private repo. Do not publish it, and do not open issues or pull requests at the original project.
10. Say what was tested on the watch and what was not.

## Where things are

| To change | File |
|---|---|
| Fixed settings of the watch | `main/profile.h` (raise `PROFILE_REV`) |
| Phone messages | `main/gadgetbridge.c`; parsing in `gb_parse.c`, `gb_notif.c`; steps in `gb_steps.h` |
| A watch face | `main/face_*.c`; register it in `ui.c` (enum, `apply_face`, time, status, `FACE_ORDER`, `FACE_NAMES`), `settings.c` (upper limit), `CMakeLists.txt` |
| Apps | `main/app_*.c`, `main/apps.c`; see `docs/en/apps-and-i18n.md` |
| Power rails, sleep | `axp202.c`, `power.c`, `display.c` |
| Steps, raise to wake | `motion.c` |
| Pins | `board.h` |
| Texts | French is the key: `_("...")`, English in `i18n.c`, Dutch in `i18n_nl.c`; `host_tests/check_i18n.py` checks both |

Comments: older ones are French, new ones English. Upstream README: `docs/upstream/`.
Git remote `upstream` (armSeb) is for reading only.
