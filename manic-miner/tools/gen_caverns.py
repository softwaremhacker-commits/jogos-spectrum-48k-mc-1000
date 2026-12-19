#!/usr/bin/env python3
"""Gera src/caverns.h: 20 cavernas ORIGINAIS (layouts desenhados
para esta conversao, a partir apenas dos nomes/temas publicos das
cavernas classicas; nenhum mapa, codigo ou arte do original).
Verifica alcancabilidade aproximada (andar/cair/pular ate 3 fileiras
e 5 colunas) de itens e saida a partir do inicio.
"""
import os

NAMES = [
    "CENTRAL CAVERN", "THE COLD ROOM", "THE MENAGERIE",
    "ABANDONED URANIUM WORKINGS", "EUGENE'S LAIR",
    "PROCESSING PLANT", "THE VAT", "MINER WILLY MEETS THE KONG BEAST",
    "WACKY AMOEBATRONS", "THE ENDORIAN FOREST",
    "ATTACK OF THE MUTANT TELEPHONES", "RETURN OF THE ALIEN KONG BEAST",
    "ORE REFINERY", "SKYLAB LANDING BAY", "THE BANK",
    "THE SIXTEENTH CAVERN", "THE WAREHOUSE", "AMOEBATRONS' REVENGE",
    "SOLAR POWER GENERATOR", "THE FINAL BARRIER",
]
# nomes longos abreviados p/ caber na tela (declarado no README)
SHORT = {
    3: "ABANDONED URANIUM WORKINGS", 7: "WILLY MEETS THE KONG BEAST",
    10: "ATTACK OF MUTANT TELEPHONES", 11: "RETURN OF THE KONG BEAST",
}
# arquetipos: segmentos (fileira, x0, x1) de plataforma; chao na 15.
# Cadeia principal sobe de 3 em 3 fileiras com sobreposicao.
ARCH = [
    [(12,2,9),(12,20,29),(9,8,17),(6,2,10),(6,19,29),(3,10,20)],
    [(12,4,12),(12,22,29),(9,12,20),(9,2,8),(6,20,28),(3,8,18)],
    [(12,2,8),(12,23,29),(9,6,14),(9,17,25),(6,11,20),(3,4,12),(3,19,27)],
    [(12,6,15),(12,18,27),(9,2,10),(9,21,29),(6,8,23),(3,12,21)],
    [(12,10,21),(9,3,11),(9,20,28),(6,10,21),(3,3,11),(3,20,28)],
]
W, H = 32, 16

