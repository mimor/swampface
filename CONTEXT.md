# Swampface

A watch face for the UNA Watch that shows one swamp-club.com member's standing, and the phone app that
keeps it current. Terms only; no implementation detail.

## Language

**Member**:
The swamp-club.com account whose stats are shown, named by its username.
_Avoid_: user, player, profile

**Rank**:
A member's all-time score together with the rank tier that score has reached.
_Avoid_: level, score (on its own)

**Season pass**:
A member's progress through the tiers of the current swamp-club campaign.
_Avoid_: quest, battle pass, XP (on its own)

**Stats**:
A member's Rank and Season pass as of one moment.
_Avoid_: profile, metrics, data

**Refresh interval**:
The number of minutes the relay waits between fetching stats.
_Avoid_: poll rate, sync interval

**Stale**:
Said of stats older than twice the refresh interval.
_Avoid_: expired, offline, old

**Face**:
The UNA watch face that shows the time and the stats.
_Avoid_: watchface app, clock, glance

**Relay**:
Our Android app that fetches the stats and carries them to the watch.
_Avoid_: companion app, sync app

**Official app**:
UNA's own phone app, which stays installed beside the relay.
_Avoid_: companion app, UNA app (in writing)
