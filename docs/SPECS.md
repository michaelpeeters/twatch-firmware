# Specifications

State: version `0.33.1-v3.11`, 2026-12-31. "Measured" means on one real V3; "estimated" is marked.

## Hardware (T-Watch 2020 V3)

| Part | Chip | Connection |
|---|---|---|
| Processor | ESP32-D0WD rev 3, 2 cores, up to 240 MHz | |
| Memory | 16 MB flash, 8 MB PSRAM (4 MB mapped) | |
| Screen | ST7789, 240 x 240 | SPI: MOSI 19, SCLK 18, CS 5, DC 27; backlight PWM **15** (V1: 12) |
| Touch | FT6336 | I2C1: SDA 23, SCL 32; INT 38; **reset 14** (V3 only) |
| Power | AXP202 at 0x35 | I2C0: SDA 21, SCL 22; INT 35 |
| Clock | PCF8563 at 0x51, keeps UTC | I2C0; INT 37 |
| Motion | BMA423 at 0x19 | I2C0; INT1 39 |
| Motor | on/off | GPIO 4 |
| Infrared | LED, send only | GPIO 13 |
| Audio | MAX98357 amplifier, PDM microphone | not used: amplifier supply off, microphone without clock |
| Battery | 380 mAh nominal | real capacity learned by the gauge (`gauge.h`); about 155 mAh on the measured watch |

Power rails on V3: DCDC3 = 3.3 V for everything (never switch off); LDO2 = backlight LED only;
LDO4 = audio amplifier only; LDO3, DCDC2, EXTEN unused. This differs from V1.

## Software

ESP-IDF 5.5.6 (this exact version, older Bluetooth controllers lose the link), LVGL 9.2.2, NimBLE.
Build switches in `sdkconfig.defaults`: `CONFIG_TW_BOARD_V3`, `CONFIG_TW_PHONE_ANDROID`,
`CONFIG_TW_APPS_ESSENTIAL`.

| Flash offset | Content |
|---|---|
| 0x1000 / 0x8000 | bootloader / partition table |
| 0x9000 (24 KB) | settings, **Bluetooth pairing keys**, battery gauge. Never write here when updating |
| 0x10000 | which app slot starts |
| 0x20000 / 0x320000 | app slots, 3 MB each (the app is about 2.5 MB, of which 0.4 MB smileys) |
| 0x620000 | crash dump |

## Fixed settings: `main/profile.h`

| Setting | Value | Note |
|---|---|---|
| Sound | off | the speaker never gets power |
| Vibration | on | |
| Notification lights the screen | on | |
| Step counter | on | |
| Raise to wake | on, medium sensitivity | the watch is still, within 40 degrees of the reading position, and was at least 28 degrees further from it a moment ago; within 20 degrees, 17 is enough (from a desk). Asleep: 45 degrees or more, ending within 25. Asleep = 23:00 to 7:00, under 20 steps in 20 minutes, arm moving less than 15 % of the time. Checked 10 times a second, 5 at rest, also with the screen on; not in quiet mode |
| Glance | 4 s | raise to wake; same brightness as the normal screen |
| Double tap to wake | off | lets the touch chip hibernate |
| Screen timeout | 8 s | |
| Automatic brightness | off | not in the profile; slider = night level, day = 35 % closer to the maximum, by the position of the sun in Brussels |
| Face | Console | |

Applied once per `PROFILE_REV`; changes made on the watch are kept until that number goes up.
Language, brightness and time zone are not part of it.

## Phone protocol

Bluetooth LE, static random address, name `Bangle.js T-Watch`, Nordic UART service
(`6e400001-b5a3-f393-e0a9-e50e24dcca9e`). Pairing: LE Secure Connections with a 6-digit code; the
service refuses unpaired phones. One phone at a time.

Phone to watch, one line each: `setTime(...)` and `GB({...})`. Gadgetbridge sends Espruino code, not strict JSON;
`main/gb_parse.c` reads it. Used: `notify`, `notify-`, `call`, `find`, `musicinfo`, `musicstate`, `audio`,
`actfetch`, `alarm`. Everything else is ignored.

Watch to phone, JSON lines: `ver`, `status` (battery), `act` (steps since the last report),
`music`, `call`, `notify` (dismiss).

Good to know:
- Gadgetbridge sends title and play state only when they change, so the watch keeps them over a reconnect.
- After a broken link Gadgetbridge waits 64 s or more; tapping the card reconnects at once.
- Link when idle: about 225 ms interval, latency 4 (one contact per 1.1 s), requested 15 s after connecting.

## Updates

| Way | Connection | How |
|---|---|---|
| GitHub | the watch joins a stored 2.4 GHz WPA2 network | The address `/releases/latest` sends it on to the tag `t-watch-<version>`. Newer than its own: after a yes it downloads `twatch2020v3-<x.y>-update.bin`. TLS, checked with ESP-IDF's root certificates. No account, no key, nothing sent but the request |
| Phone | the watch is an access point, `T-Watch-OTA`, WPA2, own 8-digit password, `http://192.168.4.1` | Bluetooth off. Ends by itself after 5 minutes without use. Android's internet test is sent to the page, so it opens as a sign-in page, over this Wi-Fi even with mobile data and a VPN on. Lists the networks the watch sees |
| USB | esptool | writes 0x20000 |

Measured on a watch: 2.6 MB from GitHub in about 75 s, by phone in 52 s; lowest free internal memory 30 KB.

Each file must be an ESP32 image of the project `twatch`, complete (SHA-256), and for GitHub in the version that was asked for. It goes to the app slot
that is not in use. The new version must run for 30 s, otherwise the boot loader returns to the old one. The images are not signed.

