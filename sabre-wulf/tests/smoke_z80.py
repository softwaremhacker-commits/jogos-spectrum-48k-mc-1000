#!/usr/bin/env python3
"""Smoke test do Sabre Wulf MC-1000 num emulador Z80 generico,
configurado para 48 KB / PL48 (RAM $0000-$BFFF, VRAM em $8000,
pilha abaixo da janela de video).

Uso: smoke_z80.py <binario-sem-extensao> <cg6|rg6>
Ex.: smoke_z80.py sabre-wulf-cg6 cg6   (gera preview-cg6.png e
     preview-title-cg6.png na pasta atual)

Nao usa a BIOS do MC-1000: carrega o binario gaming em 0x0100,
entra em 0x0200, simula AY-3-8910 (com a direcao do reg7 imposta,
comecando errada de proposito), porta 0x80 e IRQ de 368 Hz, e le
variaveis do jogo pelos enderecos do .map do build (-m). Confere
que o binario passa de 16 KB (exige PL48) e termina abaixo da
VRAM em $8000.

Matriz simulada (bits ativos em 0):
  Y1 (0xFD): A=01 I/joy-cima=02 Q/joy-baixo=04 Y/joy-esq=08
             1/joy-dir=10 9/fogo=20
  Y0 (0xFE): P=04   Y5 (0xDF): M=02   Y7 (0x7F): O=02
  Y4 (0xEF): espaco=08

Cenarios (maquina fresca nos 2 e 3):
  1. titulo -> M comeca (teclado): labirinto de 256 telas todo
     alcancavel, anda nos 4 rumos (O/P/Q/A), espada mata bicho,
     atravessa uma passagem para a tela vizinha, flor aplica
     efeito, pedaco do amuleto e recolhido, com 4 pedacos entra
     na caverna, vence a selva e comeca outra (nivel 2).
  2. fogo do joystick comeca: direita, baixo, cima e espada.
  3. contato com bicho mata, renasce; com 1 vida, morre de vez,
     tela de fim e fogo volta ao titulo.
"""
import os
import re
import sys
import z80

BIN = sys.argv[1] if len(sys.argv) > 1 else "sabre-wulf-cg6"
MODE = sys.argv[2] if len(sys.argv) > 2 else "cg6"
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
for name in ("_score", "_lives", "_level", "_amulet", "_explored",
             "_cur_screen", "_player_x", "_player_y", "_pl_fx",
             "_pl_fy", "_enemies_alive", "_kills", "_swings",
             "_game_state", "_effect", "_invuln",
             "_control_joystick_mode", "_dbg_enemy_x",
             "_dbg_enemy_y", "_dbg_enemy_type", "_dbg_reachable",
             "_dbg_exit_screen", "_dbg_flower_screen",
             "_dbg_piece0_screen", "_dbg_exits", "_dbg_flower_x",
             "_dbg_flower_y", "_dbg_flower_type", "_screen_dirty"):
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
        self.m.sp = 0x7FFF          # 48 KB/PL48, abaixo da VRAM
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
        return sum(1 for y in range(y0, y1) for x in range(SCR_W)
                   if self.pixel(x, y) != 0)


PALETTE = ([(0, 0, 0), (255, 255, 255)] if RG6 else
           [(0, 170, 0), (255, 230, 0), (0, 0, 200), (240, 30, 30)])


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


def hold_invuln(sim, line, mask, sec):
    sim.pressed[line] = mask
    sim.run(sec, sample=lambda s: s.poke("_invuln", 500))
    sim.pressed[line] = 0


def warp(sim, screen):
    sim.poke("_screen_dirty", screen + 1)
    sim.run(1.8)   # carga da tela (desenho do cenario)


# ---------- cenario 1: titulo, teclado, selva, amuleto, caverna
sim = Sim()
size = os.path.getsize(BIN)
check("binario exige PL48 (>16 KB) e cabe abaixo da VRAM",
      size > 16384 and 0x0100 + size < 0x8000, "%d bytes" % size)
sim.run(3.5)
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
check("tela de titulo desenhada", sim.nonbg() > 1500,
      str(sim.nonbg()))
save_png(sim, "preview-title-%s.png" % MODE)

press_until(sim, 5, 0x02, lambda s: s.var("_game_state") == 1)
sim.run(1.2)
check("M comeca no modo teclado, selva 1, 4 vidas",
      sim.var("_control_joystick_mode") == 0
      and sim.var("_game_state") == 1 and sim.var("_level") == 1
      and sim.var("_lives") == 4 and sim.var("_amulet") == 0,
      "estado=%d nivel=%d vidas=%d" % (sim.var("_game_state"),
      sim.var("_level"), sim.var("_lives")))
check("selva de 256 telas, todas alcancaveis",
      sim.var("_dbg_reachable") == 256,
      "alcancaveis=%d" % sim.var("_dbg_reachable"))
check("tela da selva desenhada com bichos",
      sim.nonbg(16, 192) > 800 and sim.var("_enemies_alive") >= 1,
      "pixels=%d bichos=%d" % (sim.nonbg(16, 192),
      sim.var("_enemies_alive")))

