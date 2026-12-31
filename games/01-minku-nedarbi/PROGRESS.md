# Progress

## Done
- Milestone 1 (2026-12-31): living room playable. Title, demo, menu (players, room, language), 90 s round,
  two cats, 6 kinds of objects, mice, spider, computer's cat, results, record in battery RAM, music and sfx.
- Milestone 2 (2026-12-31): living room by day (own CHR page: dark letters), menu choice, three-page how-to.

- Music (2026-12-31): minimalist tune with the cats meowing to each other (play 77 s, title 33 s); the first tunes are in the project files, kaki/muzika.
- Milestone 3 (2026-12-31): kitchen and bathroom, evening and day, each with six objects of its own. Every object pays
  the same (the person's wish), only height multiplies. Title song: "Bēdu, manu lielu bēdu". The kitchen was approved.
- The fish in the bathtub (asked for 2026-12-31): out every 4-8 s, one poke each time.
- After the first try on the real console (2026-12-31): game card, box and hero picture (checked in riga8-fw's home_host);
  two objects of a kind never side by side; names and points in each cat's colours.
- Five rooms (2026-12-31): the study and the sitting room (sofa, TV) take the places of the bedroom and the attic.
  The fish, gnome, gas flame, computer creature and TV alien share src/poke.c (PRG bank 3).
- Renamed from KAĶU NEDARBI to MINKU NEDARBI (the person's wish: no diacritics, so the plain file name shows right too).

## Next
- The person looks at the new rooms and tries them on the console.
- The HOME bank has 1.5 KB left: new code goes to a PRG bank (bank 3 has room).

## QA
- qa/bot.py: PASS on cynes and InfoNES. Round 5425-5432 frames (22-24 slow frames in 90 s).
- Computer's cat: 780-930 points a round, 21-24 objects, in all rooms. Every trip between shelves works.
- Dropping an object on a mouse (asked for 2026-12-31): 30 points on top of the object's own, tested for both cats.
- Smoke (3000 frames): cynes, InfoNES, jsnes, fceux NTSC / PAL / Dendy PASS. ribbon.py: 0.
- Hand play: jump, table, swipe, drop checked on InfoNES screenshots; a person has not played it yet.
