# Testing on a real watch

Three levels, from fast to real:

1. `host_tests/run.sh`: calculations and translations on a PC, no watch. Must pass before every push; GitHub runs it too.
2. **The test build and `tools/watch_test.py`**: drives a real watch over USB, about five minutes. Before every release, and after
   a change to screens, faces, apps or power.
3. By hand: what a script cannot judge (below).

## The test build

The same firmware plus commands over USB: open a screen, touch, read the texts, pretend the battery is at 14 %. It is
**not in the releases**: anyone with a cable could operate the watch and read the password of its update network.
Settings and pairing stay as they are, and a normal build replaces it again.

```bash
tools/build-variant.sh test
esptool --chip esp32 -p PORT --baud 921600 write-flash 0x20000 build-test/twatch.bin
pip install -r tools/requirements.txt pyserial pillow
```

A watch that was updated over Wi-Fi may run from the second place in memory and would ignore this file. If the log or
`watchctl.py state` still shows the old version, point it back to the first one (this does not touch settings or pairing):
`esptool --chip esp32 -p PORT erase-region 0x10000 0x2000`

## The suite

```bash
tools/watch_test.py                       # everything
tools/watch_test.py faces quiet           # some parts
tools/watch_test.py pictures=/tmp/shots   # only pictures, of every screen and face
tools/watch_test.py update-github         # replaces the test build by the latest release
```

| Part | Checks |
|---|---|
| `screens` | every screen in three languages: no text cut off, no missing characters |
| `faces` | every face at midnight, 20:08 on the 31st and 6:05 on the 1st |
| `apps` | open and close every app twice: memory comes back |
| `input` | swipes and touches lead where they should, also the first touch after raising the wrist |
| `quiet` | quiet mode turns Bluetooth off, and on again |
| `saver` | starts at 15 % with a message, not on the charger, and Cancel holds until the next charge |
| `update-github` | finds, downloads and installs the latest release; it starts and is kept after 30 seconds |

At the end the face and language are what they were. A failed line says what and where. For
`update-github` the watch needs a stored Wi-Fi and must be older than the latest release: build with
`TW_TEST_VERSION=0.33.1-v3.0 tools/build-variant.sh test` and it says it is.

## One command at a time

`tools/watchctl.py` sends commands and prints the answers; `PORT` is in `WATCH_PORT` (default `/dev/ttyACM0`).

```bash
tools/watchctl.py state                       # version, slot, Bluetooth, battery, memory
tools/watchctl.py "screen 13" texts           # open Update and read it
tools/watchctl.py "press By phone" ap         # start the update network; its name and password
tools/watchctl.py "battery 14"                # pretend; "battery -1" ends it
tools/watchctl.py glance "hold 120 120"       # as after raising the wrist, then a long press
tools/watchctl.py sleep "amps 20"             # measure the USB current for 20 s (charger off); then "amps?", in µA
tools/watchctl.py shot=/tmp/screen.png        # picture of the screen
```

All commands are in `remote_test_run()` in `main/remote_test.c`. `wifi` reads the name and password from standard input, so they
do not end up in the shell history: never write them in a script.

## By hand before a release

- A message, a call and a smiley arrive, with vibration and without any sound.
- Raise to wake, in daylight and in the dark.
- *Now playing*: pause and next.
- *Settings › Display › Location* gives a place, and the phone's GPS stops.
- An alarm in quiet mode.
- After a change to power: a night on the wrist, and compare *Settings › Battery* with the table in the README.
