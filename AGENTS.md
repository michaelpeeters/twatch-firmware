# Guide for AI assistants

For any assistant: Gemini, Claude, ChatGPT/Codex, Copilot, Cursor or another. This is the only guide;
`GEMINI.md` and `CLAUDE.md` just point here, so change this file and not those.

- **You can run commands** (a command-line or editor assistant): work from the repository root. In the
  shared zip the source is in `source/`, and the ready firmware is next to this file.
- **You can only chat** (browser or phone app): give the person one command at a time, ask for the output,
  and check it before the next step. Ask for `README.md` and, for changes, `docs/SPECS.md` and the source file
  concerned. Do not guess file contents you have not seen.

Firmware for one watch model: LilyGo **T-Watch 2020 V3**, used with an Android phone and the
Gadgetbridge app. C, ESP-IDF 5.5.6, LVGL 9.2.2, NimBLE. No Arduino.

**Which document counts:** this file, `README.md`, `docs/SPECS.md` and `docs/gadgetbridge.md` describe
this version. `docs/en/`, `docs/fr/` and `docs/upstream/` come from the original project (V1 watch,
iPhone). They still explain the structure well, but where they differ, this version's files and the code win.

## First find out what the person wants

- **Use it on their own watch, first time:** follow *Install* in `README.md`. Before writing anything:
  1. Let them confirm it is a **V3** (box, order or label). `esptool` sees the same chip in a V1, so it cannot tell.
  2. Make the backup from the README and check that the file is exactly 16,777,216 bytes.
  3. Tell them a first install erases the watch, and wait for their yes.
- **Update a watch that already runs this firmware:** three ways, all in *Update later* in `README.md`; pairing and settings stay.
  No computer at hand: *Check GitHub* (from 3.9, needs the home Wi-Fi on the watch) or *By phone*. With the source: write only the app (below).
  Ask which version is on the watch first (*Settings › About*).
- **Put their Wi-Fi on the watch:** let them follow *Store your home Wi-Fi* in `README.md` and type the password themselves on the watch's page.
  Never ask for the password in the chat, and never put it in a file, a command or a commit. Say that it is stored without encryption.
- **Ask how the watch works:** answer from *Use*, *Quiet mode*, *Alarm* and *If something is wrong* in `README.md`, and
  `docs/gadgetbridge.md` for the phone. Name the gesture as well as the screen: "swipe down on the watch face, then
  tap the moon", not just "quick settings". Use the words on the screen: Quiet mode, Torch, Now playing, 10 more min, I'm up.
- **Change something:** set up the build, change, test, update.

The ready-made firmware is not among the source files. It is on the Releases page of the repository
(`gh release download -R michaelpeeters/twatch-firmware`, or the browser), in the shared zip, or you build it.

## Set up the build (once)

```bash
git clone -b v5.5.6 --recursive https://github.com/espressif/esp-idf.git ~/esp/esp-idf
cd ~/esp/esp-idf && ./install.sh esp32       # Windows: install.bat esp32
```

Exactly 5.5.6: older versions lose the Bluetooth link. The host tests need gcc and Python 3
(Linux, macOS or WSL); on ESP-IDF's shell cJSON is found by itself, otherwise install `libcjson-dev`.

## Commands

Run from the repository root, after `. ~/esp/esp-idf/export.sh` (Windows: `export.bat`) in the same shell.

```bash
idf.py build                       # first time takes several minutes
idf.py reconfigure build           # after adding or removing a .c file
host_tests/run.sh                  # must pass; no watch needed
tools/build-variant.sh test        # version controlled over USB; then tools/watch_test.py, see docs/testing.md
tools/build-variant.sh iphone      # trial for the iPhone, see docs/iphone.md
idf.py -p PORT app-flash           # update: writes the app only, at 0x20000
idf.py -p PORT flash               # first install without the zip; keeps old data at 0x9000, see below
idf.py -p PORT monitor             # log; opening it restarts the watch
tools/make-share.sh                # zip with firmware, docs and source, after build and commit
```

