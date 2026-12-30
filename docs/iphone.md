# iPhone (trial)

> **Not tried with an iPhone.** Nobody in this project has one. It builds, and that is all we know. The code for the phone link is
> the original project's (armSeb, V1 watch), where it is in daily use; on the V3 it is untested. Reports are welcome.

Expected to work: notifications, calls (answer, decline), the time and *Now playing*, straight from iOS without any app.
Not available: steps to the phone, alarms from the phone, finding the watch, as those come from Gadgetbridge (Android only).

## Try it

1. Put the normal firmware on the watch first: [README › Install](../README.md#install).
2. Download `twatch2020v3-…-iphone-update.bin` from the [latest release](https://github.com/michaelpeeters/twatch-firmware/releases/latest)
   and install it like any update ([README › Update later](../README.md#update-later)): by cable at address `20000`, or with *By phone*.
3. On the iPhone: *Settings › Bluetooth*, choose the watch, compare the code on both screens and accept. Then allow
   *Share system notifications* when iOS asks (or later with the ⓘ next to the watch).
4. Nothing arrives? In iOS, *Settings › Notifications*: previews must not be set to *Never*. Otherwise forget the watch on
   both sides and pair again.

*Check GitHub* on the watch keeps to the iPhone file. To go back to Android, install the normal `…-update.bin` and pair with Gadgetbridge.

To report: the version, the iPhone model and iOS version, and which step fails, through the
[issues](https://github.com/michaelpeeters/twatch-firmware/issues). No screenshots with private messages.

## Build it

`tools/build-variant.sh iphone` gives `build-iphone/twatch.bin`. The difference is one setting, `CONFIG_TW_PHONE_ANDROID`.
