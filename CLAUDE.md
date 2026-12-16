# Swampface

A UNA Watch face (`APP_TYPE` `Clockface`) fed swamp-club.com stats by an Android relay, which lives
in its own repository (https://github.com/mimor/swampface-relay).
Read `README.md` for the shape, `CONTEXT.md` for the vocabulary and `docs/adr/` before deciding
anything in the area an ADR covers.

## Building for the watch

The UNA SDK ships agent skills for every stage (setup, new app, simulator, build, test on watch,
store submit). Install them before building:

```text
/plugin marketplace add UNAWatch/una-sdk
/plugin install una-sdk@una-sdk
```

In this repo every build tool runs in Docker, never on the host: see `docs/building-the-face.md`
and `tools/face`.

Facts that bite: messages between the face's service and GUI are dropped above 256 bytes on the
watch; the panel shows 64 colours; a face gets no button events.

## Look

Both the relay and the face follow swamp-club.com's style: background `#060c0a`, neon green
`#39ff14`, cyan `#22d3ee`, amber `#fbbf24`, magenta `#e879f9`, alert red `#ff003c`; fonts
Orbitron, Chakra Petch and Inter.

## Conventions

- Use the terms in `CONTEXT.md`; say relay and official app, never companion app.
- Forecast Sync for UNA is a reference only. Do not copy it wholesale; a reused snippet keeps its
  MIT notice.
- Scratch files go in `_tmp/`, which is never committed.
