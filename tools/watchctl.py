#!/usr/bin/env python3
"""Control a watch over USB. Only works with the test build (docs/testing.md).

  tools/watchctl.py state
  tools/watchctl.py "screen 13" texts "press Check GitHub"
  tools/watchctl.py shot=about.png            picture of the screen
  tools/watchctl.py log=30                    the watch's log for 30 seconds
  tools/watchctl.py wifi                      asks for name and password, sends them to the watch

Commands: state, wake, sleep, move SECONDS (records the motion sensor), screen N, face N, lang N (0 French, 1 English, 2 Dutch), app N, apps, tap X Y,
swipe X1 Y1 X2 Y2, press TEXT, texts, battery N (pretend; -1 = real), time UNIX, ap, save, restart.
face and lang are not saved until you say so (save), but some actions on the watch save too.
Port: --port or $WATCH_PORT, otherwise /dev/ttyACM0. Needs pyserial; pictures need Pillow.
"""
import base64, getpass, os, sys, time
import serial


class WatchError(Exception):
    pass


class Watch:
    def __init__(self, port=None, log=None):
        self.log = log                               # called with every line that is not an answer
        p = self.p = serial.Serial()
        p.port, p.baudrate, p.timeout = port or os.environ.get('WATCH_PORT', '/dev/ttyACM0'), 115200, 0.2
        p.open()                                     # leave DTR and RTS alone: changing them restarts the watch
        self.lines = []

    def close(self):
        self.p.close()

    def _line(self, end):
        while time.time() < end:
            b = self.p.readline()
            if b:
                l = b.decode('utf-8', 'replace').rstrip('\r\n')
                i = l.find('@') if '@' in l[:12] else -1      # a log line may have been cut off
                if i >= 0 and l[i + 1:i + 2].isupper():
                    return l[i:]
                self.lines.append(l)
                if self.log:
                    self.log(l)
        return None

    def cmd(self, text, timeout=8, tries=2):
        """Sends one command; returns its answer lines without the @"""
        for left in range(tries - 1, -1, -1):
            self.p.reset_input_buffer()
            self.p.write(('\n' + text + '\n').encode())
            out, end = [], time.time() + timeout
            while (l := self._line(end)) is not None:
                if l.startswith('@OK'):
                    return out
                if l.startswith('@ERR'):
                    raise WatchError(f"{text.split()[0]}: refused {l[4:]} {' '.join(x[1:] for x in out)}")
                out.append(l[1:])
        raise WatchError(f'{text.split()[0]}: no answer (is this the test build?)')

    def state(self):
        for _ in range(3):
            for l in self.cmd('state'):
                if l.startswith('S '):
                    d = dict(x.split('=', 1) for x in l[2:].split() if '=' in x)
                    if 'reset' in d:
                        return {k: int(v) if v.lstrip('-').isdigit() else v for k, v in d.items()}
        raise WatchError('state: unreadable')

    def texts(self):
        """[(x1, y1, x2, y2, height, flags, text)]"""
        out = []
        for l in self.cmd('texts'):
            f = l.split(' ', 7)
            if f[0] == 'T' and len(f) == 8:
                out.append((*map(int, f[1:6]), f[6], f[7].replace('\\n', '\n')))
        return out

    def has(self, text):
        return any(text in t[6] for t in self.texts())

    def wait_text(self, *texts, timeout=30):
        """Waits for one of the texts; returns it, or None"""
        end = time.time() + timeout
        while time.time() < end:
            try:
                now = self.texts()
            except WatchError:
                continue
            for w in texts:
                if any(w in t[6] for t in now):
                    return w
            time.sleep(0.5)
        return None

    def wait_restart(self, timeout=60):
        """Waits until the watch has restarted (or is up less than 20 s)"""
        end = time.time() + timeout
        while time.time() < end:
            try:
                s = self.state()
                if s['up'] < 20:
                    return s
            except WatchError:
                pass
            time.sleep(1)
        raise WatchError('no restart')

    def shot(self, path=None):
        from PIL import Image
        rows = {}
        for _ in range(3):                           # a line can be lost: ask again and fill the gaps
            for l in self.cmd('shot', timeout=25):
                f = l.split(' ')
                if f[0] == 'P' and len(f) == 3 and len(f[2]) == 640:
                    try:
                        rows.setdefault(int(f[1]), base64.b64decode(f[2], validate=True))
                    except ValueError:
                        pass
            if len(rows) >= 240:
                break
        h = max(rows) + 1
        im = Image.new('RGB', (240, h))
        px = im.load()
        for y, d in rows.items():
            for x in range(240):
                v = d[2 * x] | d[2 * x + 1] << 8
                px[x, y] = ((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31)
        if path:
            im.save(path)
        return im


def main():
    args, port = sys.argv[1:], None
    if '--port' in args:
        i = args.index('--port')
        port = args[i + 1]
        del args[i:i + 2]
    if not args or args[0] in ('-h', '--help'):
        sys.exit(__doc__)
    w = Watch(port)
    for a in args:
        if a.startswith('shot='):
            w.shot(a[5:])
            print('picture:', a[5:])
        elif a.startswith('log='):
            w.log = print
            w._line(time.time() + float(a[4:]))
            w.log = None
        elif a == 'wifi':
            name = input('Network: ') if sys.stdin.isatty() else sys.stdin.readline().rstrip('\n')
            pw = getpass.getpass('Password: ') if sys.stdin.isatty() else sys.stdin.readline().rstrip('\n')
            w.cmd(f'wifi {name}\t{pw}', tries=1)
            print('stored on the watch')
        else:
            for l in w.cmd(a):
                print(l)


if __name__ == '__main__':
    try:
        main()
    except WatchError as e:
        sys.exit(f'watchctl: {e}')
