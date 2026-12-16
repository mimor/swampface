---
status: accepted
---

# Our own Android relay carries the stats to the watch

The watch has no internet connection and accepts one Bluetooth connection at a time. UNA's official
app offers no way for other apps to send data, and the per-app configuration it writes reaches the
watch only on install or a settings change, so it is not a runtime channel. We therefore build our
own Android relay: every refresh interval it fetches the stats, connects briefly, writes one small
file into the face's folder over UNA's Bluetooth file transfer service, and lets go again. It shares
the watch with the official app and retries when that one holds the connection. Forecast Sync for
UNA (MIT) is a reference for how to do this, not a fork: the maintainer wants only the face, none of
its other features.

## Considered Options

- **A homelab host pushing over Bluetooth**: works only at home, so it cannot keep the stats fresh
  within minutes.
- **Gadgetbridge**: cannot write files to the UNA watch, and replaces the official app.
- **XKN-watch**: writes files, but has no extension point; young, single-author, GPL.
- **A store-only face**: the store installs watch apps only; nothing would refresh the stats.
- **Forking Forecast Sync**: brings weather, calendar and find-my-phone features we do not want.

## Consequences

- Freshness depends on the official app releasing the connection often enough. We assume it
  does; it was assumed rather than tested, and stats going stale in daily use would reopen this
  decision.
- The relay is Android-only. iPhone users would need UNA to add a data feed to its own app; a
  suggestion was posted on UNA's roadmap. If UNA ships one, the relay can retire.
