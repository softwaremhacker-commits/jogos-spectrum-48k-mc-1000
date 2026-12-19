#!/usr/bin/env python3
"""Smoke test do Manic Miner MC-1000 (ROM B + PL48, 48 KB).

Uso: smoke_z80.py <binario-sem-extensao> <rg6|cg6>
Ex.: smoke_z80.py manic-rg6 rg6 (gera preview-rg6.png e
     preview-title-rg6.png na pasta atual)

Emulador Z80 generico configurado para 48 KB: binario gaming em
0x0100 (entrada 0x0200), pilha no topo da PL48, AY-3-8910 com a
direcao do reg7 imposta (comecando errada de proposito), porta
0x80 e IRQ de 368 Hz. Variaveis lidas do .map do build (-m).

Cenarios:
  1. titulo -> M comeca (teclado): anda O/P, pula e pousa, pega
     item, completa as 20 cavernas pela saida (com testes de
     piso desmoronavel na 2, esteira na 3 e plataforma movel
     na 4), vitoria ao fim da 20.
  2. guardiao mata e renasce; queda alta mata; ar acabando mata;
     ultima vida = fim de jogo e fogo volta ao titulo.
  3. fogo do joystick comeca: direita e pulo pelo fogo.
"""
import os
import re
import sys
import z80

BIN = sys.argv[1] if len(sys.argv) > 1 else "manic-rg6"
MODE = sys.argv[2] if len(sys.argv) > 2 else "rg6"
RG6 = MODE == "rg6"
SCR_W = 256 if RG6 else 128
VIDEO_PORT = 0x9E if RG6 else 0x98

symbols = {}
try:
    for line in open(BIN + ".map"):
        mm = re.match(r"(_\w+)\s+=\s+\$([0-9A-Fa-f]+)", line)
        if mm:
            symbols[mm.group(1)] = int(mm.group(2), 16)
except OSError:
    pass
for name in ("_score", "_lives", "_cavern", "_items_left", "_air",
             "_game_state", "_deaths", "_completed", "_willy_x",
             "_willy_y", "_willy_fy", "_dbg_exit_x", "_dbg_exit_y",
             "_dbg_enemy_x", "_dbg_enemy_y", "_dbg_mover_x",
             "_dbg_mover_y", "_crumble_gone", "_conveyor_pushes",
             "_on_mover", "_jumps", "_invuln",
             "_control_joystick_mode"):
    if name not in symbols:
        print("SMOKE TEST: FALHOU (sem simbolo", name,
              "no .map; rode ./build.sh)")
        sys.exit(1)


