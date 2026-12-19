#!/usr/bin/env python3
"""Gera src/sprites.h e src/rooms.h do Knight Lore MC-1000.

Arte e salas ORIGINAIS, desenhadas por primitivas neste script
(nenhum desenho, codigo ou dado do original). Sprites empacotados
em mascara+dados (1 bit/pixel, RG6): '#' branco, 'o' preto opaco,
'.' transparente. Salas: 48 (grade 8x6), 16 padroes de blocos.
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "src")


class Canvas:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.p = [["."] * w for _ in range(h)]

    def set(self, x, y, c="#"):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.p[y][x] = c

    def rect(self, x, y, w, h, c="#"):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                self.set(xx, yy, c)

    def frame(self, x, y, w, h, c="#"):
        self.rect(x, y, w, 1, c)
        self.rect(x, y + h - 1, w, 1, c)
        self.rect(x, y, 1, h, c)
        self.rect(x + w - 1, y, 1, h, c)

    def line(self, x0, y0, x1, y1, c="#"):
        steps = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(steps + 1):
            self.set(round(x0 + (x1 - x0) * i / steps),
                     round(y0 + (y1 - y0) * i / steps), c)

    def disc(self, cx, cy, r, c="#"):
        for y in range(cy - r, cy + r + 1):
            for x in range(cx - r, cx + r + 1):
                if (x - cx) ** 2 + (y - cy) ** 2 <= r * r + r // 2:
                    self.set(x, y, c)

    def outline(self):
        """Contorno preto opaco ao redor dos pixels brancos."""
        src = [row[:] for row in self.p]
        for y in range(self.h):
            for x in range(self.w):
                if src[y][x] == "#":
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        nx, ny = x + dx, y + dy
                        if 0 <= nx < self.w and 0 <= ny < self.h \
                                and src[ny][nx] == ".":
                            self.p[ny][nx] = "o"

    def rows(self):
        return ["".join(r) for r in self.p]


def pack(name, rows):
    h = len(rows)
    w = max(len(r) for r in rows)
    wb = (w + 7) // 8
    out = [w, h, wb]
    for r in rows:
        r = r.ljust(w, ".")
        mask = [0] * wb
        data = [0] * wb
        for x, ch in enumerate(r):
            if ch != ".":
                mask[x // 8] |= 0x80 >> (x & 7)
            if ch == "#":
                data[x // 8] |= 0x80 >> (x & 7)
        out += mask + data
    body = ",".join(str(b) for b in out)
    return "static const unsigned char spr_%s[] = {%s};\n" % (name, body)


# ---------------- personagens ----------------

def man(back, frame):
    """Sabreman proprio: chapeu, tunica, cinto, pernas animadas."""
    c = Canvas(16, 24)
    # chapeu de aba larga
    c.rect(3, 2, 10, 1)
    c.rect(5, 0, 6, 2)
    # cabeca
    c.rect(5, 3, 6, 4)
    if back:
        c.rect(5, 3, 6, 4, "#")
        c.rect(6, 4, 4, 2, "o")          # nuca/cabelo
    else:
        c.set(6, 5, "o"); c.set(9, 5, "o")   # olhos
        c.rect(7, 6, 2, 1, "o")              # boca/barba
    # torso (tunica) com cinto
    c.rect(4, 7, 8, 7)
    c.rect(4, 11, 8, 1, "o")
    c.set(7, 11); c.set(8, 11)           # fivela
    if back:
        c.rect(6, 8, 4, 3, "o")          # mochila
        c.set(7, 9); c.set(8, 9)
    else:
        c.line(7, 7, 7, 10, "o")         # abertura da tunica
    # bracos balancando
    swing = 1 if frame else -1
    c.line(4, 8, 2, 12 + swing)
    c.line(11, 8, 13, 12 - swing)
    c.set(2, 13 + swing); c.set(13, 13 - swing)
    # saia da tunica
    c.rect(4, 14, 8, 2)
    # pernas: frame 0 juntas, frame 1 passo aberto
    if frame == 0:
        c.rect(5, 16, 2, 6); c.rect(9, 16, 2, 6)
        c.rect(4, 22, 3, 1); c.rect(9, 22, 3, 1)   # botas
    else:
        c.line(6, 16, 3, 21); c.line(7, 16, 4, 21)
        c.line(9, 16, 12, 21); c.line(10, 16, 13, 21)
        c.rect(2, 22, 3, 1); c.rect(12, 22, 3, 1)
    c.outline()
    return c.rows()


def wolf(back, frame):
    """Lobo proprio, de perfil 3/4, focinho p/ direita."""
    c = Canvas(20, 16)
    # cauda levantada
    c.line(2, 6, 0, 2); c.line(3, 6, 1, 2); c.set(0, 1); c.set(1, 1)
    # corpo
    c.rect(3, 5, 11, 5)
    c.rect(4, 4, 9, 1)
    # pelo do dorso (serrilha)
    for x in range(4, 13, 2):
        c.set(x, 3)
    # cabeca
    c.rect(13, 3, 5, 5)
    c.rect(17, 5, 3, 2)                  # focinho
    c.set(19, 5, "o")                    # nariz
    c.set(15, 5, "o")                    # olho
    c.line(13, 3, 13, 0); c.line(14, 3, 14, 1)   # orelha
    c.line(16, 3, 16, 1)
    if back:
        c.rect(13, 3, 5, 2, "o")
    # pernas animadas
    if frame == 0:
        for x in (4, 7, 11, 13):
            c.rect(x, 10, 2, 5)
            c.rect(x, 15, 3, 1)
    else:
        c.line(5, 10, 2, 14); c.line(6, 10, 3, 14); c.rect(1, 15, 3, 1)
        c.line(8, 10, 10, 14); c.line(9, 10, 11, 14); c.rect(10, 15, 3, 1)
        c.line(12, 10, 9, 14); c.rect(8, 15, 3, 1)
        c.line(14, 10, 17, 14); c.line(15, 10, 18, 14); c.rect(17, 15, 3, 1)
    c.outline()
    return c.rows()


def wizard():
    c = Canvas(16, 26)
    c.line(8, 0, 5, 6); c.line(8, 0, 11, 6)     # chapeu pontudo
    c.rect(6, 2, 4, 4)
    c.rect(3, 6, 10, 1)                          # aba
    c.rect(5, 7, 6, 4)                           # rosto
    c.set(6, 8, "o"); c.set(9, 8, "o")
    c.rect(6, 10, 4, 6)                          # barba longa
    c.set(7, 12, "o"); c.set(8, 14, "o")
    c.rect(4, 11, 8, 12)                         # manto
    c.line(4, 11, 1, 16); c.line(11, 11, 14, 15)  # bracos
    c.line(14, 15, 14, 4)                        # cajado
    c.disc(14, 3, 1)                             # orbe do cajado
    for x, y in ((6, 17), (9, 19), (7, 21)):     # estrelas do manto
        c.set(x, y, "o")
    c.rect(3, 23, 10, 1)
    c.outline()
    return c.rows()


def cauldron(frame):
    c = Canvas(30, 22)
    # vapor
    if frame == 0:
        c.line(10, 4, 12, 1); c.line(19, 4, 17, 1)
    else:
        c.line(12, 4, 10, 1); c.line(17, 4, 19, 1)
    c.set(15, 0)
    # boca e corpo
    c.rect(4, 5, 22, 2)
    c.rect(6, 6, 18, 1, "o")             # liquido
    c.set(10, 6); c.set(18, 6)           # bolhas
    for y in range(7, 18):
        inset = 2 if y < 15 else 4 + (y - 15)
        c.rect(4 + inset, y, 22 - 2 * inset, 1)
    c.rect(8, 10, 3, 4, "o")             # brilho
    # pes e fogo
    c.rect(8, 18, 3, 2); c.rect(19, 18, 3, 2)
    c.line(11, 21, 14, 18); c.line(18, 21, 15, 18); c.set(14, 20); c.set(15, 19)
    c.outline()
    return c.rows()


# ---------------- inimigos ----------------

def ghost(frame):
    c = Canvas(16, 16)
    c.disc(8, 6, 6)
    c.rect(2, 6, 12, 6)
    for x in range(2, 14, 3):            # barra ondulada
        c.rect(x, 12, 2, 2 if (x // 3 + frame) % 2 else 3)
    c.disc(5, 6, 1, "o"); c.disc(10, 6, 1, "o")
    c.rect(7, 9, 2, 3, "o")              # boca
    c.outline()
    return c.rows()


def bat(frame):
    c = Canvas(18, 12)
    c.disc(9, 6, 3)
    c.set(8, 5, "o"); c.set(10, 5, "o")
    c.line(7, 3, 6, 1); c.line(11, 3, 12, 1)      # orelhas
    if frame == 0:                                # asas p/ cima
        c.line(6, 5, 0, 0); c.line(6, 7, 1, 3); c.line(3, 2, 2, 5)
        c.line(12, 5, 17, 0); c.line(12, 7, 16, 3); c.line(15, 2, 15, 5)
    else:                                         # asas p/ baixo
        c.line(6, 6, 0, 10); c.line(6, 8, 2, 10); c.line(3, 8, 3, 11)
        c.line(12, 6, 17, 10); c.line(12, 8, 15, 10); c.line(14, 8, 14, 11)
    c.outline()
    return c.rows()


def spider(frame):
    c = Canvas(18, 12)
    c.disc(9, 7, 4)
    c.disc(9, 7, 1, "o")
    c.set(7, 5, "o"); c.set(11, 5, "o")
    for i, dy in enumerate((-3, -1, 1, 3)):
        bend = 2 if (i + frame) % 2 else -1
        c.line(6, 7 + dy // 2, 2, 6 + dy + bend)
        c.line(2, 6 + dy + bend, 0, 9 + dy)
        c.line(12, 7 + dy // 2, 15, 6 + dy - bend)
        c.line(15, 6 + dy - bend, 17, 9 + dy)
    c.outline()
    return c.rows()


def skull(frame):
    c = Canvas(14, 14)
    c.disc(7, 6, 6)
    c.rect(4, 9, 6, 4)
    c.disc(4, 6, 2, "o"); c.disc(9, 6, 2, "o")
    c.set(7, 8, "o"); c.set(6, 9, "o"); c.set(8, 9, "o")
    for x in range(4, 10, 2):            # dentes
        c.line(x, 10, x, 12, "o")
    if frame:
        c.set(7, 1, "o"); c.set(8, 2, "o")   # rachadura
    c.outline()
    return c.rows()


# ---------------- objetos do caldeirao ----------------

def obj_icon(kind):
    c = Canvas(14, 14)
    if kind == 0:      # calice
        c.rect(3, 1, 8, 1); c.rect(3, 2, 8, 3); c.rect(5, 5, 4, 2)
        c.rect(6, 7, 2, 3); c.rect(4, 10, 6, 1); c.set(5, 3, "o")
    elif kind == 1:    # gema
        c.line(4, 2, 9, 2); c.line(4, 2, 2, 5); c.line(9, 2, 11, 5)
        c.line(2, 5, 6, 11); c.line(11, 5, 7, 11); c.line(2, 5, 11, 5)
        c.line(4, 2, 6, 11); c.line(9, 2, 7, 11)
    elif kind == 2:    # pocao
        c.rect(6, 0, 2, 2); c.rect(5, 2, 4, 2); c.disc(7, 8, 4)
        c.set(5, 7, "o"); c.set(8, 9, "o"); c.set(7, 6, "o")
    elif kind == 3:    # chave
        c.disc(4, 4, 3); c.disc(4, 4, 1, "o")
        c.line(6, 6, 11, 11); c.line(7, 7, 9, 5)
        c.line(9, 9, 11, 7); c.line(10, 10, 12, 8)
    elif kind == 4:    # coroa
        c.line(2, 10, 2, 4); c.line(2, 4, 5, 7); c.line(5, 7, 7, 3)
        c.line(7, 3, 9, 7); c.line(9, 7, 11, 4); c.line(11, 4, 11, 10)
        c.rect(2, 10, 10, 2); c.set(4, 11, "o"); c.set(7, 11, "o"); c.set(10, 11, "o")
    elif kind == 5:    # orbe
        c.disc(7, 6, 5); c.set(5, 4, "o"); c.set(6, 3, "o")
        c.rect(4, 11, 6, 1); c.rect(5, 12, 4, 1)
    elif kind == 6:    # anel
        c.disc(7, 8, 4); c.disc(7, 8, 2, "o")
        c.line(5, 2, 9, 2); c.line(5, 2, 7, 5); c.line(9, 2, 7, 5)
    elif kind == 7:    # espada
        c.line(3, 11, 10, 4); c.line(4, 11, 11, 4); c.line(10, 4, 11, 2)
        c.line(3, 8, 6, 11); c.line(2, 12, 3, 11); c.set(2, 12)
    elif kind == 8:    # escudo
        c.rect(3, 1, 8, 6)
        c.line(3, 7, 6, 11); c.line(10, 7, 7, 11)
        c.frame(4, 2, 6, 5, "o"); c.set(6, 4); c.set(7, 4)
    elif kind == 9:    # livro
        c.rect(3, 2, 8, 10); c.line(7, 2, 7, 11, "o")
        c.line(4, 4, 6, 4, "o"); c.line(8, 4, 10, 4, "o")
        c.line(4, 6, 6, 6, "o"); c.line(8, 6, 10, 6, "o")
    elif kind == 10:   # vela
        c.set(7, 1); c.disc(7, 3, 1)
        c.rect(5, 5, 4, 6); c.line(6, 5, 6, 8, "o")
        c.rect(3, 11, 8, 1)
    elif kind == 11:   # moeda
        c.disc(7, 7, 6); c.disc(7, 7, 4, "o"); c.disc(7, 7, 3)
        c.set(7, 7, "o")
    elif kind == 12:   # flor
        for dx, dy in ((0, -3), (-3, 0), (3, 0), (-2, 2), (2, 2)):
            c.disc(7 + dx, 5 + dy, 2)
        c.disc(7, 5, 1, "o")
        c.line(7, 8, 7, 12); c.line(7, 10, 4, 9); c.line(7, 11, 10, 10)
    else:              # cristal
        c.line(7, 0, 4, 5); c.line(7, 0, 10, 5)
        c.line(4, 5, 5, 12); c.line(10, 5, 9, 12); c.line(5, 12, 9, 12)
        c.line(7, 0, 7, 12); c.line(4, 5, 10, 5)
    c.outline()
    return c.rows()


# ---------------- salas ----------------
# '.' vazio  'a' degrau baixo(4) 'b' degrau(8) '1' bloco(12)
# '2' pilha(24) '3' torre(36) 'P' empurravel(12)
PATTERNS = [
    [  # 0: sala inicial (empurravel + escada + plataforma)
        "........",
        ".11.....",
        ".11.ab..",
        ".....P..",
        "..P.....",
        ".....11.",
        ".....11.",
        "........",
    ],
    [  # 1: caldeirao (centro livre p/ o caldeirao 2x2)
        "........",
        ".1....1.",
        "........",
        "........",
        "........",
        "........",
        ".1....1.",
        "........",
    ],
    [
        "........",
        "..222...",
        "..2.2...",
        "..222...",
        "........",
        ".P....P.",
        "........",
        "........",
    ],
    [
        "........",
        ".ab11...",
        "....11..",
        "......P.",
        ".P......",
        "...11ba.",
        "...11...",
        "........",
    ],
    [
        "........",
        ".1....1.",
        "........",
        "...22...",
        "...22...",
        "........",
        ".1....1.",
        "........",
    ],
    [
        "........",
        "..P..P..",
        "........",
        ".11111..",
        "........",
        "..P..P..",
        "........",
        "........",
    ],
    [
        "........",
        ".3......",
        "........",
        "....ab1.",
        "....111.",
        ".P......",
        "......3.",
        "........",
    ],
    [
        "........",
        "...11...",
        "...11...",
        "........",
        "........",
        "...11...",
        "...11...",
        "........",
    ],
    [
        "........",
        ".ab.....",
        "...11...",
        "....ab1.",
        ".P...11.",
        "........",
        "..222...",
        "........",
    ],
    [
        "........",
        ".P.P.P..",
        "........",
        "........",
        "..1111..",
        "........",
        ".P.P.P..",
        "........",
    ],
    [
        "........",
        "..1111..",
        "..1..1..",
        "..1..1..",
        "..1111..",
        "........",
        ".P....P.",
        "........",
    ],
    [
        "........",
        ".2....2.",
        "........",
        "...PP...",
        "...PP...",
        "........",
        ".2....2.",
        "........",
    ],
    [
        "........",
        "....ab..",
        "..11....",
        "..11.11.",
        ".....11.",
        ".P......",
        "....ba..",
        "........",
    ],
    [
        "........",
        ".111....",
        "........",
        "....222.",
        "....2.2.",
        "........",
        "....111.",
        "........",
    ],
    [
        "........",
        "..P.....",
        ".....P..",
        "...11...",
        "...11...",
        "..P.....",
        ".....P..",
        "........",
    ],
    [
        "........",
        ".ab11ba.",
        "........",
        "..3..3..",
        "........",
        ".P....P.",
        "........",
        "........",
    ],
]

COLS, ROWS = 8, 6
CAULDRON_ROOM = 3 + 2 * COLS      # (3,2)
START_ROOM = 3 + 3 * COLS         # (3,3), ao sul do caldeirao
# 14 objetos espalhados, longe do inicio; tile (tx,ty) livre no padrao
OBJECT_ROOMS = [0, 7, 40, 47, 5, 42, 16, 23, 32, 39, 2, 45, 21, 26]
OBJECT_TILES = [(5, 1), (2, 6), (5, 5), (1, 1), (6, 3), (1, 6), (6, 1),
                (1, 3), (6, 6), (2, 1), (5, 6), (6, 2), (1, 5), (6, 5)]


def room_table():
    rooms = []
    for ry in range(ROWS):
        for rx in range(COLS):
            rid = ry * COLS + rx
            if rid == START_ROOM:
                pat = 0
            elif rid == CAULDRON_ROOM:
                pat = 1
            else:
                pat = 2 + ((rx * 7 + ry * 11 + rx * ry * 3) % 14)
            dist = abs(rx - 3) + abs(ry - 3)
            if rid in (START_ROOM, CAULDRON_ROOM):
                enemies = 0
            elif dist <= 1:
                enemies = 1
            elif dist <= 3:
                enemies = 1 + (rid & 1)
            else:
                enemies = 2
            etype = (rx + ry * 2) % 4
            decor = (rx * 3 + ry * 5) % 4
            floor = (rx + ry) % 3
            rooms.append((pat, enemies, etype, decor, floor))
    return rooms


# ---------------- imagem-base da sala + cubos ----------------

def cube_sprite(h, pushable):
    c = Canvas(24, 13 + h)
    cx, cy = 12, 6
    for yy in range(4, h + 4, 4):
        c.rect(cx - 11, cy + yy, 11, 1)
        c.rect(cx + 1, cy + yy + 2, 11, 1)
    c.rect(cx - 12, cy, 1, h)
    c.rect(cx, cy + 6, 1, h)
    c.rect(cx + 11, cy, 1, h)
    for r in range(13):
        c.set(cx - 12 + r, cy + h + r // 2)
        c.set(cx + 12 - r, cy + h + r // 2)
    for r in range(-6, 7):
        w = 24 - abs(r) * 4
        if w <= 0:
            continue
        c.rect(cx - w // 2, cy + r, w, 1)
        if w > 2:
            c.set(cx - w // 2, cy + r, "o")
            c.set(cx + w // 2 - 1, cy + r, "o")
    if pushable:
        for i in range(-4, 5):
            c.set(cx + i, cy + i // 2, "o")
            c.set(cx + i, cy - i // 2, "o")
    return c.rows()


def room_base_image():
    """Paredes + piso (contorno) + saia, sem portas/decor/blocos.
    Linhas 12..171 da tela RG6 (160x32 bytes)."""
    W, H = 256, 192
    px = [[0] * W for _ in range(H)]

    def plot(x, y):
        if 0 <= x < W and 0 <= y < H:
            px[y][x] = 1

    def iso_x(x, y):
        d = x - y
        return 128 + ((2 * d + d) >> 2)

    def iso_y(x, y, z=0):
        s = x + y
        return 46 + ((2 * s + s) >> 3) - z

    for side in (0, 1):                 # paredes de fundo
        for u in range(97):
            bx = 128 - u if side == 0 else 128 + u
            by = 46 + u // 2
            plot(bx, by - 34)
            if u in (0, 96):
                for v in range(35):
                    plot(bx, by - v)
        for v in range(4, 34, 8):       # tijolos
            for u in range(3 if v & 8 else 0, 97, 6):
                bx = 128 - u if side == 0 else 128 + u
                by = 46 + u // 2
                plot(bx, by - v)
                plot(bx + 1, by - v)
        for u in range(12, 96, 12):
            bx = 128 - u if side == 0 else 128 + u
            by = 46 + u // 2
            for v in range(0, 34, 4):
                plot(bx, by - v)
    for ty in range(8):                 # piso: losangos
        for tx in range(8):
            cx = iso_x(tx * 16 + 8, ty * 16 + 8)
            cy = iso_y(tx * 16 + 8, ty * 16 + 8)
            for r in range(-6, 7):
                w = 24 - abs(r) * 4
                if w <= 0:
                    continue
                plot(cx - w // 2, cy + r)
                plot(cx + w // 2 - 1, cy + r)
    for side in (0, 1):                 # saia frontal
        for u in range(97):
            bx = 32 + u if side == 0 else 224 - u
            by = 94 + u // 2
            plot(bx, by)
            if u in (0, 12, 24, 36, 48, 60, 72, 84, 96):
                for v in range(12):
                    plot(bx, by + v)
            if u % 2 == 0:
                plot(bx, by + 12)
    out = []
    for y in range(12, 172):
        for xb in range(32):
            byte = 0
            for bit in range(8):
                if px[y][xb * 8 + bit]:
                    byte |= 0x80 >> bit
            out.append(byte)
    return out


def main():
    os.makedirs(SRC, exist_ok=True)
    sprites = []
    sprites.append(("man_f0", man(False, 0)))
    sprites.append(("man_f1", man(False, 1)))
    sprites.append(("man_b0", man(True, 0)))
    sprites.append(("man_b1", man(True, 1)))
    sprites.append(("wolf_f0", wolf(False, 0)))
    sprites.append(("wolf_f1", wolf(False, 1)))
    sprites.append(("wolf_b0", wolf(True, 0)))
    sprites.append(("wolf_b1", wolf(True, 1)))
    sprites.append(("wizard", wizard()))
    sprites.append(("cauldron0", cauldron(0)))
    sprites.append(("cauldron1", cauldron(1)))
    for i, fn in enumerate((ghost, bat, spider, skull)):
        sprites.append(("enemy%d_0" % i, fn(0)))
        sprites.append(("enemy%d_1" % i, fn(1)))
    for k in range(14):
        sprites.append(("obj%d" % k, obj_icon(k)))
    for h in (4, 8, 12, 24, 36):
        sprites.append(("cube%d" % h, cube_sprite(h, False)))
    sprites.append(("cube_push", cube_sprite(12, True)))

    with open(os.path.join(SRC, "sprites.h"), "w") as f:
        f.write("/* Gerado por tools/gen_data.py - arte original. */\n")
        for name, rows in sprites:
            f.write(pack(name, rows))
        f.write("static const unsigned char *const spr_man[4] = "
                "{spr_man_f0,spr_man_f1,spr_man_b0,spr_man_b1};\n")
        f.write("static const unsigned char *const spr_wolf[4] = "
                "{spr_wolf_f0,spr_wolf_f1,spr_wolf_b0,spr_wolf_b1};\n")
        f.write("static const unsigned char *const spr_enemy[8] = {"
                + ",".join("spr_enemy%d_%d" % (i, fr)
                           for i in range(4) for fr in range(2)) + "};\n")
        f.write("static const unsigned char *const spr_obj[14] = {"
                + ",".join("spr_obj%d" % k for k in range(14)) + "};\n")
        f.write("static const unsigned char *const spr_cube[6] = {"
                "spr_cube4,spr_cube8,spr_cube12,spr_cube24,"
                "spr_cube36,spr_cube_push};\n")
    base = room_base_image()
    with open(os.path.join(SRC, "room_base.h"), "w") as f:
        f.write("/* Gerado por tools/gen_data.py: paredes, piso e "
                "saia da sala (linhas 12..171, RG6). */\n")
        f.write("static const unsigned char room_base[%d] = {\n"
                % len(base))
        for i in range(0, len(base), 16):
            f.write(",".join(str(b) for b in base[i:i + 16]) + ",\n")
        f.write("};\n")

    rooms = room_table()
    # tile do objeto: preferido se livre, senao varre o interior
    obj_tiles = []
    for k, rid in enumerate(OBJECT_ROOMS):
        pat = rooms[rid][0]
        tx, ty = OBJECT_TILES[k]
        if PATTERNS[pat][ty][tx] != ".":
            found = None
            for yy in range(1, 7):
                for xx in range(1, 7):
                    if PATTERNS[pat][yy][xx] == ".":
                        found = (xx, yy)
            tx, ty = found
        assert PATTERNS[pat][ty][tx] == "."
        obj_tiles.append((tx, ty))
    with open(os.path.join(SRC, "rooms.h"), "w") as f:
        f.write("/* Gerado por tools/gen_data.py - salas originais.\n"
                " * 48 salas (8x6). Padroes 8x8: '.' vazio, 'a'/'b'\n"
                " * degraus, '1'/'2'/'3' blocos, 'P' empurravel. */\n")
        f.write("#define ROOM_COLS 8\n#define ROOM_ROWS 6\n")
        f.write("#define NROOMS 48\n")
        f.write("#define CAULDRON_ROOM %d\n" % CAULDRON_ROOM)
        f.write("#define START_ROOM %d\n" % START_ROOM)
        f.write("static const char *const room_patterns[16] = {\n")
        for pat in PATTERNS:
            f.write('    "' + "".join(pat) + '",\n')
        f.write("};\n")
        f.write("/* por sala: padrao, inimigos, tipo, decoracao, piso */\n")
        f.write("static const unsigned char room_table[NROOMS][5] = {\n")
        for r in rooms:
            f.write("    {%d,%d,%d,%d,%d},\n" % r)
        f.write("};\n")
        f.write("static const unsigned char obj_room0[14] = {"
                + ",".join(str(v) for v in OBJECT_ROOMS) + "};\n")
        f.write("static const unsigned char obj_tile0[14][2] = {"
                + ",".join("{%d,%d}" % t for t in obj_tiles) + "};\n")
    print("sprites.h e rooms.h gerados:", len(sprites), "sprites,",
          len(rooms), "salas")


if __name__ == "__main__":
    main()
