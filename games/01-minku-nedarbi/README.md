# 01 · MINKU NEDARBI (Kitty Mischief)

Two cats, ninety seconds, five rooms (living room, kitchen, bathroom, study, sitting room), by evening or day. MURIS (grey, striped) and MINKA (gold) climb shelves, wardrobes
and tables and swipe things off with a paw. One player against the computer's cat, or two players.

| Button | Action |
|---|---|
| Left / Right | walk |
| A | jump (hold for a higher jump) |
| B | swipe: objects, the other cat, mice, the spider |
| Down | drop through a shelf |
| Start | pause (then Select: back to the menu) |

## Rules (agreed with the person)

- Every object pays the same: 20 points low, 40 on middle shelves, 60 at the top. Six objects per room,
  by weight 1, 2, 3, 3, 4 or 5 swipes. A new object appears later.
- A swipe at the other cat: it loses 20 (nobody gains them), is stunned, then 2 s untouchable.
- A mouse's bite costs 10; jumping on it pays 30. So does dropping an object on it. A paw only chases it off.
- Every room has trouble of its own, with a warning first; it costs a cat that stands right there 10:
  the gnome in the living room's drawer, the gas flame in the kitchen, the fish in the bathtub, a pixel creature
  out of the study's computer and printer, an alien out of the sitting room's TV. A paw sends them away, not the flame.
- The spider's cobweb adds 2 swipes to an object for 10 s.

## Files

`art.py` (pages, tiles, route tables) with `sprites.py`, `rooms.py`, `texts.py`; `songs.txt` (title: the folk tune
"Bēdu, manu lielu bēdu" from docs/melodies; the rest is original); `src/cats.c` movement, `things.c` objects / mice / spider, `ai.c` the computer's cat,
`cover.py` the box and the hero picture (docs/); `ui.c` text screens, `draw.c` sprites, `rooms.c` geometry, `scenes.c` + `nt5.c`, `nt6.c` pictures, `main.c` states. A new room is a function in
`rooms.py` (drawn for evening and day) plus `CHR_KB` + 16; the computer's routes are worked out by the build.

The how-to (three pages: controls, the chosen room's objects, mice / spider / fights) opens after the title
the first time and from the menu; the menu also chooses evening or day.

QA: `python3 qa/bot.py` (parts: `--only menu,rules,ways,round,ways1,round1,ways2,round2,ways3,round3,ways4,round4,poke,place,save`). Results: PROGRESS.md.