class Sim:
    def __init__(self):
        self.m = z80.Z80Machine()
        self.m.set_memory_block(0x0100, open(BIN, "rb").read())
        self.m.set_memory_block(0x0038,
                                bytes([0xC3, 0x3B, 0x00, 0xED, 0x4D]))
        self.m.pc = 0x0200
        self.m.sp = 0xBFFF          # topo dos 48 KB (PL48)
        self.ay_reg = 0
        self.ay_regs = [0] * 16
        self.ay_regs[7] = 0xFF      # direcao errada de proposito
        self.keylatch = 0xFF
        self.video_mode = None
        self.pressed = {line: 0 for line in range(8)}
        self.reg7_writes = 0
        self.direction_violations = 0
        self.m.set_output_callback(self.on_output)
        self.m.set_input_callback(self.on_input)

    def on_output(self, port, value):
        port &= 0xFF
        if port == 0x80:
            self.video_mode = value
        elif port == 0x20:
            self.ay_reg = value & 0x0F
        elif port == 0x60:
            reg = self.ay_reg
            if reg == 7:
                self.reg7_writes += 1
            if reg == 14:
                if self.ay_regs[7] & 0x40:
                    self.keylatch = value
                else:
                    self.direction_violations += 1
            self.ay_regs[reg] = value

    def on_input(self, port):
        port &= 0xFF
        if port == 0x40:
            if self.ay_reg == 15:
                if self.ay_regs[7] & 0x80:
                    self.direction_violations += 1
                    return self.ay_regs[15]
                data = 0xFF
                for line, mask in self.pressed.items():
                    if not (self.keylatch >> line) & 1:
                        data &= ~mask
                return data & 0xFF
            return self.ay_regs[self.ay_reg]
        return 0xFF

    def run(self, sec, sample=None):
        steps = int(sec * 368)
        for i in range(steps):
            self.m.ticks_to_stop = 3579545 // 368
            self.m.run()
            self.m.on_handle_active_int()
            if sample is not None and i % 6 == 0:
                sample(self)

    def press(self, line, mask, sec=0.3):
        self.pressed[line] = mask
        self.run(sec)
        self.pressed[line] = 0
        self.run(0.3)

    def hold(self, line, mask, sec):
        self.pressed[line] = mask
        self.run(sec)
        self.pressed[line] = 0

    def var(self, name):
        addr = symbols[name]
        value = self.m.memory[addr] | (self.m.memory[addr + 1] << 8)
        return value - 0x10000 if value & 0x8000 else value

    def poke(self, name, value):
        addr = symbols[name]
        self.m.memory[addr] = value & 0xFF
        self.m.memory[addr + 1] = (value >> 8) & 0xFF

    def pixel(self, x, y):
        b = self.m.memory[0x8000 + y * 32 + (x // (8 if RG6 else 4))]
        if RG6:
            return (b >> (7 - (x & 7))) & 1
        return (b >> (6 - (x & 3) * 2)) & 3

    def nonbg(self, y0=0, y1=192):
        bg = 0 if RG6 else 2
        return sum(1 for y in range(y0, y1) for x in range(SCR_W)
                   if self.pixel(x, y) != bg)


PALETTE = ([(0, 0, 0), (255, 255, 255)] if RG6 else
           [(0, 190, 0), (255, 230, 0), (0, 0, 200), (240, 30, 30)])


def save_png(sim, path):
    from PIL import Image
    img = Image.new("RGB", (SCR_W, 192))
    img.putdata([PALETTE[sim.pixel(x, y)]
                 for y in range(192) for x in range(SCR_W)])
    img = img.resize((768, 576), Image.NEAREST)
    img.save(path)
    print(path, "atualizado")


checks = []


def check(name, ok, detail=""):
    checks.append(ok)
    print(("OK  " if ok else "FALHA"), name, detail)


def poke_hold(sim, values, sec=0.25):
    sim.run(sec, sample=lambda s: [s.poke(k, v)
                                   for k, v in values.items()])


def wait_for(sim, pred, sec=10.0, hold=None):
    for _ in range(int(sec * 10)):
        if hold:
            poke_hold(sim, hold, 0.1)
        else:
            sim.run(0.1)
        if pred(sim):
            return True
    return pred(sim)


def press_until(sim, line, mask, pred, tries=8):
    for _ in range(tries):
        if pred(sim):
            return True
        sim.press(line, mask, 0.4)
    return pred(sim)


def teleport(sim, x, y, sec=0.2):
    poke_hold(sim, {"_invuln": 500, "_willy_x": x, "_willy_y": y,
                    "_willy_fy": y << 4}, sec)


def wait_drawn(sim):
    # game_state/cavern mudam antes do desenho estatico (~1 s):
    # espera a tela limpar e a caverna aparecer inteira
    wait_for(sim, lambda s: s.nonbg(24, 152) < SCR_W * 8, 6,
             hold={"_invuln": 500})
    wait_for(sim, lambda s: s.nonbg(24, 152) > SCR_W * 27, 15,
             hold={"_invuln": 500})
    sim.run(0.3)


def complete_current(sim):
    """Poe Willy na saida com os itens zerados e espera avancar."""
    cav = sim.var("_cavern")
    ex, ey = sim.var("_dbg_exit_x"), sim.var("_dbg_exit_y")
    for _ in range(40):
        if sim.var("_game_state") == 3:
            break
        teleport(sim, ex, ey + 2, 0.15)
        sim.poke("_items_left", 0)
        sim.poke("_air", 20)
    ok = wait_for(sim, lambda s: s.var("_cavern") != cav
                  or s.var("_game_state") == 5, 10,
                  hold={"_invuln": 500})
    if ok and sim.var("_game_state") == 1:
        wait_drawn(sim)
    return ok


# ---------- cenario 1: titulo, teclado, item, 20 cavernas
size = os.path.getsize(BIN + ".bin")
check("binario exige PL48 (>16 KB) e cabe abaixo da VRAM",
      16384 < size < 0x8000 - 0x0100, "%d bytes" % size)
sim = Sim()
sim.run(4)
check("video %s (porta 0x80=0x%02X)" % (MODE.upper(), VIDEO_PORT),
      sim.video_mode == VIDEO_PORT, hex(sim.video_mode or 0))
check("reg7 configurado (IOA saida, IOB entrada)",
      (sim.ay_regs[7] & 0xC0) == 0x40, hex(sim.ay_regs[7]))
check("sem violacao de direcao do AY", sim.direction_violations == 0,
      str(sim.direction_violations))
mem = sim.m.memory
check("modo de jogo: pagina 0x0100 inicializada",
      mem[0x103] == 0xFF and mem[0x104] == 0x01 and mem[0x106] == 0x00
      and mem[0x11B] == 0xFF and mem[0x120] == 0xC9
      and mem[0x125] == 0xFF and mem[0x130] == 0xC9
      and mem[0x163] == 0x00 and mem[0x164] == 0x80)
check("vetor IM1 aponta para a IRQ propria",
      mem[0x38] == 0xC3 and (mem[0x39] | (mem[0x3A] << 8)) != 0x003B,
      hex(mem[0x39] | (mem[0x3A] << 8)))
check("pilha no topo da PL48 (48 KB)", sim.m.sp > 0xB000,
      hex(sim.m.sp))
check("tela de titulo desenhada", sim.nonbg() > 1500,
      str(sim.nonbg()))
save_png(sim, "preview-title-%s.png" % MODE)

press_until(sim, 5, 0x02, lambda s: s.var("_game_state") == 1)
wait_drawn(sim)
check("M comeca no modo teclado, caverna 1, 3 vidas, 5 itens, ar",
      sim.var("_control_joystick_mode") == 0
      and sim.var("_game_state") == 1 and sim.var("_cavern") == 1
      and sim.var("_lives") == 3 and sim.var("_items_left") == 5
      and sim.var("_air") > 100,
      "cav=%d vidas=%d itens=%d ar=%d" % (sim.var("_cavern"),
      sim.var("_lives"), sim.var("_items_left"), sim.var("_air")))
check("caverna desenhada (plataformas/nome/ar)", sim.nonbg(24, 192) > 800,
      str(sim.nonbg(24, 192)))

x0, y0 = sim.var("_willy_x"), sim.var("_willy_y")
sim.hold(0, 0x04, 0.6)              # P direita
check("P anda p/ direita", sim.var("_willy_x") >= x0 + 10,
      "x %d -> %d" % (x0, sim.var("_willy_x")))
peak = sim.var("_willy_x")
sim.hold(7, 0x02, 1.0)              # O esquerda
check("O anda p/ esquerda", sim.var("_willy_x") <= peak - 10,
      "x -> %d" % sim.var("_willy_x"))
sim.poke("_invuln", 500)
j0 = sim.var("_jumps")
miny = [y0]
sim.pressed[5] = 0x02
sim.run(1.2, sample=lambda s: miny.__setitem__(
    0, min(miny[0], s.var("_willy_y"))))
sim.pressed[5] = 0
check("M pula (sobe)", sim.var("_jumps") > j0 and miny[0] <= y0 - 12,
      "y %d -> min %d" % (y0, miny[0]))
check("pousa de volta (chao ou plataforma)", wait_for(
      sim, lambda s: s.var("_willy_y") >= miny[0] + 10, 3),
      "y -> %d" % sim.var("_willy_y"))

# item do chao da caverna 1 em (6,15): Willy sobre ele
teleport(sim, 6 * 8, 130, 0.3)
check("recolhe item e pontua 100", sim.var("_items_left") == 4
      and sim.var("_score") >= 100,
      "itens=%d pontos=%d" % (sim.var("_items_left"),
      sim.var("_score")))
best = (0, None)
for _ in range(20):
    sim.run(0.05)
    px = sim.nonbg()
    if px > best[0]:
        best = (px, bytes(sim.m.memory[0x8000:0x8000 + 6144]))
sim.m.set_memory_block(0x8000, best[1])
save_png(sim, "preview-%s.png" % MODE)

check("saida completa a caverna 1 e avanca p/ 2",
      complete_current(sim) and sim.var("_cavern") == 2
      and sim.var("_completed") == 1 and sim.var("_items_left") == 5,
      "cav=%d completas=%d" % (sim.var("_cavern"),
      sim.var("_completed")))

# caverna 2: piso desmoronavel em (16,9)
teleport(sim, 16 * 8, 24 + 9 * 8 - 14, 2.8)
check("piso desmorona sob os pes", sim.var("_crumble_gone") >= 1,
      "desmoronados=%d" % sim.var("_crumble_gone"))
check("completa a caverna 2", complete_current(sim)
      and sim.var("_cavern") == 3, "cav=%d" % sim.var("_cavern"))

# caverna 3: esteira no chao x=12..19
push0 = sim.var("_conveyor_pushes")
teleport(sim, 14 * 8, 130, 0.1)
sim.poke("_invuln", 500)
sim.run(1.0)
check("esteira empurra Willy", sim.var("_conveyor_pushes") > push0,
      "empurroes=%d x=%d" % (sim.var("_conveyor_pushes"),
      sim.var("_willy_x")))
check("completa a caverna 3", complete_current(sim)
      and sim.var("_cavern") == 4, "cav=%d" % sim.var("_cavern"))

# caverna 4: plataforma movel horizontal
mx, my = sim.var("_dbg_mover_x"), sim.var("_dbg_mover_y")
teleport(sim, mx + 8, my - 14, 0.1)
sim.poke("_invuln", 500)
x_before = sim.var("_willy_x")
sim.run(1.2)
check("plataforma movel carrega Willy",
      sim.var("_on_mover") == 1
      and abs(sim.var("_willy_x") - x_before) >= 5,
      "on_mover=%d x %d -> %d" % (sim.var("_on_mover"), x_before,
      sim.var("_willy_x")))

# cavernas 4..20 pela saida
ok_all = True
for cav in range(4, 21):
    if sim.var("_cavern") != cav:
        ok_all = False
        break
    if sim.nonbg(24, 152) < 300:
        ok_all = False
        break
    if not complete_current(sim):
        ok_all = False
        break
check("todas as 20 cavernas carregam e completam", ok_all
      and sim.var("_completed") == 20,
      "cav=%d completas=%d" % (sim.var("_cavern"),
      sim.var("_completed")))
check("vitoria apos a caverna 20",
      wait_for(sim, lambda s: s.var("_game_state") == 5, 6),
      "estado=%d pontos=%d" % (sim.var("_game_state"),
      sim.var("_score")))
check("sem violacao de direcao do AY no jogo",
      sim.direction_violations == 0, str(sim.direction_violations))
check("reg7 reescrito nas varreduras", sim.reg7_writes > 100,
      str(sim.reg7_writes))

# ---------- cenario 2: mortes e fim de jogo
sim2 = Sim()
sim2.run(4)
press_until(sim2, 5, 0x02, lambda s: s.var("_game_state") == 1)
sim2.run(0.5)
sim2.poke("_invuln", 0)
for _ in range(40):
    if sim2.var("_game_state") == 2:
        break
    ex, ey = sim2.var("_dbg_enemy_x"), sim2.var("_dbg_enemy_y")
    poke_hold(sim2, {"_invuln": 0, "_willy_x": ex, "_willy_y": ey,
                     "_willy_fy": ey << 4}, 0.15)
check("guardiao mata no contato", sim2.var("_game_state") == 2
      and sim2.var("_deaths") == 1,
      "estado=%d mortes=%d" % (sim2.var("_game_state"),
      sim2.var("_deaths")))
check("renasce na mesma caverna com vida a menos",
      wait_for(sim2, lambda s: s.var("_game_state") == 1, 6)
      and sim2.var("_lives") == 2 and sim2.var("_cavern") == 1,
      "vidas=%d cav=%d" % (sim2.var("_lives"), sim2.var("_cavern")))

# queda alta: coluna 30 livre ate o chao
wait_drawn(sim2)
sim2.poke("_invuln", 0)
teleport(sim2, 30 * 8, 30, 0.05)
sim2.poke("_invuln", 0)
check("queda alta mata",
      wait_for(sim2, lambda s: s.var("_game_state") == 2, 4,
               hold={"_invuln": 0}),
      "estado=%d mortes=%d" % (sim2.var("_game_state"),
      sim2.var("_deaths")))
wait_for(sim2, lambda s: s.var("_game_state") == 1, 6)

# ar acabando
wait_drawn(sim2)
sim2.poke("_air", 1)
check("ar acabando mata",
      wait_for(sim2, lambda s: s.var("_game_state") == 2, 4,
               hold={"_invuln": 0}),
      "estado=%d ar=%d" % (sim2.var("_game_state"), sim2.var("_air")))
wait_for(sim2, lambda s: s.var("_game_state") == 1, 6)
wait_drawn(sim2)

# ultima vida
wait_drawn(sim2)
sim2.poke("_lives", 1)
sim2.poke("_score", 700)
sim2.poke("_invuln", 0)
for _ in range(40):
    if sim2.var("_game_state") in (2, 4):
        break
    ex, ey = sim2.var("_dbg_enemy_x"), sim2.var("_dbg_enemy_y")
    poke_hold(sim2, {"_invuln": 0, "_willy_x": ex, "_willy_y": ey,
                     "_willy_fy": ey << 4}, 0.15)
check("ultima vida: fim de jogo",
      wait_for(sim2, lambda s: s.var("_game_state") == 4, 6),
      "estado=%d vidas=%d" % (sim2.var("_game_state"),
      sim2.var("_lives")))
sim2.run(1)
check("painel de fim de jogo desenhado", sim2.nonbg(56, 128) > 200,
      str(sim2.nonbg(56, 128)))
press_until(sim2, 5, 0x02, lambda s: s.var("_game_state") == 0)
sim2.run(2)
check("fogo volta ao titulo", sim2.nonbg() > 1500
      and sim2.var("_game_state") == 0,
      "pixels=%d estado=%d" % (sim2.nonbg(), sim2.var("_game_state")))

# ---------- cenario 3: joystick
sim3 = Sim()
sim3.run(4)
press_until(sim3, 1, 0x20, lambda s: s.var("_game_state") == 1)
wait_drawn(sim3)
check("fogo comeca no modo joystick",
      sim3.var("_control_joystick_mode") == 1
      and sim3.var("_game_state") == 1)
x0, y0 = sim3.var("_willy_x"), sim3.var("_willy_y")
sim3.hold(1, 0x10, 0.6)             # joystick direita
check("joystick direita anda", sim3.var("_willy_x") >= x0 + 10,
      "x %d -> %d" % (x0, sim3.var("_willy_x")))
teleport(sim3, 16, 130, 0.2)
sim3.poke("_invuln", 5000)
y0 = sim3.var("_willy_y")
miny = [y0]
sim3.pressed[1] = 0x20
sim3.run(1.2, sample=lambda s: miny.__setitem__(
    0, min(miny[0], s.var("_willy_y"))))
sim3.pressed[1] = 0
check("fogo do joystick pula", miny[0] <= y0 - 12,
      "y %d -> min %d" % (y0, miny[0]))
check("nao travou (halted=False)", not sim3.m.halted)

ok = all(checks)
print("SMOKE TEST %s:" % MODE.upper(), "OK" if ok else "FALHOU",
      "(%d/%d verificacoes)" % (sum(checks), len(checks)))
sys.exit(0 if ok else 1)
