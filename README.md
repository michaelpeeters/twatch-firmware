# T-Watch 2020 V3 firmware for Android

A calm, everyday firmware for the **LilyGo T-Watch 2020 V3**. It works with
**[Gadgetbridge](https://gadgetbridge.org)** on Android: notifications, calls, music and podcast
control, correct time, steps. No cloud, no account, no sound: it only vibrates.

![The twelve watch faces](docs/img/faces-all.png)

*Pictures are drawn on a PC by the watch's own code, with sample data.*

> Private project for personal use. Based on [armSeb/twatch-idf](https://github.com/armSeb/twatch-idf)
> (MIT), which is made for the V1 and the iPhone; its own README is in
> [docs/upstream](docs/upstream/README.md).

## What it does

| | |
|---|---|
| **Notifications** | Vibrates and lights the screen. Dismissing on the watch dismisses on the phone. |
| **Calls** | Shows who is calling; accept or reject from the watch. |
| **Music and podcasts** | Play/pause, previous/next, volume (tested with AntennaPod: play/pause). |
| **Time** | Set by the phone, summer time included; kept by the watch's own clock chip. |
| **Steps** | Counted by the motion sensor, sent to Gadgetbridge every 10 minutes. |
| **Alarm** | Wakes you by vibration. Set one on the watch, or up to ten in Gadgetbridge (alarm icon on the watch's card). |
| **Quiet mode** | Swipe down, tap the moon: no alerts, no light when you move, Bluetooth off to save battery. Alarms still ring. Tap the *Quiet* badge on the face to end it; *I'm up* on an alarm ends it too. |
| **Raise to wake** | Lift your wrist: the screen lights for 4 seconds. Touch it to keep it on. |
| **Faces** | Trek, Earth (live day and night), Words, Digital, Retro, Pub, and six from around 1980: LCD, Teletext, Radio, Arcade, Flip, Basic. Hold a finger on the face to choose. |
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

**0. Download** `twatch-v3-full.bin` from the
[latest release](https://github.com/michaelpeeters/twatch-firmware/releases/latest) (log in to GitHub first), or use
the one in the shared zip. Open a terminal in the folder where you saved it, and connect the watch by USB.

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
esptool --chip esp32 --baud 921600 write-flash 0x0 twatch-v3-full.bin
```

The watch restarts by itself and shows the Trek face. Next: [pair it with the phone](#pair-with-the-phone).

To go back: the same command with `my-watch-backup.bin`.

- The port is not found: add `--port COM5` (Windows), `--port /dev/ttyACM0` (Linux) or
  `--port /dev/cu.usbmodem...` (Mac).
- Linux says *permission denied*: add yourself to the `dialout` group (`uucp` on Arch/Manjaro)
  and log in again.
- `esptool` is not found: use `python -m esptool` instead.

**Update later** (keeps pairing and settings): download `twatch-v3-app.bin` and run

```bash
esptool --chip esp32 --baud 921600 write-flash 0x20000 twatch-v3-app.bin
```

### Or let an AI assistant help

Any assistant works; the instructions for it are in [AGENTS.md](AGENTS.md).

| You use | Do this |
|---|---|
| A tool on your computer (Gemini CLI, Claude Code, Codex, Cursor, Copilot...) | Open this folder in it and ask: *"Read AGENTS.md and help me install this on my T-Watch 2020 V3."* |
| Gemini, ChatGPT or Claude in the browser | Upload `AGENTS.md`, `README.md` and `docs/SPECS.md` and ask the same. It tells you what to type; you paste back what you see. |

## Pair with the phone

1. Install Gadgetbridge (from F-Droid) and allow what it asks for.
2. Watch: swipe left › **Settings › Bluetooth › Pair a phone**.
3. Gadgetbridge: **+**, choose **Bangle.js T-Watch**, type the 6-digit code shown on the watch.
4. Follow the short [phone checklist](docs/gadgetbridge.md): which apps may send notifications, and
   which Gadgetbridge items to hide because the watch has no such sensor (heart rate, sleep).

The watch calls itself "Bangle.js" because that is a watch Gadgetbridge knows how to talk to.

## Use

| Where | Do this | Result |
|---|---|---|
| Watch face | swipe up | Notifications |
| Watch face | swipe down | Quick controls: Bluetooth, quiet mode, torch, brightness |
| Watch face | swipe left | Apps, music, settings |
| Watch face | hold | Choose a watch face |
| Anywhere else | swipe right | Back |
| Button | short press | Screen on, back to the face, or screen off |
| Button | hold 4 s | Power off |

## Battery

Expect **a day and a half to two days**. That is an estimate from measured current, a new 380 mAh
battery and light use; an older battery lasts less. About three quarters of the standby current is Bluetooth, a
limit of this chip on this board. Biggest savers, in order: fewer notifications that light the
screen, lower brightness, Bluetooth off at night. Figures: [docs/SPECS.md](docs/SPECS.md#power).

## If something is wrong

| Problem | Try |
|---|---|
| "Waiting for reconnect" | Tap the watch's card in Gadgetbridge. After a watch restart it can take 2 minutes by itself. |
| No notifications | The app must be allowed in Gadgetbridge. While the phone's screen is on, "…also when screen is on" must be enabled too. |
| Music controls do nothing | Turn on "Media notifications ignore app list" in Gadgetbridge. |
| No song title | It appears at the next track: Gadgetbridge only sends changes. |
| Steps stay at 0 in Gadgetbridge | Check Settings › Motion › Step counter, then press Synchronise. |

## Documentation

- [docs/SPECS.md](docs/SPECS.md): hardware, settings, phone protocol, measured power use
- [docs/gadgetbridge.md](docs/gadgetbridge.md): phone settings checklist
- [docs/sharing.md](docs/sharing.md): give a copy to a friend without making it public
- [AGENTS.md](AGENTS.md): guide for any AI assistant, and for people who want to change things
- [docs/en/](docs/en/): the original project's building and architecture guides

## Licence

MIT, see [LICENSE](LICENSE); fonts, pictures and drivers of others are listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Pass both files along with any copy.
The Trek face is fan work for private use, not connected to the owners of Star Trek.
No warranty: flashing is at your own risk.
