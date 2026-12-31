#!/usr/bin/env python3
"""MINKU NEDARBI QA: plays the ROM through RAM (labels from build/labels.txt). Exit 0 = PASS.

    python3 qa/bot.py [--only menu,rules,ways,round,ways1,round1,ways2,round2,ways3,round3,ways4,round4,poke,place,save] [--seed N]
    PYTHONPATH=../../qa/harness/infones/as_cynes python3 qa/bot.py     # the console's core
"""
import argparse
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "qa", "harness"))
from cynes import NES  # noqa: E402
import romlabels  # noqa: E402

BUILD = os.path.join(HERE, "..", "build")
ROM = os.path.join(BUILD, "minku-nedarbi.nes")
LAB = romlabels.load(os.path.join(BUILD, "labels.txt"))
A, B, SELECT, START, UP, DOWN, LEFT, RIGHT = 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01
TITLE, MENU, READY, PLAY, PAUSE, TIMEUP, OVER, GUIDE = range(8)
ON, WOB, FALL = 1, 2, 3
HITS = [1, 2, 3, 3, 4, 5]
FAILS = []


def check(ok, msg):
    print(("ok   " if ok else "FAIL ") + msg, flush=True)
    if not ok:
        FAILS.append(msg)


class Game:
    def __init__(self):
        self.nes, self.f = NES(ROM), 0

    def v(self, n, i=0):
        return self.nes[LAB["_" + n] + i]

    def w(self, n, i=0):
        a = LAB["_" + n] + 2 * i
        return self.nes[a] | self.nes[a + 1] << 8

    def set(self, n, val, i=0):
        self.nes[LAB["_" + n] + i] = val & 255

    def setw(self, n, val, i=0):
        self.set(n, val, 2 * i)
        self.set(n, val >> 8, 2 * i + 1)

    def step(self, p1=0, n=1, p2=0):
        for _ in range(n):
            self.nes.controller = p1 | p2 << 8
            self.nes.step(1)
            self.f += 1
            if self.nes.has_crashed:
                raise SystemExit(f"FAIL CPU crash at frame {self.f}")

    def press(self, b):
        self.step(b, 3)
        self.step(0, 3)

    def until(self, cond, limit):
        for _ in range(limit):
            if cond():
                return True
            self.step()
        return cond()

    def menu(self):
        self.step(0, 10)
        self.press(A)
        self.until(lambda: self.f > 60 and self.v("state") == TITLE, 400)
        self.step(0, 20)
        self.press(START)
        if self.v("state") == GUIDE:
            self.press(B)

    def start(self, players, room=0):
        self.menu()
        if room:
            for b in [DOWN, DOWN] + [RIGHT] * room + [UP, UP]:
                self.press(b)
        if self.v("players") != players:
            for b in (DOWN, RIGHT, UP):
                self.press(b)
        self.press(START)
        self.until(lambda: self.v("state") == PLAY, 200)

    def geo(self, field, i):
        return self.v("geo", dict(np=0, ns=1, x0=2, x1=14, y=26, sbx=38, sby=70, spl=102, smul=134)[field] + i)

    def cat(self, c, x, y, plat, d=0):
        self.setw("cat_x", x << 8, c), self.setw("cat_y", y << 8, c)
        self.set("cat_px", x, c), self.set("cat_fy", y, c), self.set("cat_plat", plat, c), self.set("cat_dir", d, c)
        self.setw("cat_vx", 0, c), self.setw("cat_vy", 0, c), self.set("cat_stun", 0, c), self.set("cat_inv", 0, c)

    def quiet(self):                    # no mice, spider or fish for a rules test
        for i in range(2):
            self.set("ms_state", 0, i), self.setw("ms_t", 9999, i)
        self.set("sp_state", 0), self.setw("sp_t", 9999)
        self.set("fi_state", 0), self.set("fi_y", 0), self.setw("fi_t", 9999)