x0, y0 = sim.var("_player_x"), sim.var("_player_y")
hold_invuln(sim, 0, 0x04, 0.5)      # P direita
check("P anda p/ direita", sim.var("_player_x") >= x0 + 8,
      "x %d -> %d" % (x0, sim.var("_player_x")))
peak = sim.var("_player_x")
hold_invuln(sim, 7, 0x02, 0.5)      # O esquerda
check("O anda p/ esquerda", sim.var("_player_x") <= peak - 8,
      "x -> %d" % sim.var("_player_x"))
hold_invuln(sim, 1, 0x04, 0.8)      # Q sobe (modo teclado)
check("Q sobe sem cancelar", sim.var("_player_y") <= y0 - 8,
      "y %d -> %d" % (y0, sim.var("_player_y")))
low = sim.var("_player_y")
hold_invuln(sim, 1, 0x01, 0.8)      # A desce
check("A desce", sim.var("_player_y") >= low + 8,
      "y -> %d" % sim.var("_player_y"))

# espada mata bicho vulneravel encostando pelo lado
for _ in range(40):
    if sim.var("_kills") >= 1:
        break
    ex, ey, et = (sim.var("_dbg_enemy_x"), sim.var("_dbg_enemy_y"),
                  sim.var("_dbg_enemy_type"))
    if ex < 0 or et == 3:
        # hipopotamo nao morre: espera outro bicho virar o 1o ativo
        poke_hold(sim, {"_invuln": 500}, 0.3)
        if et == 3:
            warp(sim, sim.var("_cur_screen"))
        continue
    poke_hold(sim, {"_invuln": 500,
                    "_pl_fx": max(10, ex - 12) << 4,
                    "_pl_fy": max(28, ey - 2) << 4}, 0.08)
    sim.hold(0, 0x04, 0.05)         # encara p/ direita
    poke_hold(sim, {"_invuln": 500,
                    "_pl_fx": max(10, ex - 12) << 4,
                    "_pl_fy": max(28, ey - 2) << 4}, 0.05)
    sim.press(5, 0x02, 0.12)        # M espada
check("espada mata bicho e pontua", sim.var("_kills") >= 1
      and sim.var("_swings") >= 1 and sim.var("_score") >= 100,
      "abates=%d golpes=%d pontos=%d" % (sim.var("_kills"),
      sim.var("_swings"), sim.var("_score")))

# atravessa uma passagem para a tela vizinha
scr0 = sim.var("_cur_screen")
exits = sim.var("_dbg_exits")
expl0 = sim.var("_explored")
if exits & 2:                       # leste
    poke_hold(sim, {"_invuln": 500, "_pl_fx": 108 << 4,
                    "_pl_fy": 100 << 4}, 0.1)
    sim.hold(0, 0x04, 0.8)
    delta = 1
elif exits & 8:                     # oeste
    poke_hold(sim, {"_invuln": 500, "_pl_fx": 12 << 4,
                    "_pl_fy": 100 << 4}, 0.1)
    sim.hold(7, 0x02, 0.8)
    delta = -1
elif exits & 1:                     # norte
    poke_hold(sim, {"_invuln": 500, "_pl_fx": 60 << 4,
                    "_pl_fy": 30 << 4}, 0.1)
    sim.hold(1, 0x04, 0.8)
    delta = -16
else:                               # sul
    poke_hold(sim, {"_invuln": 500, "_pl_fx": 60 << 4,
                    "_pl_fy": 168 << 4}, 0.1)
    sim.hold(1, 0x01, 0.8)
    delta = 16
check("passagem leva a tela vizinha da grade",
      sim.var("_cur_screen") == scr0 + delta
      and sim.var("_explored") >= expl0,
      "tela %d -> %d exploradas=%d" % (scr0, sim.var("_cur_screen"),
      sim.var("_explored")))

# previa: melhor quadro de 1 s (evita capturar no meio do desenho)
best = (0, None)
for _ in range(20):
    poke_hold(sim, {"_invuln": 500}, 0.05)
    score_px = sim.nonbg(0, 16) * 4 + sim.nonbg()
    if score_px > best[0]:
        best = (score_px, bytes(sim.m.memory[0x8000:0x8000 + 6144]))
sim.m.set_memory_block(0x8000, best[1])
save_png(sim, "preview-%s.png" % MODE)

# flor aplica efeito
warp(sim, sim.var("_dbg_flower_screen"))
check("tela com flor localizada", sim.var("_dbg_flower_type") >= 0,
      "tipo=%d" % sim.var("_dbg_flower_type"))
fx, fy = sim.var("_dbg_flower_x"), sim.var("_dbg_flower_y")
sim.poke("_effect", 0)
poke_hold(sim, {"_invuln": 500,
                "_pl_fx": fx << 4, "_pl_fy": fy << 4}, 0.6)
check("flor aplica efeito temporario", sim.var("_effect") >= 1,
      "efeito=%d" % sim.var("_effect"))