`PORT` is for example `/dev/ttyACM0`, `/dev/cu.usbmodem...` or `COM5`. For a first install after other
firmware, also run `idf.py -p PORT erase-flash` first, so no foreign settings remain: only with a backup.

`sdkconfig` is generated: change `sdkconfig.defaults`, delete `sdkconfig`, rebuild.
The board, phone type and app set are chosen there (`CONFIG_TW_...`).

## Rules

1. On a watch in use, never erase the flash and never write 0x9000 to 0xEFFF: pairing keys and settings are there.
2. No unexpected sound, ever. Vibration only.
3. Battery first. Measure, do not guess; the method is in SPECS, and so is what was tried without gain.
   - Screen off: no new periodic work. The only frequent one is the raise to wake check (`wrist_tilt.h`, 5 to 10 times a second).
   - Screen on: no animation on a face, except the two small ones the owner asked for (`beat_cb` in `face_retro.c`,
     3 ms a second).
4. Never switch off DCDC3 on the power chip: it feeds the processor.
5. LVGL and the sensors belong to the app task. Other tasks and interrupts post an event (`app_events.h`).
6. Text on screen: at least 14 px, 20 px for names; muted colours. The owner asked for both.
7. Every text on screen in three languages (see the table). Every pure calculation gets a host test.
8. No secrets or personal data in the repository: no flash dumps, device addresses, names or phone data.
   A dump of a used watch contains its Bluetooth keys.
9. This repository is public: everything pushed is visible to everyone, for good. Do not open issues or pull requests at the original
   project (armSeb) unless the owner asks for that one.
10. If you are not working for the owner: use your own branch and a pull request, do not push to `v3-gadgetbridge`.
11. Never put the test build in a release: it can be operated over USB. Say plainly what was tested on a watch and what only on a PC. "It builds" is not "it works".

## Where things are

