# Contributing

Issues and pull requests are welcome, in English, French or Dutch. This is a hobby project: answers can take a while.

**A problem?** Open an issue with the firmware version (*Settings › About*), your phone and the Gadgetbridge version.
Never attach a dump of your watch: it contains its Bluetooth keys. For a security problem use *Security › Report a vulnerability*,
not a public issue.

**Only for the T-Watch 2020 V3 with Android.** For the V1 or an iPhone, see the
[original project](https://github.com/armSeb/twatch-idf).

## Before a pull request

1. Read the *Rules* in [AGENTS.md](AGENTS.md): they hold for people too. Battery life comes first, and the watch never makes a sound.
2. `host_tests/run.sh` passes and `idf.py build` gives no warnings (ESP-IDF 5.5.6). GitHub checks both again.
3. New texts on screen exist in English, French and Dutch.
4. Say what you tested on a real watch and what you did not.

## Code style

C17, four spaces, `static` for everything that is not part of a module's API. Comments in English, about *why* and not *what*.

## Licence

Your contribution falls under the MIT License, except changes inside `components/tvbgone/`, which stay under CC BY-SA 4.0.
Do not submit code from projects with an incompatible licence (for example GPL), or pictures and designs you have no rights to.
