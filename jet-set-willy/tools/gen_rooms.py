#!/usr/bin/env python3
"""Gera src/rooms.h do Jet Set Willy MC-1000: 40 salas (8x5),
layouts originais deterministicos. Tile 32x20 por sala.
Plataforma: {x,y,len,tipo} tiles. Tipos: 1 solido 2 plataforma
3 esteira esq 4 esteira dir 5 fragil 6 perigo 7 escada(sobe p/ dir)
Guardiao: {x,y,x2,y2,tipo,vel} em unidades logicas (x: 0..255,
y: pixels relativos ao topo da sala 0..160); patrulha entre os
dois pontos. Item: {x,y,tipo} unidades/pixels relativos.
Decor: {x,y,tipo} tiles.
"""
import random

NAMES = [
 "TORRE OESTE","TELHADO OESTE","CHAMINE ALTA","TELHADO LESTE",
 "TORRE LESTE","OBSERVATORIO","MIRANTE","CAIXA DE AGUA",
 "QUARTO PRINCIPAL","BANHEIRO","QUARTO DE HOSPEDES","BIBLIOTECA",
 "SALA DE MUSICA","GALERIA DE QUADROS","QUARTO DAS CRIANCAS","SOTAO DE BRINQUEDOS",
 "HALL SUPERIOR","ESCADARIA","SALA DE JANTAR","COZINHA",
 "DESPENSA","LAVANDERIA","SALA DE JOGOS","ESTUDIO",
 "HALL DE ENTRADA","SALA DE ESTAR","SALA DE TV","GARAGEM",
 "OFICINA","JARDIM DE INVERNO","PISCINA COBERTA","SAUNA",
 "ADEGA","PORAO OESTE","FORNALHA","TUNEL DE SERVICO",
 "CISTERNA","MINA VELHA","GRUTA","CAMARA DO TESOURO",
]
# tema de cor/decor por sala (0..7)
THEME = [4,4,4,4,4,5,4,5, 0,1,0,2,3,2,0,3, 2,2,3,3,3,1,3,2,
         2,0,0,6,6,7,1,1, 6,6,6,6,1,6,6,5]
BED_ROOM, START_ROOM = 8, 9