| To change | File |
|---|---|
| Fixed settings (the owner's taste; change them for yourself) | `main/profile.h`, then raise `PROFILE_REV` |
| Location for sunrise, the Sky and Earth faces | `place_now()` in `main/daylight.h`, always through `settings_place()`: the place from the phone, else Brussels shifted with the time zone. Asked only by hand (`gb_place_ask()` in `gadgetbridge.c`), rounded to 0.1 degree, never logged on the watch |
| Sun, moon and planets | `main/sky_calc.h`; drawn in `face_scene.c` (Sky, Planets, Nixie), which paints a full picture in 0.1 to 0.4 s, so only when something changed |
| Supply voltage | `axp_set_vdd()` in `main/axp202.c`: 3.0 V with the screen off, 3.3 V with it on and during an update. Not lower: the flash needs 2.7 V and the radio peaks pull it down |
| Phone messages | `main/gadgetbridge.c`; parsing in `gb_parse.c`, `gb_notif.c`; steps in `gb_steps.h` |
| A watch face | `main/face_*.c`; copy `face_console.c` and follow *Add a face* |
| Apps | `main/app_*.c`, `main/apps.c`; see `docs/en/apps-and-i18n.md` |
| Menus and screens | `main/ui.c`; building blocks in `ui_kit.h` |
| Power rails, sleep, backlight | `main/axp202.c`, `power.c`, `display.c` |
| Alarms, summer time | `main/alarm_calc.h` (arithmetic), `alarm.c` (ringing), `app_alarm.c` (screens) |
| Quiet mode | `ui_set_quiet()` in `main/ui.c`; the setting is still called `dnd`. By hand only (owner's choice); only power saving at a low battery starts it by itself. Quiet always means Bluetooth off: whatever switches Bluetooth on by hand must end it |
| Raise to wake, steps | `main/wrist_tilt.h` (detection and sensitivity, from recorded movements: see SPECS "Raise to wake, recorded" before changing a number), `motion.c` (asleep or not, count per hour) |
| Smileys | `main/emoji_text.c` (text to character), `emoji_font.c` (drawing), `emoji_data.c` (made by `tools/gen_emoji.py`) |
| Update by phone, and the page to store the Wi-Fi | `main/ota.c`; the web page is in the source as strings, so run its script once after a change. Android opens it as a sign-in page (`probe_android`); that window cannot choose files |
| Update from GitHub | `main/ota_online.c` (task: network, version, download), `gh_release.h` (names and comparison), `wifi_sta.c` (network), buttons in `ui.c` (`gh_...`). It depends on the tag `t-watch-<version>` and the file name `twatch2020v3-<x.y>-update.bin`: do not change either, or older watches find nothing. The iPhone build looks for `…-iphone-update.bin` |
| Commands of the test build | `main/remote_test.c`, `tools/watchctl.py`; the suite is `tools/watch_test.py`. Add a check there with a new screen, face or app |
| Power saving | `main/saver.h` (when it starts), `ui_on_power()` in `ui.c`. It is quiet mode with the setting `saver`: the charger ends it. It starts by itself at 15 %, once per discharge, and always shows a message with *Cancel* (owner's choice) |
| Automatic brightness | `main/daylight.h`, `display_level()` in `display.c` |
| Pins | `main/board.h` |
| Texts | French is the key: `_("...")`. English in `main/i18n.c`, Dutch in `main/i18n_nl.c`; `host_tests/check_i18n.py` checks both |

### Add a face

1. `main/face_x.c/.h` with `create`, `set_time`, `set_status`; redraw only when a value changes.
2. `main/ui.c`: the `FACE_` enum, `watch_update_time`, `apply_face`, `watch_refresh_status`, `FACE_N`,
   `FACE_ORDER`, `FACE_NAMES`, and the pointer reset in `relang_async`. The picker shows rows of three:
   keep `FACE_N` a multiple of three. A simple face can also be one more kind in `face_retro.c`.
3. `main/settings.c`: raise the upper limit for `"face"`, or the choice is lost at restart.
4. Look at the extremes in all three languages: 0:00, 6:05, 20:08, day 31, `MER 20 AOÛT`, 99999 steps, 100 % while charging,
   100 messages, and the *Quiet* badge on top.
5. `main/CMakeLists.txt`: add it to the list with strict warnings, then `idf.py reconfigure build`.

## If something fails

| Symptom | Cause |
|---|---|
| Black screen but it vibrates | Probably a V1, or `CONFIG_TW_BOARD_V3` is missing: old `sdkconfig`, delete it |
| Pairing never completes | Not ESP-IDF 5.5.6; the boot log must show controller `[919c7f4]` |
| No connection after a flash | Tap the watch's card in Gadgetbridge; by itself it takes up to 2 minutes |
| Nothing arrives and the face shows a moon badge | Quiet mode, not a fault: tap the badge |
| Notification missing | Look in the phone's log (`adb logcat`, `NotificationListener`): Gadgetbridge says why it holds one back |
| Watch keeps restarting | Read the log; a crash dump is kept in flash (`idf.py coredump-info`) |

Comments: older ones are French, new ones English. If there is a git remote `upstream` (armSeb), it is for reading only.

## Checks and releases

GitHub runs the host tests and a full build on every push and pull request (`.github/workflows/build.yml`).
Dependabot proposes new versions of the build tools once a month. ESP-IDF and LVGL are fixed on purpose: do not raise them without
a test of the Bluetooth link on a watch.

To make a release (owner): raise `PROJECT_VER`, add a section to `CHANGELOG.md` and the version in `docs/SPECS.md`, push, wait for the
build, then push the tag `t-watch-<PROJECT_VER>`. GitHub builds the files and makes a **draft** release with the changelog section as text.
Run `tools/watch_test.py` with a test build, install the draft's `-update.bin` on a watch, then publish: `gh release edit t-watch-<version> --draft=false --latest`.
