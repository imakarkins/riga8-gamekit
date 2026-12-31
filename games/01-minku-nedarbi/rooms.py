"""MINKU NEDARBI: the rooms (and the title picture), drawn with rectangles, and their platforms.

A room is a 256x240 picture in the console's terms: colour 0 is the wall (shared), and every
16x16 block uses one of the four background palettes. `plats` are what a cat can stand on
(x, width, y of the top), the floor first; objects stand on 16-pixel places on top of them.
"""
FLOOR = 208
TITLE = [0x0C, 0x0F, 0x18, 0x38,  0x0C, 0x0F, 0x21, 0x30,  0x0C, 0x0F, 0x28, 0x38,  0x0C, 0x0F, 0x15, 0x30]
EVENING = [0x0C, 0x0F, 0x18, 0x28,  0x0C, 0x0F, 0x21, 0x30,  0x0C, 0x0F, 0x2A, 0x36,  0x0C, 0x0F, 0x10, 0x30]

DAY = [0x31, 0x08, 0x18, 0x28,  0x31, 0x0F, 0x21, 0x30,  0x31, 0x0F, 0x1A, 0x36,  0x31, 0x0F, 0x10, 0x30]

K_EVENING = [0x0B, 0x0F, 0x18, 0x28,  0x0B, 0x0F, 0x21, 0x30,  0x0B, 0x0F, 0x16, 0x36,  0x0B, 0x0F, 0x10, 0x30]
K_DAY = [0x39, 0x08, 0x18, 0x28,  0x39, 0x0F, 0x21, 0x30,  0x39, 0x0F, 0x16, 0x36,  0x39, 0x0F, 0x10, 0x30]
B_EVENING = [0x03, 0x0F, 0x18, 0x28,  0x03, 0x0F, 0x21, 0x30,  0x03, 0x0F, 0x28, 0x30,  0x03, 0x0F, 0x10, 0x30]
B_DAY = [0x3C, 0x08, 0x18, 0x28,  0x3C, 0x0F, 0x21, 0x30,  0x3C, 0x0F, 0x28, 0x30,  0x3C, 0x0F, 0x10, 0x30]
S_EVENING = [0x08, 0x0F, 0x18, 0x28,  0x08, 0x0F, 0x21, 0x30,  0x08, 0x0F, 0x16, 0x36,  0x08, 0x0F, 0x10, 0x30]
S_DAY = [0x37, 0x08, 0x18, 0x28,  0x37, 0x0F, 0x21, 0x30,  0x37, 0x0F, 0x16, 0x36,  0x37, 0x0F, 0x10, 0x30]
V_EVENING = [0x01, 0x0F, 0x18, 0x28,  0x01, 0x0F, 0x21, 0x30,  0x01, 0x0F, 0x15, 0x35,  0x01, 0x0F, 0x10, 0x30]
V_DAY = [0x3A, 0x08, 0x18, 0x28,  0x3A, 0x0F, 0x21, 0x30,  0x3A, 0x0F, 0x15, 0x35,  0x3A, 0x0F, 0x10, 0x30]
W, BLU, RED, WHI = 0, 1, 2, 3       # palettes of the kitchen and the bathroom: wood, blue, red (or yellow), white