def t_menu():
    g = Game()
    g.step(0, 10), g.press(A)
    g.until(lambda: g.f > 60 and g.v("state") == TITLE, 400)
    check(any(g.v("snd_note", c) != 255 for c in range(3)) or g.until(lambda: g.v("snd_note") != 255, 60), "music plays")
    g.step(0, 20), g.press(START)
    pages = [g.v("state")]
    while pages[-1] == GUIDE and len(pages) < 9:
        g.step(0, 30), g.press(A)
        pages.append(g.v("state"))
    check(pages == [GUIDE] * 3 + [MENU], "the title leads through the three how-to pages to the menu")
    g.press(UP), g.press(START)
    check(g.v("state") == GUIDE, "the how-to is in the menu too")
    g.press(B)
    check(g.v("state") == MENU, "and B skips it")
    g.press(DOWN), g.press(DOWN), g.press(RIGHT)
    check(g.v("room") == 1, "the room can be changed")
    for _ in range(4):
        g.press(RIGHT)
    check(g.v("room") == 0, "five rooms, and round again")
    g.press(DOWN), g.press(RIGHT)
    check(g.v("day") == 1, "day can be chosen")
    lang = g.v("lang")
    g.press(DOWN), g.press(RIGHT)
    check(g.v("lang") == 1 - lang, "the language changes")
    g.press(START), g.press(START)
    check(g.until(lambda: g.v("state") == PLAY, 200), "the round starts")
    t = g.v("secs_left")
    g.press(START), g.step(0, 150)
    check(g.v("state") == PAUSE and g.v("secs_left") >= t - 1, "pause stops the clock")
    g.press(START)
    check(g.v("state") == PLAY, "and goes on")
    check(g.until(lambda: g.v("state") == TITLE, 60 * 33), "30 s without a button: back to the title")
    check(g.until(lambda: g.v("demo") == 1, 60 * 17), "the title starts a demo")
    check(g.until(lambda: g.v("demo") == 0 and g.v("state") == TITLE, 60 * 26), "the demo ends at the title")


