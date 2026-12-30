#!/usr/bin/env python3
"""Tests a real watch that runs the test build (docs/testing.md). Takes about three minutes.

  tools/watch_test.py                     everything that needs only the cable
  tools/watch_test.py screens saver       some parts: screens faces apps input quiet saver
  tools/watch_test.py pictures=DIR        a picture of every face and settings screen (6 minutes)
  tools/watch_test.py update-github       installs the latest release over the stored Wi-Fi; the test build is then gone

Settings and pairing stay as they were.
"""
import os, sys, time
from watchctl import Watch, WatchError

SCREENS = {'watch': 0, 'notifications': 1, 'settings': 4, 'battery': 5, 'pairing': 6, 'about': 7, 'music': 8, 'display': 9,
           'alerts': 10, 'motion': 11, 'bluetooth': 12, 'update': 13, 'apps': 14, 'quick': 15}
FACES = ['Retro', 'Digital', 'Pub', 'Earth', 'Words', 'Console', 'LCD', 'Teletext', 'Radio', 'Arcade', 'Flip', 'Basic',
         'Sky', 'Planets', 'Nixie']
LANGS = ['fr', 'en', 'nl']
MIN_HEAP = 25000                                    # internal memory left at the worst moment
bad = []


def check(ok, what):
    if not ok:
        bad.append(what)
    print(('  ok    ' if ok else '  FAIL  ') + what, flush=True)
    return ok


def faults(w):
    """Texts that cannot be shown well: a character without a picture, or outside the screen"""
    return [f'{t[5]} “{t[6]}”' for t in w.texts() if 'G' in t[5] or 'W' in t[5]]


def looks_right(w, name):
    f = faults(w)
    if f:
        check(False, f'{name}: {"; ".join(f)}')
    return not f


def screens(w):
    print('Every screen in three languages')
    for lang, l in enumerate(LANGS):
        w.cmd(f'lang {lang}', timeout=15)
        good = 0
        for name, i in SCREENS.items():
            w.cmd(f'screen {i}')
            good += looks_right(w, f'{name} ({l})')
        check(good == len(SCREENS), f'{l}: {good} of {len(SCREENS)} screens without cut or missing characters')


def faces(w):
    print('Every face at difficult moments')
    # 0:00 on Wednesday 20 August, 20:08 on the 31st, 6:05 on the 1st (UTC; the hour on the watch depends on its time zone)
    times = [1787176800, 1798747680, 1772341500]
    now = int(time.time())
    for f, name in enumerate(FACES):
        good = True
        for lang, t in enumerate(times):
            w.cmd(f'lang {lang}', timeout=15)
            w.cmd(f'face {f}')
            w.cmd(f'time {t}')
            good &= looks_right(w, f'{name} ({LANGS[lang]})')
        check(good, name)
    w.cmd(f'time {now}')


def apps(w):
    print('Every app opens and gives its memory back')
    n = int(w.cmd('apps')[0].split()[1])
    w.cmd('screen 0')
    for i in range(n):                              # the first time some things stay in memory on purpose
        w.cmd(f'app {i}')
        time.sleep(0.5)
        looks_right(w, f'app {i}')
        w.cmd('screen 0')
    w.cmd('sleep'); time.sleep(1)
    a = w.state()['heap']
    for i in range(n):
        w.cmd(f'app {i}')
        time.sleep(0.5)
        w.cmd('screen 0')
    w.cmd('sleep'); time.sleep(1)
    b = w.state()['heap']
    check(a - b < 2000, f'{n} apps, memory {a} before and {b} after a second round')


def input_(w):
    print('Touch')
    w.cmd('screen 0'); time.sleep(0.5)
    w.cmd('swipe 200 120 40 120'); time.sleep(1.2)
    apps_shown = w.texts()
    w.cmd('swipe 40 120 200 120'); time.sleep(1.2)
    check(apps_shown != w.texts(), 'swipe left opens the apps, swipe right goes back')
    w.cmd('swipe 120 40 120 200'); time.sleep(1.2)
    check(w.has('Quiet mode'), 'swipe down opens the quick settings')
    w.cmd('screen 0')
    w.cmd('sleep'); time.sleep(1)
    w.cmd('glance'); w.cmd('hold 120 120'); time.sleep(2)
    check(w.has('WATCH FACE'), 'wrist raised, screen held at once: chooses a face')
    w.cmd('screen 0')


