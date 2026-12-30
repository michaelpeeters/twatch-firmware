# Sharing without making it public

The repository is private. Someone without a GitHub account gets a zip:

```bash
tools/make-share.sh          # after a build; writes build/share/twatch2020v3-<version>.zip
```

It contains the firmware ready to flash, the README and docs, and the source of the last commit. It
leaves out the git history and everything that is on your own watch (pairing keys, settings).

1. Put the zip on a cloud drive and send the link to that one person. Set an end date if you can.
2. They follow the README; pairing creates new keys on their own watch and phone.
3. Send a new zip for a new version.

If they want to follow changes or contribute, a free GitHub account is easier: *Settings ›
Collaborators › Add people*. They then see the full history and can also change things (GitHub has no
read-only access for personal repositories). You can remove access at any time.

Ask them not to publish it: the Trek face is fan work for private use.
Never share a dump of your own watch: it contains its Bluetooth pairing keys.