def t_rules():
    g = Game()
    g.start(2)
    g.step(0, 5)
    # an object: takes its number of hits, pays value x height
    for kind in range(6):
        i = next(i for i in range(10) if g.v("ob_state", i) == ON)
        s = g.v("ob_slot", i)
        g.quiet()
        g.set("ob_kind", kind, i), g.set("ob_hp", HITS[kind], i), g.set("ob_web", 0, i)
        x, p = g.v("ob_px", i), g.geo("spl", s)
        side = 1 if x < 30 else 0
        for j in range(10):                     # alone on the shelves around it
            if j != i and g.v("ob_state", j) == ON and abs(g.v("ob_px", j) - x) < 40 and g.v("ob_py", j) == g.v("ob_py", i):
                g.set("ob_state", 0, j), g.setw("ob_t", 9999, j), g.set("ob_dirty", 1, j), g.set("slot_used", 0, g.v("ob_slot", j))
        g.cat(1, 172 if x < 128 else 68, 208, 0)
        n, before = 0, g.w("score", 0)
        while g.v("ob_state", i) in (ON, WOB) and n < 9:
            g.cat(0, x + 14 if side else x - 14, g.geo("y", p), p, side)
            g.step(B, 2), g.step(0, 22)
            n += 1
        got, want = g.w("score", 0) - before, 20 * g.geo("smul", s)
        check(n == HITS[kind] and got == want, f"object {kind}: {n} hits, {got} points at height x{g.geo('smul', s)}")
    # a cobweb takes two extra hits
    g.step(0, 60)
    i = next(i for i in range(10) if g.v("ob_state", i) == ON and 40 < g.v("ob_px", i) < 220)
    s = g.v("ob_slot", i)
    g.set("ob_kind", 0, i), g.set("ob_hp", 1, i), g.set("ob_web", 2, i), g.setw("ob_t", 600, i)
    p, x, n = g.geo("spl", s), g.v("ob_px", i), 0
    for j in range(10):
        if j != i and g.v("ob_state", j) == ON:
            g.set("ob_state", 0, j), g.setw("ob_t", 9999, j)
    while g.v("ob_state", i) in (ON, WOB) and n < 9:
        g.cat(0, x - 14, g.geo("y", p), p, 0)
        g.step(B, 2), g.step(0, 22)
        n += 1
    check(n == 3, f"a cobwebbed cup takes {n} hits instead of 1")
    # the spider itself
    i = next(i for i in range(10) if g.v("ob_state", i) != ON or True)
    g.set("ob_state", ON, i), g.set("ob_web", 0, i), g.set("ob_hp", 5, i)
    for j in range(10):
        g.set("ob_state", ON, j), g.set("ob_web", 0, j)
    g.setw("sp_t", 1)
    ok = g.until(lambda: any(g.v("ob_web", j) == 2 for j in range(10)), 600)
    check(ok, "the spider weaves a cobweb")
    if ok:
        i = next(j for j in range(10) if g.v("ob_web", j) == 2)
        f = g.f
        g.until(lambda: g.v("ob_web", i) == 0, 700)
        check(abs(g.f - f - 600) < 5, f"the cobweb lasts {(g.f - f) / 60:.1f} s")
    # fights: -20, stunned, two seconds safe; the same for both cats
    for a in (0, 1):
        o = 1 - a
        g.quiet()
        g.setw("score", 100, 0), g.setw("score", 100, 1)
        g.cat(a, 120, 208, 0, 0), g.cat(o, 138, 208, 0, 0)
        pads = dict(p1=B) if a == 0 else dict(p2=B)
        g.step(n=2, **pads), g.step(0, 8)
        check(g.w("score", o) == 80 and g.w("score", a) == 100 and g.v("cat_stun", o) > 0, f"cat {a} hits cat {o}: -20, nobody gains")
        g.until(lambda: g.v("cat_stun", o) == 0, 60)
        f = g.f
        g.cat_inv = g.v("cat_inv", o)
        check(110 <= g.cat_inv <= 125, f"then {g.cat_inv / 60:.1f} s untouchable")
    for k in range(4):
        g.quiet()
        g.step(0, 20 + k)
        g.setw("score", 100, 0), g.setw("score", 100, 1)
        g.cat(0, 120, 208, 0, 0), g.cat(1, 138, 208, 0, 1)
        g.step(B, 2, p2=B), g.step(0, 8)
        if (g.w("score", 0), g.w("score", 1)) != (80, 80):
            check(False, "both swipe at once: both are hit")
            break
    else:
        check(True, "both swipe at once: both are hit")
    # mice
    g.cat(0, 60, 208, 0), g.cat(1, 220, 208, 0), g.step(0, 30)
    g.setw("score", 100, 0)

    def mouse(x):
        g.set("ms_state", 1), g.setw("ms_x", x << 8), g.set("ms_px", x), g.set("ms_fy", 208), g.set("ms_plat", 0)
        g.set("ms_dir", 1), g.set("ms_safe", 0), g.setw("ms_t", 600)
    mouse(74)
    g.step(0, 6)
    check(g.w("score", 0) == 90, "a mouse bites: -10")
    g.quiet(), g.step(0, 70)
    g.cat(0, 60, 190, 255)
    mouse(62)
    g.step(0, 12)
    check(g.w("score", 0) == 120 and g.v("ms_state") == 3, "jumped on: +30")
    # a cup pushed off a shelf onto a mouse, by either cat, the mouse on the floor below
    for who in (0, 1):
        g.quiet(), g.step(0, 60), g.quiet()
        s = next(s for s in range(g.geo("ns", 0)) if g.geo("spl", s) == 2)      # the table
        x, top = g.geo("sbx", s) * 16 + 8, g.geo("y", 2)
        for j in range(10):
            g.set("ob_state", 0, j), g.setw("ob_t", 9999, j)
        g.set("ob_slot", s), g.set("ob_px", x), g.set("ob_py", top - 8), g.set("ob_kind", 0)
        g.set("ob_hp", 1), g.set("ob_web", 0), g.set("ob_state", ON)
        g.cat(1 - who, 230, 208, 0), g.cat(who, x - 14, top, 2, 0)
        g.setw("score", 0, 0), g.setw("score", 0, 1)
        g.step(n=2, **({"p1": B} if who == 0 else {"p2": B})), g.step(0, 8)
        mouse(x + 34)
        g.step(0, 60)
        check((g.w("score", who), g.w("score", 1 - who)) == (50, 0), f"cat {who} drops a cup on a mouse: 20 + 30")
    g.setw("score", 10, 0), g.quiet(), g.cat(0, 138, 208, 0), g.cat(1, 120, 208, 0, 0)
    g.step(0, 2, p2=B), g.step(0, 8)
    check(g.w("score", 0) == 0, "points never go below zero")