def quiet(w):
    print('Quiet mode')
    w.cmd('screen 15')
    w.cmd('press Quiet mode'); time.sleep(2)
    s = w.state()
    check(s['quiet'] == 1 and s['ble'] == 0, 'on: Bluetooth off')
    w.cmd('screen 0'); time.sleep(0.5)
    w.cmd('press Quiet'); time.sleep(2)
    s = w.state()
    check(s['quiet'] == 0 and s['ble'] > 0, 'a tap on the badge ends it, Bluetooth on')


def saver(w):
    print('Power saving at 15 %')
    msg = 'Power saving is on'

    def saving(on):
        time.sleep(2)
        s = w.state()
        return s['saver'] == on and s['quiet'] == on and (s['ble'] == 0) == bool(on)

    w.cmd('screen 0')
    w.cmd('battery 16'); check(saving(0) and not w.has(msg), '16 %: nothing happens')
    w.cmd('battery 15'); check(w.has(msg), '15 %: starts and says so')
    looks_right(w, 'message')
    check(saving(1), 'Bluetooth off')
    w.cmd('press OK'); time.sleep(0.5)
    check(saving(1) and not w.has(msg), 'OK: message gone, still saving')
    w.cmd('screen 0'); check(w.has('Saving'), 'the face shows it')
    w.cmd('battery -1'); check(saving(0), 'on the charger: back to normal')
    w.cmd('battery 15'); w.cmd('press Cancel'); check(saving(0), 'Cancel: back to normal')
    w.cmd('battery 12'); check(saving(0) and not w.has(msg), '12 %: does not start again')
    w.cmd('battery -1')


def pictures(w, d):
    os.makedirs(d, exist_ok=True)
    for f, name in enumerate(FACES):
        w.cmd(f'face {f}'); time.sleep(0.3)
        w.shot(f'{d}/face-{name.lower()}.png')
    for name, i in SCREENS.items():
        if name not in ('watch', 'pairing'):
            w.cmd(f'screen {i}'); time.sleep(0.3)
            w.shot(f'{d}/{name}.png')
    print('pictures in', d)


def update_github(w):
    print('Update from GitHub')
    old = w.state()
    w.cmd('screen 13')
    w.cmd('press Check GitHub')
    r = w.wait_text('New version', 'up to date', 'No Wi-Fi stored', 'Could not', 'No known', 'rejected', 'error', timeout=60)
    if not check(r == 'New version', f'answer: {r}'):
        return
    w.cmd("press Install 3")
    t = time.time()
    w.log = lambda l: print('       ', l) if 'otanet' in l else None
    r = w.wait_text('installed', 'interrupted', 'rejected', 'error', 'Could not', timeout=600)
    check(r == 'installed', f'{r} after {time.time() - t:.0f} s')
    w.log = None
    end, seen = time.time() + 45, None               # a release does not answer commands: read its log
    w.lines.clear()
    w._line(end)
    for l in w.lines:
        if 'ota: d' in l and 'version' in l:
            seen = l.split('version')[-1].strip()
        if 'firmware valid' in l:
            check(True, 'the new version runs for 30 seconds and is kept')
            break
    else:
        check(False, 'the new version was not confirmed')
    check(bool(seen) and seen != old['version'], f'{old["version"]} -> {seen}')


PARTS = {'screens': screens, 'faces': faces, 'apps': apps, 'input': input_, 'quiet': quiet, 'saver': saver}


def main():
    args = sys.argv[1:]
    if '-h' in args or '--help' in args:
        sys.exit(__doc__)
    w = Watch()
    s0 = w.state()
    print(f"Watch: {s0['version']} on {s0['slot']}, battery {s0['battery']} %, memory {s0['heap']}")
    try:
        for a in args or PARTS:
            w.cmd('lang 1', timeout=15)              # the tests look for English texts
            if a.startswith('pictures='):
                pictures(w, a[9:])
            elif a == 'update-github':
                update_github(w)
                break
            elif a in PARTS:
                w.cmd(f"face {s0['face']}")
                PARTS[a](w)
            else:
                sys.exit(__doc__)
        else:
            s = w.state()
            check(s['up'] >= s0['up'], 'no restart during the tests')
            check(s['min'] > MIN_HEAP, f"memory at the worst moment: {s['min']}")
    except WatchError as e:
        check(False, str(e))
        for l in w.lines[-15:]:
            print('    ', l)
    if 'update-github' not in args:
        try:                                         # as we found it
            for c in ('battery -1', f"lang {s0['lang']}", f"face {s0['face']}", 'save'):
                w.cmd(c, timeout=15)
        except WatchError as e:
            check(False, f'settings not restored: {e}')
    print(f'\n{len(bad)} faults' if bad else '\nAll good')
    for b in bad:
        print(' -', b)
    sys.exit(bool(bad))


if __name__ == '__main__':
    main()
