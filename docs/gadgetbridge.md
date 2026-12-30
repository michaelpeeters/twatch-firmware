# Gadgetbridge settings for this watch

Written for Gadgetbridge 2026.12.0. Gadgetbridge has no file or command to load the settings of one
watch, and its full export contains every watch and personal data, so this is a checklist.
The watch's own fixed settings are in [`main/profile.h`](../main/profile.h).

## For the whole app (affects all your watches)

| Where | Setting | Value |
|---|---|---|
| Settings › Notifications › Applications list | Default | Do not send |
| same | Allowed apps | Only what you want on your wrist, e.g. Messages, Phone, WhatsApp |
| same | Media notifications ignore app list | **On** (needed for music and podcast control) |
| Settings › Notifications | …also when screen is on | **On**. Off, the watch gets nothing while the phone is in use, or awake on a charger or computer |

## For this watch only (gear icon on its card)

| Where | Setting | Value | Why |
|---|---|---|---|
| Device card › Card items | Get heart rate measurement | Remove | no such sensor |
| Device card › Card items | Your activity tracks | Remove | no GPS |
| Device card › Activity info on device card | Sleep | Off | not measured |
| Activity info › Charts tabs | Sleep, HRV Status, Heart Rate, Speed zones, Live activity | Untick | not measured |
| Calendar | Calendar sync | Off | not shown by the watch |
| Location | Use phone GPS data | On | only for *Settings › Display › Location* on the watch: the phone looks once per tap, not by itself. Off if you do not use that |

## Alarms

The alarm icon on the watch's card opens the list: up to ten alarms, with the days they repeat. They are stored on the
watch and ring by vibration, also without the phone and in quiet mode. Changes only arrive while the watch is
connected. The watch's own *Alarm* app has one more alarm, which Gadgetbridge does not show.

## Android

- Battery optimisation for Gadgetbridge: unrestricted.
- Allow it to read notifications, phone calls and contacts (for the caller's name).

## Not supported by the watch

Calendar, weather, replies, finding the phone from the watch, heart rate, sleep, GPS tracks. Their buttons may exist in
Gadgetbridge but do nothing. *Find lost device* does work: it alerts on the watch.