def build(i):
    g = [['.']*W for _ in range(H)]
    for y in range(H):
        g[y][0] = 'W'; g[y][W-1] = 'W'
    for x in range(W):
        g[0][x] = 'W'; g[15][x] = '#'
    segs = [list(s) for s in ARCH[i % 5]]
    # variacao deterministica: encurta/alonga segmentos secundarios
    for j, s in enumerate(segs):
        d = ((i * 7 + j * 3) % 5) - 2
        if j % 2 == 1:
            s[1] = max(1, s[1] + d)
        else:
            s[2] = min(30, s[2] + d)
    for (r, x0, x1) in segs:
        for x in range(x0, x1+1):
            g[r][x] = '#'
    # plataforma extra pequena em algumas cavernas
    if i % 3 == 1:
        r = 10 if (i // 3) % 2 == 0 else 7
        x0 = 3 + (i * 5) % 20
        for x in range(x0, x0+4):
            if g[r][x] == '.':
                g[r][x] = '#'
        segs.append([r, x0, x0+3])
    start = (2, 15)          # pes sobre o chao (fileira do piso)
    top = min(segs, key=lambda s: s[0])
    exit_ = (top[2]-1, top[0])
    if i % 5 == 4:
        exit_ = (top[1]+1, top[0])
    # itens: um por nivel (chao + plataformas), longe do inicio/saida
    items = []
    levels = [15, 12, 9, 6, 3]
    for li, r in enumerate(levels):
        cands = [(x, r) for (rr, x0, x1) in segs + [[15,1,30]]
                 if rr == r for x in range(x0+1, x1)
                 if abs(x-start[0]) > 3 and g[r-1][x] == '.' and g[r-2][x] == '.'
                 and not (r == exit_[1] and abs(x-exit_[0]) < 3)]
        if not cands:
            cands = [(15, r)]
        items.append(cands[(i*11 + li*7) % len(cands)])
    # recursos por caverna
    crumble = conveyor = hazard = mover = None
    if i >= 1:   # desmoronavel: trecho de uma plataforma intermediaria
        s = segs[1 + i % (len(segs)-1)]
        cx = (s[1]+s[2])//2
        for x in range(cx, min(cx+3, s[2]+1)):
            if all(abs(x-it[0]) > 1 or s[0] != it[1] for it in items):
                g[s[0]][x] = 'c'
        crumble = s[0]
    if i >= 2:   # esteira no chao (sentido alterna)
        ch = '>' if i % 2 == 0 else '<'
        for x in range(12, 20):
            g[15][x] = ch
        conveyor = ch
    if i >= 3:   # espinhos no chao, longe do inicio
        hx = 22 + (i % 5)
        for x in range(hx, hx+3):
            if g[15][x] == '#' and all(it != (x, 15) for it in items):
                g[15][x] = '^'
        hazard = hx
    if i % 4 == 3:  # plataforma movel horizontal sobre o chao
        mover = (8, 13, 22, 13, 1)   # x0,y(tile),x1,y, eixo horiz.
    if i % 7 == 6:  # plataforma movel vertical
        mover = (15, 12, 15, 6, 0)
    # paredes internas curtas (obstaculo) em cavernas avancadas
    if i >= 8 and i % 2 == 0:
        wx = 15 + (i % 7)
        for y in (13, 14):
            if g[y][wx] == '.':
                g[y][wx] = 'W'
    # inimigos: patrulha em segmentos (2 a 4), tipo tematico
    enemies = []
    n_en = 2 + (1 if i >= 5 else 0) + (1 if i >= 13 else 0)
    pool = [s for s in segs if s[2]-s[1] >= 6] + [[15, 8, 29]]
    for k in range(n_en):
        s = pool[(i + k*2) % len(pool)]
        lo, hi = s[1]+1, s[2]-1
        if s[0] == 15:
            lo = max(lo, 8)
        ex = lo + (i*3 + k*5) % max(1, hi-lo)
        enemies.append((ex, s[0], lo, hi, 1))  # eixo horizontal
    if i in (4, 13, 18):  # guardiao vertical (tematico)
        enemies.append((16, 6, 3, 12, 0))
    if i % 4 >= 2:  # espelha a caverna inteira
        g = [row[::-1] for row in g]
        start = (W-1-start[0], start[1])
        exit_ = (W-1-exit_[0], exit_[1])
        items = [(W-1-x, y) for x, y in items]
        enemies = [(W-1-x, y, W-1-hi, W-1-lo, ax)
                   for x, y, lo, hi, ax in enemies]
        if mover:
            mover = (W-1-mover[2], mover[1], W-1-mover[0], mover[3], mover[4])
    for (x, y) in items:
        g[y-1][x] = '*'
    air = 150 - i*2          # segundos x2 (decremento a cada 0,5 s)
    if air < 110:
        air = 110
    return dict(grid=[''.join(r) for r in g], start=start, exit=exit_,
                items=items, enemies=enemies, mover=mover, air=air,
                name=SHORT.get(i, NAMES[i]))

def reachable(c):
    g = c['grid']
    solid = set('#c<>W')
    # celula "em pe": piso solido em y+1, corpo livre em y e y-1
    def stand(x, y):
        return (0 < x < 31 and 1 <= y < 15 and g[y][x] not in solid
                and g[y-1][x] not in solid and g[y+1][x] in solid
                and g[y+1][x] != '^')
    s = (c['start'][0], c['start'][1]-1)
    seen = {s}; stack = [s]
    while stack:
        x, y = stack.pop()
        nxt = []
        for dx in (-1, 1):                      # andar / cair
            nx = x+dx
            for ny in range(y, 15):
                if stand(nx, ny):
                    nxt.append((nx, ny)); break
                if g[ny][nx] in solid:
                    break
        for dy in range(-3, 1):                 # pular (ate 3 fileiras)
            for dx in range(-5, 6):
                if stand(x+dx, y+dy):
                    nxt.append((x+dx, y+dy))
        for p in nxt:
            if p not in seen:
                seen.add(p); stack.append(p)
    def ok(cell):
        x, y = cell
        return any(abs(x-sx) <= 1 and abs((y-1)-sy) <= 1 for sx, sy in seen)
    return ok(c['exit']) and all(ok(it) for it in c['items'])

def main():
    cavs = [build(i) for i in range(20)]
    for i, c in enumerate(cavs):
        assert reachable(c), f"caverna {i+1} {c['name']} inalcancavel"
        assert sum(r.count('*') for r in c['grid']) == 5
    out = []
    out.append("/* caverns.h - GERADO por tools/gen_caverns.py; nao editar.")
    out.append(" * 20 cavernas originais: '#' solido 'c' desmoronavel")
    out.append(" * '<'/'>' esteira '^' espinhos 'W' parede '*' item. */")
    out.append("#define NCAV 20")
    out.append("static const char *cav_names[NCAV] = {")
    for c in cavs:
        out.append('    "%s",' % c['name'])
    out.append("};")
    out.append("static const char cav_maps[NCAV][16][33] = {")
    for c in cavs:
        out.append("  {")
        for r in c['grid']:
            out.append('    "%s",' % r)
        out.append("  },")
    out.append("};")
    out.append("struct cavmeta { unsigned char sx, sy, ex, ey, air, nen;")
    out.append("    signed char mx0, my0, mx1, my1, maxis; };")
    out.append("static const struct cavmeta cav_meta[NCAV] = {")
    for c in cavs:
        m = c['mover'] or (-1, -1, -1, -1, 0)
        out.append("    {%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d}," % (
            c['start'][0], c['start'][1], c['exit'][0], c['exit'][1],
            c['air'], len(c['enemies']), m[0], m[1], m[2], m[3], m[4]))
    out.append("};")
    out.append("struct enmeta { unsigned char x, y, lo, hi, axis; };")
    out.append("static const struct enmeta cav_enemies[NCAV][5] = {")
    for c in cavs:
        es = c['enemies'] + [(0,0,0,0,0)]*(5-len(c['enemies']))
        out.append("    {" + ",".join("{%d,%d,%d,%d,%d}" % e for e in es) + "},")
    out.append("};")
    path = os.path.join(os.path.dirname(__file__), "..", "src", "caverns.h")
    open(path, "w").write("\n".join(out) + "\n")
    print("caverns.h gerado; 20 cavernas alcancaveis, 5 itens cada")

if __name__ == "__main__":
    main()
