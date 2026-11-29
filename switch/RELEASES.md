# Switch build history

Every NRO built from this branch for the Nintendo Switch, newest first. Each one has a git tag
(`git checkout <tag>` to rebuild it). Builds are made with `scripts/switch/build-current-libnx.sh`
and kept on the build machine with the file name and sha256 below.

Add a row and a tag for every new build (see the end of this file).

## 2026-11-29 · homefix2 — Current (testing)

Fix the launch crash: freeze catcher is a joinable thread stopped on exit; terminate handler logs unhandled C++ errors and leaves a real crash report; log throttle keeps up to 3 copies of a line per 10 s.

- Tag `switch-2026.11.29-homefix2`, commit `281fb25`
- File `chiaki-ng-20261129-homefix2.nro`, sha256 `d24b9b9dc7b2e356…`

## 2026-11-29 · homefix — Broken - do not use

HOME or sleep ends the stream before the Switch suspends the app; freeze catcher; more logging. Crashes on launch: std::thread::detach is unsupported on libnx.

- Tag `switch-2026.11.29-homefix`, commit `3c0a182`
- File `chiaki-ng-20261129-homefix.nro`, sha256 `a2b1b5677c916796…`

## 2026-11-28 · framepacing — Superseded

Show frames in order and skip only after ~0.5 s of backlog: 59-60 fps shown, 0 loss. Two console freezes after waking from sleep with a stream open.

- Tag `switch-2026.11.28-framepacing`, commit `fcc7ee5`
- File `chiaki-ng-20261128-framepacing.nro`, sha256 `f938a4742c51a902…`

## 2026-11-28 · decodethread — Superseded

Decode video on its own thread and keep the full 256 KB UDP receive buffer: 1080p60 went from 147 failed frames in 3 min to 0 lost packets in 23 min. Showed only 35-50 of 60 frames per second.

- Tag `switch-2026.11.28-decodethread`, commit `f7b9d56`
- File `chiaki-ng-20261128-decodethread.nro`, sha256 `b8f4ab151aace8ec…`

## 2026-11-28 · auditfix — Superseded

Six fixes from a code audit: no stream view for a session that already dropped, video/GL leak per attempt, safe StopSession, discovery locking, watchdog clock wrap, show newest frame. The last one made playback choppier (fixed in framepacing).

- Tag `switch-2026.11.28-auditfix`, commit `ac2f83b`
- File `chiaki-ng-20261128-auditfix.nro`, sha256 `f2872164df4e7dec…`

## 2026-11-27 · cancelfix — Superseded

Fix crash when pressing Cancel; only say the address changed when it really did.

- Tag `switch-2026.11.27-cancelfix`, commit `5d4ce8a`
- File `chiaki-ng-20261127-cancelfix.nro`, sha256 `ddf8b8cf561ff6e3…`

## 2026-11-27 · connectwait — Superseded

Connect keeps trying for 90 s (every 5 s, fresh address lookup each try) with status, countdown and Cancel: covers the home IP changing while DDNS catches up.

- Tag `switch-2026.11.27-connectwait`, commit `8253eaf`
- File `chiaki-ng-20261127-connectwait.nro`, sha256 `ad67706026fa9173…`

## 2026-11-26 · netfix — Superseded

Retry when the PS5 is still busy with the previous session; Cancel is respected right away; repeated log lines collapsed.

- Tag `switch-2026.11.26-netfix`, commit `1c38b0a`
- File `chiaki-ng-20261126-netfix.nro`, sha256 `516051d11085ee53…`

## 2026-11-26 · crashfix — Superseded

Fix crash when the connection drops (the stream view was deleted while still being drawn).

- Tag `switch-2026.11.26-crashfix`, commit `b79886a`
- File `chiaki-ng-20261126-crashfix.nro`, sha256 `f8a910af34e8d853…`

## 2026-11-26 · keys — Superseded

Plus/Minus go to the game while streaming instead of borealis' quit/FPS shortcuts.

- Tag `switch-2026.11.26-keys`, commit `0e8b8f3`
- File `chiaki-ng-20261126-keys.nro`, sha256 `fd7ad798ea911d1a…`

## 2026-11-26 · framequeue — Superseded

Video frame queue: one frame per screen refresh, never upload a frame that is still being decoded (fixes torn/smeared frames). Saved as chiaki-ng-20261126-framepacing.nro.

- Tag `switch-2026.11.26-framequeue`, commit `2af1e49`
- File `chiaki-ng-20261126-framepacing.nro`, sha256 `7b3e7b6d7ccf5aa7…`

## 2026-11-26 · connect-ux — Superseded

One Connect button that also wakes the PS5, plain-language errors, auto-reconnect removed in favour of a Disconnected dialog with Reconnect/Close. Discovery no longer overwrites the remote address.

- Tag `switch-2026.11.26-connect-ux`, commit `96ad836`
- File `chiaki-ng-20261126-connect-ux.nro`, sha256 `4a2389109039fbba…`

## 2026-11-25 · known-good — Proven

First stable build on current libnx 4.12: SD-card logs, video pipeline stats, auto-reconnect after sleep or Wi-Fi loss with a watchdog for stalled sessions. Ran a 1.5 h session.

- Tag `switch-2026.11.25-known-good`, commit `0d2d74a`
- File `chiaki-ng-20261125-known-good.nro`, sha256 `f2f85f5111aba554…`

## Adding a build

```sh
git tag -a switch-YYYY.MM.DD-name -m "switch-YYYY.MM.DD-name: what changed" <commit>
git push eborjaa switch-YYYY.MM.DD-name
```
then add a section above with the status, notes, file name and sha256.