class Scene:
    def __init__(self):
        self.px = [[0] * 256 for _ in range(240)]
        self.at = [[None] * 16 for _ in range(15)]
        self.plats = [(0, 256, FLOOR)]
        self.taken = set()              # 16x16 blocks on a platform where no object fits

    def attr(self, x, y, w, h, p):
        for j in range(y // 16, (y + h - 1) // 16 + 1):
            for i in range(x // 16, (x + w - 1) // 16 + 1):
                assert self.at[j][i] in (None, p), ("two palettes in one block", i, j)
                self.at[j][i] = p

    def rect(self, x, y, w, h, c, p):
        self.attr(x, y, w, h, p)
        for j in range(y, y + h):
            for i in range(x, x + w):
                self.px[j][i] = c

    def box(self, x, y, w, h, p, fill=2, edge=1):
        self.rect(x, y, w, h, edge, p)
        self.rect(x + 1, y + 1, w - 2, h - 2, fill, p)

    def art(self, x, y, r, p):
        self.attr(x, y, len(r[0]), len(r), p)
        for j, l in enumerate(r):
            for i, ch in enumerate(l):
                if ch != ".":
                    self.px[y + j][x + i] = int(ch)

    def hud(self):
        """MURIS and the clock in white and grey (3), MINKA in the gold of the wood (0)"""
        self.attr(0, 0, 192, 32, 3)
        self.attr(192, 0, 64, 32, 0)

    # furniture
    def shelf(self, x, y, w):
        self.box(x, y, w, 6, 0)
        self.rect(x + 1, y + 1, w - 2, 1, 3, 0)
        for bx in (x + 5, x + w - 8):
            self.rect(bx, y + 6, 3, 4, 1, 0)
        self.plats.append((x, w, y))

    def floor(self):
        self.rect(0, 208, 256, 32, 2, 0)
        self.rect(0, 208, 256, 1, 1, 0)
        self.rect(0, 209, 256, 1, 3, 0)
        for y in (216, 224, 232):
            self.rect(0, y, 256, 1, 1, 0)
        for y, o in ((210, 40), (217, 24), (225, 56)):
            for x in range(o, 256, 64):
                self.rect(x, y, 1, 6 if y == 210 else 7, 1, 0)

    def wardrobe(self, x, y):
        self.box(x, y, 48, FLOOR - y, 0)
        self.rect(x + 1, y + 1, 46, 2, 3, 0)
        for dx in (4, 25):
            self.box(x + dx, y + 7, 19, 66, 0)
            self.rect(x + dx + 2, y + 9, 15, 1, 3, 0)
            self.rect(x + dx + 2, y + 9, 1, 60, 3, 0)
        self.rect(x + 20, y + 38, 2, 6, 3, 0)
        self.rect(x + 26, y + 38, 2, 6, 3, 0)
        self.plats.append((x, 48, y))

    def table(self, x, y, w):
        self.box(x, y, w, 7, 0)
        self.rect(x + 1, y + 1, w - 2, 1, 3, 0)
        self.box(x + 6, y + 6, 6, FLOOR - y - 6, 0)
        self.box(x + w - 12, y + 6, 6, FLOOR - y - 6, 0)
        self.plats.append((x, w, y))

    def drawers(self, x, y):
        self.box(x, y, 64, FLOOR - y, 0)
        self.rect(x + 1, y + 1, 62, 2, 3, 0)
        for dy in (6, 20, 34):
            self.box(x + 4, y + dy, 56, 12, 0)
            self.rect(x + 6, y + dy + 2, 52, 1, 3, 0)
            self.rect(x + 28, y + dy + 5, 8, 2, 3, 0)
        self.plats.append((x, 64, y))

    def window(self, x, y, day):
        if day:
            return self.window_day(x, y)
        r = lambda a, b, w, h, c: self.rect(x + a, y + b, w, h, c, 1)  # noqa: E731
        self.box(x, y, 64, 64, 1, 2, 1)
        r(2, 2, 60, 60, 3)
        r(5, 5, 54, 54, 2)
        for i in range(20):
            w = 1 + i // 4 * 2
            r(17 - w // 2, 12 + i, w, 1, 1)
        r(12, 32, 11, 27, 1)
        r(16, 36, 3, 4, 3)
        for a, h, w in ((5, 12, 7), (23, 16, 9), (34, 20, 12), (46, 14, 13)):
            r(a, 59 - h, w, h, 1)
        for a, b in ((26, 48), (38, 44), (42, 50), (50, 49), (54, 53), (7, 51)):
            r(a, b, 2, 2, 3)
        for j in range(-5, 6):
            for i in range(-5, 6):
                if i * i + j * j <= 26:
                    r(48 + i, 16 + j, 1, 1, 3)
        r(30, 5, 3, 54, 3)
        r(5, 30, 54, 3, 3)

    def window_day(self, x, y):
        """the same view in daylight: white houses, a sun and a cloud"""
        r = lambda a, b, w, h, c: self.rect(x + a, y + b, w, h, c, 1)  # noqa: E731
        self.box(x, y, 64, 64, 1, 2, 1)
        r(2, 2, 60, 60, 3)
        r(5, 5, 54, 54, 2)
        for i in range(20):
            w = 1 + i // 4 * 2
            r(17 - w // 2, 12 + i, w, 1, 1)
        for a, h, w in ((5, 11, 8), (22, 19, 10), (34, 20, 12), (46, 14, 13), (12, 27, 11)):
            r(a, 59 - h, w, h, 1)
            r(a + 1, 60 - h, w - 2, h - 1, 3)
        for a, b in ((16, 38), (8, 51), (25, 43), (37, 44), (41, 44), (49, 50)):
            r(a, b, 2, 3, 1)
        for j in range(-5, 6):
            for i in range(-5, 6):
                if i * i + j * j <= 26:
                    r(48 + i, 14 + j, 1, 1, 3)
        r(35, 24, 9, 2, 3)
        r(30, 5, 3, 54, 3)
        r(5, 30, 54, 3, 3)


def living_room(day):
    s = Scene()
    s.hud()
    s.window(96, 48, day)
    s.floor()
    s.wardrobe(0, 128)
    s.table(80, 176, 64)
    s.drawers(192, 160)
    for x, y, w in ((64, 144, 48), (144, 128, 48), (48, 96, 48), (192, 96, 48), (0, 64, 48), (160, 64, 32)):
        s.shelf(x, y, w)
    return s


def kitchen(day):
    s = Scene(); r, b, p = s.rect, s.box, s.plats.append
    s.hud()
    for y in range(208, 240, 16):                       # tiled floor
        for x in range(0, 256, 16):
            r(x, y, 16, 16, 3 if (x + y) // 16 % 2 else 2, WHI)
    r(0, 208, 256, 1, 1, WHI)
    b(0, 112, 48, 96, WHI, 3); r(1, 144, 46, 1, 1, WHI)     # fridge
    r(42, 128, 2, 12, 1, WHI); r(42, 150, 2, 16, 1, WHI); r(2, 204, 44, 3, 2, WHI); p((0, 48, 112))
    b(48, 176, 16, 5, W); b(50, 180, 3, 28, W); b(59, 180, 3, 28, W); r(52, 194, 8, 2, 1, W); p((48, 16, 176))   # stool
    b(64, 160, 80, 48, W); r(65, 161, 78, 3, 3, W); r(64, 164, 80, 1, 1, W)                 # counter
    for x in (68, 92, 116):
        b(x, 168, 24, 37, W); r(x + 2, 170, 20, 1, 3, W); r(x + 10, 174, 4, 2, 3, W)
    p((64, 80, 160))
    b(144, 160, 48, 48, WHI, 3); r(145, 164, 46, 1, 1, WHI)                                 # stove
    for x in (152, 160, 168, 176, 184): r(x, 166, 4, 4, 1, WHI)
    b(148, 174, 40, 26, WHI, 1); r(150, 176, 36, 2, 2, WHI); r(152, 182, 32, 14, 2, WHI); p((144, 48, 160))
    s.table(192 + 16, 176, 48)
    b(64, 80, 48, 32, W); r(65, 81, 46, 2, 3, W)                                            # wall cupboard
    for x in (67, 89): b(x, 86, 20, 23, W); r(x + 2, 88, 16, 1, 3, W)
    p((64, 48, 80))
    b(144, 96, 48, 6, WHI, 3); p((144, 48, 96))                                             # cooker hood
    for j in range(10): r(148 + j // 2, 102 + j, 40 - j // 2 * 2, 1, 2 if j < 9 else 1, WHI)
    for x, y, w in ((80, 128, 32), (0, 64, 32), (208, 128, 48), (208, 64, 48)): s.shelf(x, y, w)
    b(112, 56, 32, 48, BLU, 3); r(115, 59, 26, 42, 2, BLU)                                  # window
    if day:
        for j in range(-4, 5):
            for i in range(-4, 5):
                if i * i + j * j <= 17: r(134 + i, 66 + j, 1, 1, 3, BLU)
        b(116, 84, 9, 17, BLU, 3); b(124, 90, 16, 11, BLU, 3)
    else:
        for j in range(-4, 5):
            for i in range(-4, 5):
                if i * i + j * j <= 17 and (i + 3) ** 2 + (j + 1) ** 2 > 14: r(134 + i, 66 + j, 1, 1, 3, BLU)
        r(116, 84, 9, 17, 1, BLU); r(124, 90, 16, 11, 1, BLU)
        for x, y in ((119, 88), (130, 94), (135, 94)): r(x, y, 2, 2, 3, BLU)
    r(127, 59, 2, 42, 3, BLU); r(115, 78, 26, 2, 3, BLU)
    return s


def bathroom(day):
    s = Scene(); r, b, p = s.rect, s.box, s.plats.append
    s.hud()
    for y in range(208, 240, 8):                        # small blue and white tiles
        for x in range(0, 256, 8):
            r(x, y, 8, 8, 3 if (x + y) // 8 % 2 else 2, BLU)
    r(0, 208, 256, 1, 1, BLU)
    b(0, 160, 48, 48, WHI, 3); r(1, 169, 46, 1, 1, WHI)                                     # washing machine
    r(4, 163, 12, 4, 2, WHI); r(34, 163, 4, 4, 1, WHI); r(41, 163, 4, 4, 1, WHI); p((0, 48, 160))
    for j in range(-12, 12):
        for i in range(-12, 12):
            q = (2 * i + 1) ** 2 + (2 * j + 1) ** 2
            if q <= 580: r(24 + i, 188 + j, 1, 1, 1 if q > 480 or 220 < q <= 300 else 3 if q > 300 else 2, WHI)
    b(48, 176, 16, 32, W); r(49, 177, 14, 2, 3, W); r(49, 179, 14, 1, 1, W)                 # laundry basket
    for y in range(182, 206, 4):
        for x in range(50 + y // 4 % 2 * 2, 62, 4): r(x, y, 2, 2, 1, W)
    p((48, 16, 176))
    b(80, 160, 48, 7, WHI, 3); p((80, 48, 160))                                             # wash basin
    for j in range(11): r(82 + j, 167 + j, 44 - 2 * j, 1, 1 if j == 10 else 3 if j < 3 else 2, WHI)
    b(98, 177, 12, 31, WHI, 3); r(106, 178, 3, 29, 2, WHI)
    b(80, 96, 48, 48, BLU, 3); r(82, 98, 44, 1, 1, BLU); b(84, 101, 40, 39, BLU, 2)         # mirror cabinet
    for k in range(12): r(90 + k, 118 - k, 2, 1, 3, BLU); r(94 + k, 122 - k, 2, 1, 3, BLU)
    p((80, 48, 96))
    b(144, 176, 96, 6, WHI, 3); p((144, 96, 176))                                           # bathtub
    for j in range(20): r(147 + j // 5, 182 + j, 90 - j // 5 * 2, 1, 1 if j == 19 else 3 if j < 12 else 2, WHI)
    for j in range(20): r(147 + j // 5, 182 + j, 1, 1, 1, WHI); r(236 - j // 5, 182 + j, 1, 1, 1, WHI)
    for x in (156, 222): b(x, 201, 6, 7, WHI, 2)
    b(242, 84, 4, 124, WHI, 2); b(212, 84, 34, 4, WHI, 2); r(243, 85, 2, 5, 2, WHI)         # shower
    b(208, 88, 12, 4, WHI, 3)
    b(240, 154, 8, 5, WHI, 3)
    b(0, 64, 32, 48, WHI, 3); r(27, 68, 2, 40, 2, WHI); r(1, 72, 30, 1, 1, WHI)             # boiler
    b(10, 84, 10, 10, WHI, 2); r(14, 86, 1, 4, 1, WHI); r(5, 112, 3, 16, 1, WHI); r(23, 112, 3, 16, 1, WHI)
    p((0, 32, 64))
    for x, y, w in ((48, 128, 32), (48, 96, 16), (144, 128, 48), (160, 96, 32), (208, 64, 48)): s.shelf(x, y, w)
    b(160, 134, 16, 25, W, 3); r(161, 152, 14, 3, 2, W)           # towel
    for j in range(-15, 16):                                                                # round window
        for i in range(-15, 16):
            q = i * i + j * j
            if q <= 240:
                c = 1 if q > 205 else 3 if q > 140 else 2
                sun = (i - 4) ** 2 + (j + 3) ** 2 <= 14
                if q <= 140 and sun and (day or (i - 1) ** 2 + (j + 4) ** 2 > 11): c = 3
                r(128 + i, 48 + j, 1, 1, c, BLU)
    return s


def study(day):
    s = Scene(); r, b, p = s.rect, s.box, s.plats.append
    s.hud(); s.floor()
    b(48, 176, 32, 24, RED); r(50, 178, 28, 2, 3, RED); p((48, 32, 176))                     # armchair
    b(48, 188, 7, 16, RED); b(73, 188, 7, 16, RED); r(55, 192, 18, 1, 1, RED); r(51, 204, 4, 4, 1, RED); r(73, 204, 4, 4, 1, RED)
    b(0, 144, 48, 64, WHI); r(1, 145, 46, 2, 3, WHI); p((0, 48, 144))                       # filing cabinet
    for y in (152, 168, 184):
        b(4, y, 40, 14, WHI, 3); r(18, y + 4, 12, 3, 1, WHI)
    b(96, 176, 80, 8, W); r(97, 177, 78, 2, 3, W); p((96, 80, 176))                         # desk
    for x in (96, 152):
        b(x, 183, 24, 25, W)
        for y in (187, 197): b(x + 3, y, 18, 9, W); r(x + 10, y + 4, 4, 2, 3, W)
    b(208, 112, 48, 96, W); r(209, 113, 46, 2, 3, W); p((208, 48, 112))                     # bookcase
    for y in (120, 144, 168):
        r(211, y, 42, 21, 1, W)
        for k in (0, 1, 2):
            for dx, bw, h, c in ((0, 3, 15, 2), (4, 3, 18, 3), (8, 2, 13, 2), (11, 2, 17, 2)): r(212 + k * 14 + dx, y + 21 - h, bw, h, c, W)
    b(211, 192, 21, 14, W); b(232, 192, 21, 14, W); r(227, 198, 2, 3, 3, W); r(235, 198, 2, 3, 3, W)
    for x, y, w in ((176, 144, 32), (64, 112, 48), (128, 96, 48), (176, 64, 32), (80, 64, 32)): s.shelf(x, y, w)
    b(48, 128, 48, 32, BLU, 3); r(51, 131, 42, 26, 2, BLU)                                  # a map: the Gulf of Riga, land to the east
    for j in range(26):
        x0 = 22 - j // 3 if j < 12 else 18 + (j - 12) if j < 16 else 12 - (j - 16) // 2
        r(51 + x0, 131 + j, 42 - x0, 1, 3, BLU)
    r(73, 146, 3, 3, 1, BLU)
    b(112, 144, 32, 26, BLU, 3); b(115, 147, 26, 19, BLU, 2); p((112, 32, 144))             # computer
    for j, w in ((150, 14), (153, 9), (156, 17), (159, 6)): r(118, j, w, 1, 3, BLU)
    r(122, 170, 12, 3, 1, BLU); b(116, 172, 24, 4, BLU, 3)
    b(144, 160, 32, 16, WHI); r(145, 161, 30, 2, 3, WHI); r(148, 166, 24, 2, 1, WHI)        # printer, a sheet half out
    r(151, 167, 18, 7, 3, WHI); r(153, 169, 12, 1, 2, WHI); r(153, 171, 9, 1, 2, WHI); p((144, 32, 160))
    s.taken = {(k, 10) for k in range(7, 11)}               # they stand on the desk: no room for objects there
    b(216, 32, 32, 48, BLU, 3); r(219, 35, 26, 42, 2, BLU)                                  # window
    for j in range(-4, 5):
        for i in range(-4, 5):
            if i * i + j * j <= 17 and (day or (i + 3) ** 2 + (j + 1) ** 2 > 14): r(238 + i, 43 + j, 1, 1, 3, BLU)
    r(231, 35, 2, 42, 3, BLU); r(219, 55, 26, 2, 3, BLU)
    return s


def sitting_room(day):
    s = Scene(); r, b, p = s.rect, s.box, s.plats.append
    s.hud(); s.floor()
    b(80, 176, 96, 30, RED); r(82, 178, 92, 2, 3, RED); p((80, 96, 176))                    # sofa
    r(127, 180, 1, 12, 1, RED); r(88, 192, 80, 1, 1, RED); r(88, 193, 80, 1, 3, RED); r(127, 193, 1, 8, 1, RED); r(88, 201, 80, 1, 1, RED)
    for x in (80, 164): b(x, 184, 12, 22, RED); r(x + 2, 186, 8, 2, 3, RED)
    for x in (84, 168): r(x, 206, 4, 2, 1, RED)
    b(192, 192, 64, 16, W); r(193, 193, 62, 2, 3, W); b(196, 197, 26, 9, W); b(226, 197, 26, 9, W); r(207, 200, 4, 2, 3, W); r(237, 200, 4, 2, 3, W)
    b(192, 144, 64, 45, BLU, 1); r(194, 146, 60, 1, 3, BLU); r(216, 189, 16, 3, 1, BLU); p((192, 64, 144))   # the TV
    b(197, 150, 54, 34, BLU, 2, 3)
    for y, l in enumerate(TVMOUSE):                                                         # a mouse on the screen
        for x, ch in enumerate(l):
            if ch != ".": r(208 + x * 2, 156 + y * 2, 2, 2, int(ch), BLU)
    b(0, 144, 48, 64, W); r(1, 145, 46, 2, 3, W); p((0, 48, 144))                           # chest with a glass door and books
    r(3, 151, 42, 21, 1, W); r(3, 176, 42, 21, 1, W)
    for y in (151, 176):
        for k in (0, 1, 2):
            for dx, bw, h, c in ((0, 3, 15, 2), (4, 3, 18, 3), (8, 2, 13, 2), (11, 2, 17, 2)): r(4 + k * 14 + dx, y + 21 - h, bw, h, c, W)
    for x, y, w in ((64, 112, 48), (144, 112, 48), (16, 80, 32), (208, 80, 48), (160, 64, 32), (64, 64, 32)): s.shelf(x, y, w)
    b(112, 128, 32, 32, BLU, 3); r(115, 131, 26, 26, 2, BLU)                                # picture: a ship at sea
    r(115, 149, 26, 8, 3, BLU); r(120, 146, 16, 3, 1, BLU); r(127, 134, 1, 12, 1, BLU)
    for j in range(10): r(129, 135 + j, 1 + j * 2 // 3, 1, 3, BLU)
    b(112, 48, 32, 48, BLU, 3); r(115, 51, 26, 42, 2, BLU)                                  # window
    for j in range(-4, 5):
        for i in range(-4, 5):
            if i * i + j * j <= 17 and (day or (i + 3) ** 2 + (j + 1) ** 2 > 14): r(134 + i, 59 + j, 1, 1, 3, BLU)
    r(127, 51, 2, 42, 3, BLU); r(115, 71, 26, 2, 3, BLU)
    return s


TVMOUSE = ["................", "..33.....33.....", ".3333...3333....", ".33333333333....", "..333333333.....", "..331333133...3.",
           "..333333333..3..", "...3331333..33..", "....33333333....", "................"]


def title(glyph, objects, rows):
    """the logo in the kit's font, 4x, over a shelf"""
    s = Scene()
    for text, y in (("MINKU", 22), ("NEDARBI", 64)):
        x0 = 128 - len(text) * 16 + 4
        for dx, dy in ((3, 3), (0, 0)):         # a dark shadow, then the letters: cream over gold
            for k, ch in enumerate(text):
                g = glyph(ch)
                for j in range(8):
                    for i in range(8):
                        if g[j][i]:
                            s.rect(x0 + k * 32 + i * 4 + dx, y + j * 4 + dy, 4, 4, 1 if dx else 3 if j < 3 else 2, 2)
    s.shelf(32, 160, 192)
    s.floor()
    s.art(48, 144, rows(objects["lampa"][1]), 0)
    s.art(192, 144, rows(objects["vaze"][1]), 1)
    return s


# (drawing, its six objects lightest first, evening and day background palettes, what pokes the cats: which kind, on which platform)
ROOMS = [
    (living_room, ("kruze", "gramatas", "kaktuss", "pulkstenis", "vaze", "lampa"), EVENING, DAY, ("GNOME", (192, 64, 160))),
    (kitchen, ("ola", "piens", "ievarijums", "tejkanna", "katls", "tosteris"), K_EVENING, K_DAY, ("FIRE", (144, 48, 160))),
    (bathroom, ("pilite", "rullis", "birstes", "sampuns", "spainis", "spogulis"), B_EVENING, B_DAY, ("FISH", (144, 96, 176))),
    (study, ("zimuli", "papiri", "tinte", "telefons", "globuss", "rakstammasina"), S_EVENING, S_DAY, ("INVADER", (112, 32, 144))),
    (sitting_room, ("pults", "spilvens", "foto", "radio", "svecturis", "akvarijs"), V_EVENING, V_DAY, ("ALIEN", (192, 64, 144))),
]