Wi-Fi names and passwords are in NVS (namespace `webrx`, `s0`-`s2` and `p0`-`p2`), not encrypted, like the Bluetooth keys.

## Power

Measured 2026-12-29, screen off, phone connected. The USB figures are the current taken from USB
(5 V) with charging off, 6.4 s per step and 3 to 4 repeats. They are good for comparing options.
Battery current is expected to be a little higher, since the battery voltage is lower.

| Condition | Mean | Idle floor |
|---|---|---|
| Before: touch chip in monitor mode, LDO2 on | 9.1 mA | 5.3 mA |
| Touch chip hibernating | 8.0 mA | 4.7 mA |
| Same, and LDO2 off (**current firmware**) | 7.4 mA | 3.8 mA |
| Bluetooth off (one reading) | 1.8 mA | |

On battery, previous version, 1 h 55 min connected with about 3 min of screen: 18.9 mAh, 9.9 mA average.
v3.3 on battery, 4 h 53 min worn normally with 36 min of screen: 51.7 mAh, 10.6 mA average, 9.7 mA with the
screen off, 100 to 87 %. The previous version
used 10.1 mA with the screen off: most of the saving measured on USB does not show on battery.

**Longest run, v3.5, night of 2026-12-29 to 30:** 13 h 51 min connected, quiet mode off, 45 min of screen: 144.9 mAh,
10.5 mA average, 9.5 mA with the screen off. The voltage ended at 3.64 V, about 7 % on the curve in `power.c`, so this
battery holds roughly 155 mAh instead of 380 and lasts about 15 h. The "36 h" given earlier assumed 380 mAh.
Calculated for the same battery with 9 h of quiet mode: about 22 h.

Why Bluetooth dominates: the ESP32 can only light-sleep with Bluetooth on if it has a separate
32 kHz crystal. This board uses those pins for other things, so the main crystal keeps running.
No setting changes that; only switching Bluetooth off does.

Tried on 2026-12-29, 5 rounds of 7 s each, mean on USB with a noise of about 0.3 mA: raise to wake off 8.4 mA,
5 per second 8.4, 10 per second 8.0; signal +3 dBm instead of +9: 8.6; link interval 450 ms instead of 225 (3 rounds):
8.8. None of them saves anything measurable, so they stay as they were. (All a little higher than the table above
because this test read the sensor bus more often.)

**Lower supply voltage, v3.10 (current firmware).** The processor and flash run at 3.0 V (DCDC3) while the screen is off, 3.3 V while it is on or during an
update. On USB, screen off, connected, taking turns: 6.4 mA at 3.3 V and 5.7 mA at 3.0 V, 29 readings in two rounds (6.41 to 6.00 and 6.50 to 5.30), so about
10 %. On battery: see below. The idea comes from [My-TTGO-Watch](https://github.com/sharandac/My-TTGO-Watch), which does the same in standby.

**v3.10, night of 2026-12-30 to 31:** 14 h 8 min connected, quiet mode off, 100 to 15 % (3.71 V): 132.9 mAh, 9.4 mA average,
8.0 mA with the screen off (v3.5: 9.5), so the 3.0 V helps on battery too. The screen was on for 84 min, 22 mA, partly lit by
small movements in bed: v3.11 is stricter at night. With 45 min of screen the same battery would last about an hour longer (calculated).

What others report: Espressif measures 14.1 mA for the ESP32 with Bluetooth in modem sleep and 1.9 mA in light sleep, the latter only with a 32 kHz crystal
([example](https://github.com/espressif/esp-idf/tree/v5.5.6/examples/bluetooth/nimble/power_save)). So this board is already near the best it can do
with Bluetooth on; a new battery gains more than any change here.

Animations on two faces, screen on only, drawing time on the watch: Arcade 2.8 ms once a second, Basic 1.7 ms
twice a second. Under 0.4 % of the processor time; the effect on the battery was not measured. A full redraw of a face takes about 25 ms.

Quiet mode (Bluetooth and raise to wake off): 2.5 mA in the same kind of test, about a third of connected.

To repeat the measurement: AXP202 register 0x33 bit 7 = 0 (charger off), 0x82 = 0xCC (USB current ADC on),
read 0x5C/0x5D at 0.375 mA per step. Use the median or a trimmed mean, since radio peaks hide small changes.
Set 0x33 bit 7 back to 1 afterwards.

## Raise to wake, recorded

Axes of the sensor on a V3, raw values, 1024 = 1 g: screen up z = -1000; arm hanging, left wrist x = +950, y = +300 to 400. Reading the time, five
raises: x = -200 to -530, y = +230 to +350, z = -870 to -970, so 5 to 15 degrees from the reading position in `wrist_tilt.h`. A new recording: test build,
`tools/watchctl.py "move 60" log=60`, lines `@M ms x y z screen`.

What lit the screen is counted per hour of the day for the last 24 h: NVS namespace `motion`, key `wakes`, 24 bytes raise to wake and then 24 bytes button
(the button may mean a missed raise). Reading a copy of 0x9000 is harmless, but it contains the Bluetooth keys: delete it afterwards.

## Not verified yet

Raise to wake and step accuracy over a longer time on a wrist, the stricter raise to wake during sleep, the iPhone build, a whole night with quiet mode and an alarm, alarms set in
Gadgetbridge, switching Bluetooth on to end quiet mode, TV remote range (TV off worked on one TV), next/previous and volume, real incoming calls (simulated ones work).
