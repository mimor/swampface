# Swampface

A watch face for the [UNA Watch](https://www.unawatch.com) that shows a
[swamp-club.com](https://swamp-club.com) member's Rank and Season pass, in swamp-club's own colours.

The watch has no internet connection, so a small Android app, the
[relay](https://github.com/mimor/swampface-relay), fetches the stats every few minutes and writes
them to the watch over Bluetooth. UNA's official app stays installed beside it.

```text
swamp-club.com/api/v1/users/<username>
        │  HTTPS, every refresh interval
        ▼
   relay (Android) ──BLE file transfer──► face (UNA Clockface)
```

## Status

Version 0.1.0 runs on the watch, fed by the relay. The face is installed from the UNA app store
through UNA's official app; the relay lives in its own repository,
[mimor/swampface-relay](https://github.com/mimor/swampface-relay).

## What it shows

- The time and date, large, in the centre.
- **Rank** above the time: score in short form (`718k`) over the rank tier name (`Murk Beast`).
- **Season pass** as a progress ring round the edge, marked with the current tier.
- The age of the stats, only once they are stale.

## Settings

Both live in the relay:

- **Username**: the swamp-club member to show.
- **Refresh interval**: minutes between fetches, 5 to 120, default 10.

## Docs

- [CONTEXT.md](CONTEXT.md): the project's vocabulary.
- [docs/adr/](docs/adr/): decisions that would otherwise surprise a reader.
- [docs/stats-file.md](docs/stats-file.md): the file the relay writes and the face reads.
- [docs/building-the-face.md](docs/building-the-face.md): building, testing and screenshotting the
  face in Docker.
- [mimor/swampface-relay](https://github.com/mimor/swampface-relay): the relay, and how to build it
  in Docker.

## Licence

MIT, see [LICENSE](LICENSE). Some parts have their own terms:

- The face started from UNA's ClockfaceRetro example, MIT © UNA Watch Ltd; see
  [face/LICENSE-UNA](face/LICENSE-UNA).
- TouchGFX, and the code it generates under `face/Software/Apps/TouchGFX-GUI/generated/`, are
  STMicroelectronics' and fall under ST's SLA0048, not the MIT licence.
- The Orbitron font is under the SIL Open Font License; its licence text ships next to it in
  `face/Software/Apps/TouchGFX-GUI/assets/fonts/`.

"UNA" and "UNA Watch" are trademarks of UNA Watch Ltd. This project is for the UNA Watch and is
not made or endorsed by UNA Watch Ltd.