def t_place():
    """two objects of a kind are not put side by side"""
    pairs = both = 0
    for room in range(5):
        g = Game()
        g.start(2, room)
        g.quiet()
        for _ in range(60):
            on = [(g.geo("sby", g.v("ob_slot", i)), g.geo("sbx", g.v("ob_slot", i)), g.v("ob_kind", i)) for i in range(10) if g.v("ob_state", i) == ON]
            near = [(a, b) for a in on for b in on if a[0] == b[0] and a[1] + 1 == b[1]]
            pairs, both = pairs + len(near), both + sum(a[2] == b[2] for a, b in near)
            for i in range(10):
                g.set("ob_state", 0, i), g.setw("ob_t", 2 + i, i)
            for s in range(32):
                g.set("slot_used", 0, s)
            g.step(0, 14)
    check(pairs > 300 and both <= pairs // 100, f"{both} of {pairs} neighbours are the same thing")


def t_poke():
    """each room's own trouble: a warning, then it is out and pokes the cat that stands there"""
    for room, name, x, top, gap in ((2, "the fish", 184, 176, 20), (0, "the gnome", 216, 160, 20), (1, "the gas flame", 168, 160, 20), (4, "the TV alien", 216, 144, 20),
                                  (3, "the computer's creature", 136, 144, 16), (3, "the printer's creature", 168, 160, 16)):
        g = Game()
        g.start(2, room)
        plat = next(p for p in range(1, g.geo("np", 0)) if g.geo("x0", p) < x < g.geo("x1", p) and g.geo("y", p) == top)
        for who in (0, 1):
            for p, y, want in ((plat, top, 90), (0, 208, 100)):
                g.quiet(), g.step(0, 30), g.quiet()
                g.cat(who, x, y, p), g.cat(1 - who, 40, 208, 0)
                for j in range(10):
                    g.set("ob_state", 0, j), g.setw("ob_t", 9999, j)
                for s in range(32):
                    g.set("slot_used", 0, s)
                g.setw("score", 100, 0), g.setw("score", 100, 1), g.setw("fi_t", 1)
                g.step(0, 3)
                f = g.f
                ok = g.v("fi_state") == 1
                if room == 3:
                    g.set("fi_plat", plat), g.set("fi_rim", top)
                g.set("fi_x", x)
                g.until(lambda: g.v("fi_state") == 3, 200)
                ok = ok and 50 <= g.f - f <= 75
                g.step(0, 10)
                ok = ok and (g.w("score", who), g.w("score", 1 - who)) == (want, 100) and g.until(lambda: g.v("fi_state") == 0, 120)
                check(ok and g.w("score", who) == want, f"{name}, cat {who} {'there: warned, then -10 once' if want == 90 else 'on the floor: safe'}")
            g.quiet(), g.step(0, 60), g.quiet()
            g.cat(who, x - gap, top, plat, 0), g.set("fi_rim", top), g.set("fi_x", x), g.set("fi_y", 16), g.set("fi_lean", 0), g.setw("fi_t", 60), g.set("fi_state", 3), g.setw("score", 100, who)
            g.step(n=2, **({"p1": B} if who == 0 else {"p2": B})), g.step(0, 9)
            check((g.v("fi_state") == 4) == (room != 1), "a paw sends it away" if room != 1 else "a paw does not put the flame out")


def t_ways(room=0):
    """the computer's cat finds the way from every platform to every shelf"""
    g = Game()
    g.start(1, room)
    g.step(0, 5)
    n, slow, bad, worst = g.geo("np", 0), [], [], 0
    slots = {g.geo("spl", s): s for s in range(g.geo("ns", 0))}
    for p in range(n):
        for q in range(1, n):
            if p == q:
                continue
            g.set("secs_left", 80), g.quiet()
            g.cat(0, 20 if p else 236, 208, 0)
            g.set("cat_inv", 255, 0)
            s = slots[q]
            for j in range(10):
                g.set("ob_state", 0, j), g.setw("ob_t", 9999, j)
            g.set("ob_slot", s), g.set("ob_px", g.geo("sbx", s) * 16 + 8), g.set("ob_py", g.geo("sby", s) * 16 + 8)
            g.set("ob_kind", 0), g.set("ob_hp", 1), g.set("ob_web", 0), g.set("ob_state", ON)
            g.cat(1, (g.geo("x0", p) + g.geo("x1", p)) // 2, g.geo("y", p), p)
            g.set("ai_tgt", 0, 1), g.set("ai_wait", 0, 1), g.setw("ai_left", 1200, 1)
            f = g.f
            for _ in range(1100):
                g.set("cat_inv", 255, 0)
                g.step(UP if g.f & 64 else 0)
                if g.v("ob_state") not in (ON, WOB):
                    break
            else:
                bad.append((p, q))
            worst = max(worst, g.f - f)
    check(not bad, f"every shelf reached from everywhere ({n * (n - 1) - n + 1} trips, slowest {worst / 60:.1f} s) {bad}")


def t_round(seed, room=0):
    rng = random.Random(seed)
    g = Game()
    g.start(1, room)
    f0, pad, bad, hist, web = g.f, 0, set(), 0, 0
    while g.v("state") in (PLAY,):
        if g.f % 12 == 0:
            pad = rng.choice([LEFT, RIGHT, LEFT | A, RIGHT | A, B, B, 0])
        g.step(pad)
        web |= any(g.v("ob_web", i) for i in range(10))
        for c in (0, 1):
            if not (12 <= g.v("cat_px", c) <= 244 and 15 < g.v("cat_fy", c) <= 208):
                bad.add("cat outside the room")
        sl = [g.v("ob_slot", i) for i in range(10) if g.v("ob_state", i) in (ON, WOB)]
        if len(sl) != len(set(sl)):
            bad.add("two objects in one place")
        if g.f - f0 > 60 * 120:
            break
    n = g.f - f0
    print(f"     {n} frames; MURIS (random) {g.w('score', 0)}, MINKA (computer) {g.w('score', 1)}, "
          f"knocked {g.v('st_broken', 0)}/{g.v('st_broken', 1)}, mice {g.v('st_mice', 0)}/{g.v('st_mice', 1)}, "
          f"fights {g.v('st_fights', 0)}/{g.v('st_fights', 1)}")
    check(not bad, f"nothing leaves the room or overlaps {bad or ''}")
    check(5390 <= n <= 5460, f"the round lasts 90 s: {n} frames, so {max(0, n - 5400)} slow ones")
    check(g.w("score", 1) >= 300, "the computer's cat plays")
    check(web, "cobwebs happen")
    check(g.until(lambda: g.v("state") == OVER, 200), "results")
    g.step(0, 90)
    g.press(START)
    check(g.v("state") == MENU, "and back to the menu")


def t_save():
    g = Game()
    g.start(1)
    g.setw("score", 1234, 0), g.set("secs_left", 1)
    g.until(lambda: g.v("state") == OVER, 300)
    check(g.w("best") == 1234, "a record is kept")
    g.nes.reset() if hasattr(g.nes, "reset") else None
    g.f = 0
    g.menu()
    check(g.w("best") == 1234, "and survives a reset")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--only", default="menu,rules,ways,round,ways1,round1,ways2,round2,ways3,round3,ways4,round4,poke,place,save")
    a = ap.parse_args()
    for t in a.only.split(","):
        print(f"-- {t}")
        if t[:4] == "ways":
            t_ways(int(t[4:] or 0))
        elif t[:5] == "round":
            t_round(a.seed, int(t[5:] or 0))
        else:
            globals()["t_" + t]()
    print("PASS" if not FAILS else f"FAIL: {len(FAILS)}: " + "; ".join(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