rooms = []
total_items = 0
for idx in range(40):
    row, col = divmod(idx, 8)
    rng = random.Random(1000 + idx * 77)
    plats = []
    # cadeia principal de plataformas: linhas 16,13,10,7,4
    # x alterna com sobreposicao p/ salto viavel (salto ~32px,
    # alcance horizontal ~8 tiles)
    arch = idx % 4
    if arch == 0:
        xs = [2, 10, 18, 10, 3]
    elif arch == 1:
        xs = [20, 12, 4, 12, 21]
    elif arch == 2:
        xs = [8, 16, 8, 16, 8]
    else:
        xs = [14, 6, 14, 6, 14]
    rows = [16, 13, 10, 7, 4]
    chain = []
    for i, (x, y) in enumerate(zip(xs, rows)):
        ln = rng.choice([7, 8, 8, 9])
        x = max(1, min(31 - ln, x + rng.choice([-1, 0, 0, 1])))
        typ = 2
        # variedade: esteira numa linha, fragil noutra (por sala)
        if i == idx % 5 and idx % 3 == 0:
            typ = 3 if (idx // 3) % 2 == 0 else 4
        elif i == (idx + 2) % 5 and idx % 4 == 1:
            typ = 5
        plats.append((x, y, ln, typ))
        chain.append((x, y, ln))
    # plataforma extra lateral (decor/item) em algumas salas
    if idx % 2 == 0:
        ex = 24 if xs[2] < 12 else 1
        plats.append((ex, 13, 6, 2))
        chain.append((ex, 13, 6))
    if idx % 5 == 3:
        ex = 1 if xs[0] > 12 else 25
        plats.append((ex, 10, 6, 5 if idx % 10 == 3 else 2))
        chain.append((ex, 10, 6))
    # escada: degraus subindo do chao a 1a plataforma (salas pares
    # de certo padrao) - tiles tipo 7 em diagonal
    stairs = []
    if idx % 4 == 2:
        sx = 26 if xs[0] < 12 else 2
        d = -1 if sx > 12 else 1
        for s in range(3):
            stairs.append((sx + d * s, 18 - s, 1, 7))
    # perigo no chao (fogo/espinhos) longe das bordas
    hazards = []
    if idx % 3 == 2:
        hx = rng.choice([8, 14, 20])
        hazards.append((hx, 18, rng.choice([2, 3]), 6))
    if idx % 7 == 5:
        hazards.append((rng.choice([5, 24]), 18, 2, 6))
    # aberturas: teto (se ha sala acima) sobre a plataforma alta;
    # chao (se ha sala abaixo) deslocada
    top_gap = -1
    if row > 0:
        top_gap = max(1, min(27, xs[4] + 2))
    bot_gap = -1
    if row < 4:
        bot_gap = rng.choice([3, 12, 21, 26])
        if abs(bot_gap - (top_gap if top_gap >= 0 else -99)) < 6:
            bot_gap = (bot_gap + 13) % 27 + 1
    # corda em algumas salas: x em tiles, do teto ate perto do chao
    rope = -1
    if idx % 4 == 0:
        rope = rng.choice([6, 15, 25])
    # guardioes: 1-3, patrulha numa plataforma da cadeia ou chao;
    # alguns verticais
    guards = []
    ng = 1 + (idx % 3 == 0) + (idx % 5 == 4)
    if idx == BED_ROOM:
        ng = 1  # Maria
    used = set()
    for g in range(ng):
        if idx == BED_ROOM:
            # Maria guarda a cama (plataforma esquerda linha 16
            # forcada abaixo): patrulha curta no chao a direita dela
            guards.append((72, 138, 104, 138, 8, 10))
            break
        if g == 1 and idx % 6 == 3:
            # vertical
            gx = rng.choice([40, 120, 200])
            guards.append((gx, 30, gx, 110, rng.randrange(8), 9))
            continue
        pi = rng.randrange(len(chain))
        if pi in used:
            pi = (pi + 1) % len(chain)
        used.add(pi)
        px, py, pl = chain[pi]
        gy = py * 8 - 14
        gx0 = px * 8 + 2
        gx1 = (px + pl) * 8 - 16
        if gx1 - gx0 < 24:
            gx1 = gx0 + 24
        guards.append((gx0, gy, gx1, gy, rng.randrange(8),
                       rng.choice([8, 10, 12])))
    # itens: 1 ou 2 sobre plataformas
    items = []
    ni = 2 if idx % 3 != 1 else 1
    if idx == BED_ROOM:
        ni = 1
    for k in range(ni):
        pi = (idx * 2 + k * 3) % len(chain)
        px, py, pl = chain[pi]
        ix = (px + 1 + (idx + k * 2) % max(1, pl - 2)) * 8
        items.append((ix, py * 8 - 10, (idx + k * 3) % 8))
    total_items += len(items)
    # decor: 3 objetos (janela/quadro/planta etc por tema)
    decor = []
    for d in range(3):
        decor.append((2 + (idx * 7 + d * 9) % 27,
                      2 + (idx + d * 5) % 12,
                      (THEME[idx] + d) % 8))
    rooms.append(dict(plats=plats + stairs + hazards, guards=guards,
                      items=items, decor=decor, top=top_gap,
                      bot=bot_gap, rope=rope))

# quarto principal: cama sobre plataforma forcada a esquerda
# (cadeia arch0 xs[0]=2 linha16 ja serve); item longe da cama ok

out = []
out.append("/* Gerado por tools/gen_rooms.py - layouts originais,")
out.append(" * 40 salas 8x5. Nao editar a mao; regenerar. */")
out.append("#define ROOM_COUNT 40")
out.append("#define ITEM_TOTAL %d" % total_items)
out.append("#define START_ROOM %d" % START_ROOM)
out.append("#define BED_ROOM %d" % BED_ROOM)
out.append("struct plat { unsigned char x, y, len, type; };")
out.append("struct guard { unsigned char x, y, x2, y2, type, speed; };")
out.append("struct ritem { unsigned char x, y, type; };")
out.append("struct decor { unsigned char x, y, type; };")
out.append("struct room {")
out.append("    const char *name;")
out.append("    unsigned char theme, top_gap, bot_gap, rope;")
out.append("    unsigned char nplat, nguard, nitem, ndecor;")
out.append("    const struct plat *plats;")
out.append("    const struct guard *guards;")
out.append("    const struct ritem *items;")
out.append("    const struct decor *decors;")
out.append("};")
for i, r in enumerate(rooms):
    out.append("static const struct plat plats%d[] = { %s };" % (
        i, ", ".join("{%d,%d,%d,%d}" % p for p in r["plats"])))
    out.append("static const struct guard guards%d[] = { %s };" % (
        i, ", ".join("{%d,%d,%d,%d,%d,%d}" % g for g in r["guards"])))
    out.append("static const struct ritem items%d[] = { %s };" % (
        i, ", ".join("{%d,%d,%d}" % it for it in r["items"])))
    out.append("static const struct decor decors%d[] = { %s };" % (
        i, ", ".join("{%d,%d,%d}" % d for d in r["decor"])))
out.append("static const struct room rooms[ROOM_COUNT] = {")
for i, r in enumerate(rooms):
    out.append('    { "%s", %d, %d, %d, %d, %d, %d, %d, %d,'
               ' plats%d, guards%d, items%d, decors%d },' % (
        NAMES[i], THEME[i],
        r["top"] & 0xFF, r["bot"] & 0xFF, r["rope"] & 0xFF,
        len(r["plats"]), len(r["guards"]), len(r["items"]),
        len(r["decor"]), i, i, i, i))
out.append("};")
open("/home/hatch/workspace/proactivity/spectrum-48k-mc1000-github/"
     "trabalho/jet-set-willy/src/rooms.h", "w").write("\n".join(out) + "\n")
print("salas=40 itens=", total_items)
print("cordas:", [i for i, r in enumerate(rooms) if r["rope"] >= 0])
print("esteiras:", [i for i, r in enumerate(rooms)
                     if any(p[3] in (3, 4) for p in r["plats"])])
print("frageis:", [i for i, r in enumerate(rooms)
                    if any(p[3] == 5 for p in r["plats"])])
print("escadas:", [i for i, r in enumerate(rooms)
                    if any(p[3] == 7 for p in r["plats"])])
print("guardioes total:", sum(len(r["guards"]) for r in rooms))