# pedaco do amuleto
warp(sim, sim.var("_dbg_piece0_screen"))
sim.poke("_effect", 0)
poke_hold(sim, {"_invuln": 500,
                "_pl_fx": 60 << 4, "_pl_fy": 58 << 4}, 0.6)
check("recolhe pedaco do amuleto", sim.var("_amulet") >= 1,
      "pedacos=%d pontos=%d" % (sim.var("_amulet"),
      sim.var("_score")))

# com o amuleto completo, entra na caverna e vence a selva
sim.poke("_amulet", 4)
warp(sim, sim.var("_dbg_exit_screen"))
sim.poke("_effect", 0)
poke_hold(sim, {"_invuln": 500,
                "_pl_fx": 60 << 4, "_pl_fy": 34 << 4}, 0.6)
check("amuleto completo entra na caverna e vence",
      sim.var("_game_state") == 6,
      "estado=%d pontos=%d" % (sim.var("_game_state"),
      sim.var("_score")))
sim.run(0.5)
press_until(sim, 5, 0x02, lambda s: s.var("_game_state") == 1)
sim.run(1.2)
check("selva seguinte comeca (nivel 2, amuleto zerado)",
      sim.var("_level") == 2 and sim.var("_amulet") == 0
      and sim.var("_dbg_reachable") == 256,
      "nivel=%d alcancaveis=%d" % (sim.var("_level"),
      sim.var("_dbg_reachable")))
check("sem violacao de direcao do AY no jogo",
      sim.direction_violations == 0, str(sim.direction_violations))
check("reg7 reescrito nas varreduras", sim.reg7_writes > 100,
      str(sim.reg7_writes))

# ---------- cenario 2: fogo do joystick comeca
sim2 = Sim()
sim2.run(2)
press_until(sim2, 1, 0x20, lambda s: s.var("_game_state") == 1)
sim2.run(0.5)
check("fogo comeca no modo joystick",
      sim2.var("_control_joystick_mode") == 1
      and sim2.var("_game_state") == 1)
x0, y0 = sim2.var("_player_x"), sim2.var("_player_y")
sim2.hold(1, 0x10, 0.5)             # joystick direita
check("joystick direita anda", sim2.var("_player_x") >= x0 + 8,
      "x %d -> %d" % (x0, sim2.var("_player_x")))
sim2.hold(1, 0x04, 0.5)             # joystick baixo (ponto do Q)
check("joystick baixo desce", sim2.var("_player_y") >= y0 + 8,
      "y %d -> %d" % (y0, sim2.var("_player_y")))
low = sim2.var("_player_y")
sim2.hold(1, 0x02, 0.5)             # joystick cima
check("joystick cima sobe", sim2.var("_player_y") <= low - 8,
      "y -> %d" % sim2.var("_player_y"))
sim2.press(1, 0x20, 0.15)           # fogo = espada
check("fogo do joystick golpeia com a espada",
      sim2.var("_swings") >= 1, "golpes=%d" % sim2.var("_swings"))
check("nao travou (halted=False)", not sim2.m.halted)

# ---------- cenario 3: morte, renascimento, fim de jogo
sim3 = Sim()
sim3.run(2)
press_until(sim3, 5, 0x02, lambda s: s.var("_game_state") == 1)
sim3.run(0.5)
sim3.poke("_lives", 2)


def die(sim):
    for _ in range(50):
        if sim.var("_game_state") in (4, 5):
            return True
        ex, ey = sim.var("_dbg_enemy_x"), sim.var("_dbg_enemy_y")
        if ex < 0:
            sim.run(0.2)
            continue
        poke_hold(sim, {"_invuln": 0, "_effect": 0,
                        "_pl_fx": ex << 4, "_pl_fy": ey << 4}, 0.15)
    return sim.var("_game_state") in (4, 5)


check("contato com bicho mata", die(sim3),
      "estado=%d" % sim3.var("_game_state"))
check("renasce com uma vida a menos",
      wait_for(sim3, lambda s: s.var("_game_state") == 1, 6)
      and sim3.var("_lives") == 1,
      "vidas=%d estado=%d" % (sim3.var("_lives"),
      sim3.var("_game_state")))
sim3.poke("_score", 700)
check("ultima vida: fim de jogo",
      die(sim3)
      and wait_for(sim3, lambda s: s.var("_game_state") == 5, 6),
      "estado=%d vidas=%d" % (sim3.var("_game_state"),
      sim3.var("_lives")))
sim3.run(1)
check("painel de fim de jogo desenhado", sim3.nonbg(48, 132) > 300,
      str(sim3.nonbg(48, 132)))
press_until(sim3, 5, 0x02, lambda s: s.var("_game_state") == 0)
sim3.run(2)
check("fogo volta ao titulo", sim3.nonbg() > 1500
      and sim3.var("_game_state") == 0,
      "pixels=%d estado=%d" % (sim3.nonbg(), sim3.var("_game_state")))

ok = all(checks)
print("SMOKE TEST %s:" % MODE.upper(), "OK" if ok else "FALHOU",
      "(%d/%d verificacoes)" % (sum(checks), len(checks)))
sys.exit(0 if ok else 1)
