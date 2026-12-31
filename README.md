<img src="docs/img/icon.svg" alt="" width="96" align="right">

# T-Watch 2020 V3 firmware for Android

[![build](https://github.com/michaelpeeters/twatch-firmware/actions/workflows/build.yml/badge.svg)](https://github.com/michaelpeeters/twatch-firmware/actions/workflows/build.yml)
[![release](https://img.shields.io/github/v/release/michaelpeeters/twatch-firmware)](https://github.com/michaelpeeters/twatch-firmware/releases/latest)
[![licence: MIT](https://img.shields.io/badge/licence-MIT-blue)](LICENSE)

A calm, everyday firmware for the **[LilyGo T-Watch 2020 V3](https://lilygo.cc/en-us/products/t-watch-2020-v3)**. It works with
**[Gadgetbridge](https://gadgetbridge.org)** on Android: notifications, calls, music and podcast
control, correct time, steps. No cloud, no account, no sound: it only vibrates.

![The fifteen watch faces](docs/img/faces-all.png)

*Pictures are drawn on a PC by the watch's own code, with sample data; the last three come from a watch.*

> A hobby project, shared as it is. Based on [armSeb/twatch-idf](https://github.com/armSeb/twatch-idf)
> (MIT), which is made for the V1 and the iPhone and did most of the hard work; its own README is in
> [docs/upstream](docs/upstream/README.md). Please report problems with this version here, not there.

## What it does

| | |
|---|---|
| **Notifications** | Vibrates and lights the screen. Dismissing on the watch dismisses on the phone. Smileys are shown in colour. |
| **Calls** | Shows who is calling; accept or reject from the watch. |
| **Music and podcasts** | Play/pause, previous/next, volume (tested with AntennaPod: play/pause). |
| **Time** | Set by the phone, summer time included; kept by the watch's own clock chip. |
| **Steps** | Counted by the motion sensor, sent to Gadgetbridge every 10 minutes. |
| **Alarm** | Wakes you by vibration, also in quiet mode. See [Alarm](#alarm). |
| **Quiet mode** | For the night or a meeting: no alerts, and it saves battery. Only by hand, never by itself. See [Quiet mode](#quiet-mode). |
| **Power saving** | Starts by itself at 15 %, not on the charger. See [Power saving](#power-saving). |
| **Updates** | Straight from GitHub over your Wi-Fi, by phone, or by USB. See [Update later](#update-later). |
| **Raise to wake** | Lift your wrist: the screen lights for 4 seconds. Touch it to keep it on. Looking again restarts the 4 seconds. Between 23:00 and 7:00, while you are not walking about, only a clear raise counts, such as from an arm lying beside you. Lying on your back with the watch above your face does not light it: use the button. Works on both wrists. Off in quiet mode. |
| **Faces** | Console, Earth (live day and night), Words, Digital, Retro, Pub, and six from around 1980: LCD, Teletext, Radio, Arcade, Flip, Basic. Hold a finger on the face to choose. And three to look at: Sky (sun and moon where they are now), Planets (the solar system today, see [below](#the-planets-face)) and Nixie (number tubes). On Arcade one invader lights up per message and the four shields are the battery; on Radio the needle shows your steps, up to 10,000. |
| **Languages** | English, French, Dutch. |
| **Apps** | Stopwatch, Timer, Alarm, Steps, Torch, Wi-Fi analyzer, TV remote (infrared; Samsung, Sony and Philips ready to use, others under ≡), TV off (tries the power code of most brands). Infrared goes out just below the screen: keep your hand clear of it. |

![Large text in the apps list and settings](docs/img/apps-large.png)

## Is this for my watch?

Only for the **T-Watch 2020 V3**. A V1 needs the [original project](https://github.com/armSeb/twatch-idf);
the V2, S3 and Ultra are not supported. On a V1 this build gives a black screen, because the
backlight is wired differently.

## Install

You need the watch, its USB cable and a computer with [Python](https://www.python.org/downloads/)
(on Windows, tick *Add Python to PATH* while installing).

**0. Download** `twatch2020v3-<version>-first-install.bin` from the
[latest release](https://github.com/michaelpeeters/twatch-firmware/releases/latest) (log in to GitHub first), or use
the one in the shared zip. Open a terminal in the folder where you saved it, and connect the watch by USB.

In the commands, replace `<version>` by the one in the file name, for example `3.8`. In release 3.7 and older the files are called
`twatch-v3-full.bin` (first install) and `twatch-v3-app.bin` (update).

**1. Get the tool**

```bash
pip install esptool
```

**2. Make a copy of what is on the watch now** (about 3 minutes), so you can go back. Keep the file private: it
can contain Bluetooth keys.

```bash
esptool --chip esp32 --baud 921600 read-flash 0x0 0x1000000 my-watch-backup.bin
```

**3. Install.** This removes the current firmware, its settings and its pairing.

```bash
esptool --chip esp32 --baud 921600 write-flash 0x0 twatch2020v3-<version>-first-install.bin
```

The watch restarts by itself and shows the Console face. Next: [pair it with the phone](#pair-with-the-phone).

To go back: the same command with `my-watch-backup.bin`.

- The port is not found: add `--port COM5` (Windows), `--port /dev/ttyACM0` (Linux) or
  `--port /dev/cu.usbmodem...` (Mac).
- Linux says *permission denied*: add yourself to the `dialout` group (`uucp` on Arch/Manjaro)
  and log in again.
- `esptool` is not found: use `python -m esptool` instead.

### Install from the browser instead

No Python needed. In Chrome or Edge (one user did it in Firefox), open [ESP Web Tool](https://esptool.spacehuhn.com).
It is free and [open source](https://github.com/SpacehuhnTech/espwebtool), uses the flashing code of the chip's maker, and writes over USB
straight from the browser. Connect, choose the file, put the address in the box and press *Program*:

| You want | File | Address (`0x`) |
|---|---|---|
| First install; removes settings and pairing | `twatch2020v3-<version>-first-install.bin` | `0` |
| Update; keeps settings and pairing | `twatch2020v3-<version>-update.bin` | `20000` |

The address matters: `twatch2020v3-<version>-update.bin` at `0` gives a watch that does not start (repair: `twatch2020v3-<version>-first-install.bin` at `0`).
Make the backup of step 2 first; the site has a *Backup* button too. Its *Terminal* button only shows
the watch's log, for finding faults; you do not need it.

### Update later

Settings and pairing are kept. The watch never looks for updates by itself, because that would cost battery. Choose one way:

| Way | You need | From version |
|---|---|---|
| **1. Straight from GitHub** | your home Wi-Fi stored on the watch, once | 3.9 |
| **2. By phone, over Wi-Fi** | the file, on a phone or computer | 3.7 |
| **3. By USB** | the file, the cable and a computer | any |

The file is `twatch2020v3-<version>-update.bin` from the
[latest release](https://github.com/michaelpeeters/twatch-firmware/releases/latest). The watch shows a QR code to it under *Settings › Update*.

**1. Straight from GitHub.** On the watch: swipe left › *Settings › Update › Check GitHub*. If there is a newer version, tap
*Install*. It downloads, checks the file and restarts, in a few minutes.

**2. By phone.**

1. Download the file on the phone.
2. On the watch: *Settings › Update › By phone*. The watch makes its own Wi-Fi network, `T-Watch-OTA`. Scan the QR code on the
   watch with the phone's camera to connect, or scroll down for the password.
3. Android shows *Sign in to a Wi-Fi network*: open it. That window cannot choose files, so tap **⋮** at the top and
   *Use this network as is*. On a computer or iPhone, skip this step.
4. Open `http://192.168.4.1` in the browser, choose the file and press *Send*. It takes about a minute.

Page stays empty? The phone is using mobile data or a VPN: do step 3, or switch those off for a moment (always needed while the watch
still has 3.8 or older).

**3. By USB.** The browser method above, or
`esptool --chip esp32 --baud 921600 write-flash 0x20000 twatch2020v3-<version>-update.bin`

The new version goes next to the old one. If it does not start properly, the watch returns to the old one by itself; you can also
go back by hand with the button at the bottom of *Settings › Update*. Below 30 % battery the watch asks for the charger first.

### Store your home Wi-Fi (for way 1)

1. On the watch: *Settings › Update › By phone*. Scan the QR code with your phone's camera and connect.
2. Android shows *Sign in to a Wi-Fi network*: open it. Otherwise open `http://192.168.4.1` in the browser.
3. Tap your network in the list the watch has found, type its password and press *Save*. The watch restarts.

The phone cannot pass its own Wi-Fi password on: Android does not give it to apps, and Gadgetbridge has no function for it.

- The watch only knows 2.4 GHz networks, with WPA2 (not WPA3 only).
- It remembers three networks; the last one saved is tried first. Save the same name again to change its password.
- **The password is stored on the watch without encryption.** Someone with your watch and a USB cable can read it. Use a guest
  network if you have one, or use way 2 or 3, which store nothing.
- Wi-Fi is only on while you check or update.

### Or let an AI assistant help

Any assistant works; the instructions for it are in [AGENTS.md](AGENTS.md).

| You use | Do this |
|---|---|
| A tool on your computer (Gemini CLI, Claude Code, Codex, Cursor, Copilot...) | Open this folder in it and ask: *"Read AGENTS.md and help me install this on my T-Watch 2020 V3."* |
| Gemini, ChatGPT or Claude in the browser | Upload `AGENTS.md`, `README.md` and `docs/SPECS.md` and ask the same. It tells you what to type; you paste back what you see. |

## Pair with the phone

1. Install Gadgetbridge (from F-Droid) and allow what it asks for.
2. Watch: swipe left › **Settings › Bluetooth › Pair a phone**. The QR code there opens this page on your phone.
3. Gadgetbridge: **+**, choose **Bangle.js T-Watch**, type the 6-digit code shown on the watch.
4. Follow the short [phone checklist](docs/gadgetbridge.md): which apps may send notifications, and
   which Gadgetbridge items to hide because the watch has no such sensor (heart rate, sleep).

**iPhone:** there is a [trial version](docs/iphone.md), not tried with a real iPhone.

The watch calls itself "Bangle.js" because that is a watch Gadgetbridge knows how to talk to.

## Use

| Where | Do this | Result |
|---|---|---|
| Watch face | swipe up | Notifications |
| Watch face | swipe down | Quick settings: Bluetooth, quiet mode (moon), torch, now playing, brightness. Swipe up to close |
| Watch face | swipe left | All apps, and Settings |
| Watch face | hold | Choose a watch face |
| Anywhere else | swipe right | Back |
| Button | short press | Screen on, back to the face, or screen off |
| Button | hold 4 s | Power off |

### Quiet mode

- **On:** on the watch face swipe down, then tap the moon tile.
- **What it does:** no notifications or calls, the screen stays dark when you move, Bluetooth is off. The button
  still lights the screen, and alarms still ring. The face shows a badge with a moon and *Quiet*.
- **Off:** tap that badge. Pressing *I'm up* on an alarm, or switching Bluetooth on, ends it too. The phone
  reconnects by itself; tap the watch's card in Gadgetbridge if you do not want to wait.

### The Planets face

The solar system today, seen from above, around the time. From inside to outside: Mercury, Venus, **Earth (blue)**, Mars, Jupiter, Saturn
(with a ring). They all turn anticlockwise; the bright tail shows where a planet has just been. Earth goes round in a year, about 1° a day.
Distances are not to scale. To find planets in the sky, use a star map app on the phone.

### Location

Sunrise, the *Sky* and *Earth* faces and the automatic brightness need to know roughly where you are. By itself the watch only knows the time
zone: it assumes Brussels, and moves along when you travel to another zone. To be exact: *Settings › Display › Location*, one tap. The phone
answers once, usually within seconds, and the watch keeps the place to about 10 km. Do it again after moving far. This needs one setting in
Gadgetbridge: the watch's gear › *Location* › *Use phone GPS data*. It does not use the phone's battery until you tap.
With another time zone than where you tapped, the watch goes back to guessing.

### Power saving

At 15 % the watch switches to power saving by itself, vibrates and says so. Never on the charger.

- **What it does:** Bluetooth and raise to wake go off, so **no notifications**. Time, steps, the button and alarms keep working. The face
  shows *Saving*. The last 15 % then lasts about four times as long: on the measured worn battery roughly 9 hours instead of 2 (calculated).
- **It ends** on the charger. Stopping an alarm does not end it.
- **Not now?** *Cancel* in the message, or tap *Saving* on the face later. It then stays off until the next charge.

### Alarm

- **On the watch:** swipe left, open *Alarm*. **+** and **-** set the hour and the minutes (steps of 5), the large
  button is on/off, and below you choose once, Monday to Friday or every day. The bottom line shows the next alarm.
- **In Gadgetbridge:** the alarm icon on the watch's card, up to ten alarms. The watch keeps them, so they also ring
  without the phone. It only receives changes while connected: set them before you start quiet mode.
- **When it rings:** it vibrates, without sound. *10 more min* repeats it later, and so does the button on the side.
  *I'm up* stops it. Without an answer it stops after 90 seconds and tries twice more, 10 minutes apart.
- It cannot ring when the watch is powered off or the battery is empty. Try it once in the daytime first.

## Battery

It depends mostly on the battery's age. Measured on one watch, connected to the phone:

| Power use (v3.10) | |
|---|---|
| Average in normal wear (14 hours, screen on for 84 minutes) | **9.4 mA** |
| Screen off, phone connected | 8.0 mA |
| Screen on (average) | 22 mA |
| Quiet mode (Bluetooth off; measured on USB) | 2.5 mA |

| How long it lasts | |
|---|---|
| The measured watch: a worn battery, about 155 of 380 mAh left | about **16 hours**: 100 to 15 % took 14 hours |
| A battery that still holds its 380 mAh | about a **day and a half** (calculated) |

The watch learns the real capacity the first time it runs from 100 % to nearly empty;
until then the percentage is too high on a worn battery. Most of the standby current is Bluetooth, a
limit of this chip on this board. What helps: quiet mode at night (about a third of the normal standby
current), fewer notifications that light the screen, lower brightness. The choice of face makes no real difference. Figures: [docs/SPECS.md](docs/SPECS.md#power).

## If something is wrong

| Problem | Try |
|---|---|
| "Waiting for reconnect" | Tap the watch's card in Gadgetbridge. After a watch restart it can take 2 minutes by itself. |
| No notifications | The app must be allowed in Gadgetbridge. While the phone's screen is on, "…also when screen is on" must be enabled too. |
| No notifications, and a moon badge on the face | Quiet mode is on: tap the badge. |
| Battery drops suddenly, or is empty while it showed 50 % | It has not learned the real capacity yet: charge to 100 %, then wear it until it is nearly empty, once. |
| The screen lights up too easily | Settings › Motion: sensitivity low, or quiet mode at night. |
| Too bright at night, even at the lowest | Settings › Display: slider fully left, and Auto on: the slider is then the night level. |
| *No Wi-Fi stored* at Check GitHub | [Store your home Wi-Fi](#store-your-home-wi-fi-for-way-1) first. |
| *No known network in range*, or the password is rejected | The network must have 2.4 GHz and WPA2. Save name and password again; capitals count. |
| *Could not reach GitHub* | Is there internet on that network? Networks with a login page do not work. Otherwise update by phone or USB. |
| The page on `http://192.168.4.1` stays empty | The phone uses mobile data or a VPN: open *Sign in to a Wi-Fi network*, or see [By phone](#update-later). |
| `T-Watch-OTA` is not in the phone's list | It only exists while the watch shows the password. |
| Music controls do nothing | Turn on "Media notifications ignore app list" in Gadgetbridge. |
| No song title | It appears at the next track: Gadgetbridge only sends changes. |
| Steps stay at 0 in Gadgetbridge | Check Settings › Motion › Step counter, then press Synchronise. |

## Documentation

- [docs/SPECS.md](docs/SPECS.md): hardware, settings, phone protocol, measured power use
- [docs/gadgetbridge.md](docs/gadgetbridge.md): phone settings checklist
- [docs/testing.md](docs/testing.md): testing on a real watch, with a script
- [docs/iphone.md](docs/iphone.md): the iPhone trial
- [CONTRIBUTING.md](CONTRIBUTING.md): reporting a problem, sending a change
- [AGENTS.md](AGENTS.md): guide for any AI assistant, and for people who want to change things
- [docs/en/](docs/en/): the original project's building and architecture guides

## Credits

- **[armSeb/twatch-idf](https://github.com/armSeb/twatch-idf)**: the firmware this one is built on
- **[Gadgetbridge](https://gadgetbridge.org)** ([source](https://codeberg.org/Freeyourgadget/Gadgetbridge)): the phone side; the watch speaks
  its [Bangle.js](https://banglejs.com) language
- **[LilyGo](https://lilygo.cc/en-us/products/t-watch-2020-v3)**: the watch; pins and [V3 details](https://github.com/Xinyuan-LilyGO/TTGO_TWatch_Library/blob/master/docs/watch_2020_v3.md)
  from its [TTGO_TWatch_Library](https://github.com/Xinyuan-LilyGO/TTGO_TWatch_Library)
- **[esp32-s3-smartwatch](https://github.com/bartek666666/esp32-s3-smartwatch)**: the parser for Gadgetbridge messages
- **[ESP-IDF](https://github.com/espressif/esp-idf)**, **[LVGL](https://lvgl.io)** and **[NimBLE](https://github.com/apache/mynewt-nimble)**: system, screen and Bluetooth
- [TV-B-Gone](https://www.adafruit.com/product/73) (TV off), [Noto Emoji](https://github.com/googlefonts/noto-emoji) (smileys),
  [DSEG](https://github.com/keshikan/DSEG) (LCD digits), NASA Blue and Black Marble (Earth)

The full list with licences is in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). This project is independent: none of them made or approved it.

## Licence

MIT, see [LICENSE](LICENSE); fonts, pictures and drivers of others are listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Pass both files along with any copy.
No warranty: flashing is at your own risk.
