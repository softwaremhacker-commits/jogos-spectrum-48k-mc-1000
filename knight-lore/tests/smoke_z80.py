#!/usr/bin/env python3
"""Smoke test do Knight Lore MC-1000 num emulador Z80 generico
configurado como PL48 (48 KB de RAM $0000-$BFFF, pilha no topo,
buffer da sala em $A000, VRAM RG6 em $8000).

Uso: smoke_z80.py [binario-sem-extensao]   (padrao knightlore-rg6)
Gera preview-title-rg6.png, preview-rg6.png e
preview-cauldron-rg6.png na pasta atual.

Nao usa BIOS: carrega o binario gaming em $0100, entra em $0200,
simula AY-3-8910 (direcao do reg7 imposta, comecando errada de
proposito), porta $80 e IRQ de 368 Hz, e le variaveis do .map.

Matriz simulada (bits ativos em 0):
  Y1 (0xFD): A=01 I/joy-cima=02 Q/joy-baixo=04 Y/joy-esq=08
             1/joy-dir=10 9/fogo=20
  Y0 (0xFE): P=04   Y5 (0xDF): M=02   Y7 (0x7F): O=02
  Y4 (0xEF): espaco=08

Cenarios (maquina fresca nos 2 e 3):
  1. titulo -> M comeca (teclado): anda nas 4 direcoes
     isometricas, pula e pousa, empurra bloco, sobe no bloco,
     troca de sala pela porta, inimigo mata e renasce, pega
     objeto, entrega no caldeirao, vira lobo a noite e volta
     ao amanhecer, 14o objeto vence e volta ao titulo.
  2. fogo do joystick comeca: direita, cima e fogo pula.
  3. ultimo dia acaba: fim de jogo e volta ao titulo.
"""
import os
import re
import sys
import z80

BIN = sys.argv[1] if len(sys.argv) > 1 else "knightlore-rg6"
SCR_W = 256
VIDEO_PORT = 0x9E
START_ROOM = 27
CAULDRON_ROOM = 19

symbols = {}
try:
    for line in open(BIN + ".map"):
        mm = re.match(r"(_\w+)\s+=\s+\$([0-9A-Fa-f]+)", line)
        if mm:
            symbols[mm.group(1)] = int(mm.group(2), 16)
except OSError:
    pass
for name in ("_score", "_lives", "_delivered", "_carrying",
             "_days_left", "_room_id", "_room_dirty", "_px", "_py",
             "_pz", "_game_state", "_cycle_t", "_is_wolf", "_invuln",
             "_jumps", "_pushes", "_transitions", "_deaths",
             "_control_joystick_mode", "_dbg_enemy_x", "_dbg_enemy_y",
             "_dbg_block_tx", "_dbg_block_ty", "__BSS_END_head"):
    if name not in symbols:
        print("SMOKE TEST: FALHOU (sem simbolo", name,
              "no .map; rode ./build.sh)")
        sys.exit(1)


class Sim:
    """PL48: RAM contigua $0000-$BFFF (VRAM $8000-$97FF por cima)."""

    def __init__(self):
        self.m = z80.Z80Machine()
        self.m.set_memory_block(0x0100, open(BIN, "rb").read())
        self.m.set_memory_block(0x0038,
                                bytes([0xC3, 0x3B, 0x00, 0xED, 0x4D]))
        self.m.pc = 0x0200
        self.m.sp = 0xBFFF          # topo dos 48 KB da PL48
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
        b = self.m.memory[0x8000 + y * 32 + x // 8]
        return (b >> (7 - (x & 7))) & 1

    def nonbg(self, y0=0, y1=192):
        return sum(1 for y in range(y0, y1) for x in range(SCR_W)
                   if self.pixel(x, y))


def save_png(sim, path):
    from PIL import Image
    img = Image.new("RGB", (SCR_W, 192))
    img.putdata([(255, 255, 255) if sim.pixel(x, y) else (0, 0, 0)
                 for y in range(192) for x in range(SCR_W)])
    img = img.resize((768, 576), Image.NEAREST)
    img.save(path)
    print(path, "atualizado")


def capture_best(sim, path, y0=0, y1=192, sec=1.2):
    best = (0, None)
    for _ in range(int(sec * 20)):
        sim.run(0.05)
        score_px = sim.nonbg(y0, y1)
        if score_px > best[0]:
            best = (score_px,
                    bytes(sim.m.memory[0x8000:0x8000 + 6144]))
    sim.m.set_memory_block(0x8000, best[1])
    save_png(sim, path)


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


# ---------- cenario 1: castelo completo
sim = Sim()
sim.run(2.5)
check("video RG6 (porta 0x80=0x9E)", sim.video_mode == VIDEO_PORT,
      hex(sim.video_mode or 0))
check("binario > 16 KB e BSS alem de $4000 (exige PL48)",
      os.path.getsize(BIN + ".bin") > 16384
      and symbols["__BSS_END_head"] > 0x4000,
      "%d bytes, BSS ate $%04X" % (os.path.getsize(BIN + ".bin"),
                                    symbols["__BSS_END_head"]))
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
check("tela de titulo desenhada", sim.nonbg() > 2500, str(sim.nonbg()))
save_png(sim, "preview-title-rg6.png")

press_until(sim, 5, 0x02, lambda s: s.var("_game_state") == 1)
sim.run(0.5)
check("M comeca no teclado, sala inicial, 5 vidas, 40 dias",
      sim.var("_control_joystick_mode") == 0
      and sim.var("_game_state") == 1
      and sim.var("_room_id") == START_ROOM
      and sim.var("_lives") == 5 and sim.var("_days_left") == 40
      and sim.var("_delivered") == 0 and sim.var("_is_wolf") == 0,
      "sala=%d vidas=%d dias=%d" % (sim.var("_room_id"),
      sim.var("_lives"), sim.var("_days_left")))
wait_for(sim, lambda s: s.var("_room_dirty") == 0, 6)
sim.run(0.5)
check("sala isometrica desenhada", sim.nonbg(12, 172) > 2500,
      str(sim.nonbg(12, 172)))
check("buffer da sala na RAM da PL48 ($A000) em uso",
      sum(1 for b in mem[0xA000:0xA000 + 5120] if b) > 200,
      str(sum(1 for b in mem[0xA000:0xA000 + 5120] if b)))

# previa da sala inicial com o jogador no centro
poke_hold(sim, {"_invuln": 500, "_px": 40, "_py": 96, "_pz": 0}, 0.3)
capture_best(sim, "preview-rg6.png", 12, 172)

x0, y0 = sim.var("_px"), sim.var("_py")
sim.hold(0, 0x04, 0.9)              # P sudeste (+x)
check("P anda p/ sudeste", sim.var("_px") >= x0 + 8,
      "px %d -> %d" % (x0, sim.var("_px")))
peak = sim.var("_px")
sim.hold(7, 0x02, 0.9)              # O noroeste (-x)
check("O anda p/ noroeste", sim.var("_px") <= peak - 8,
      "px -> %d" % sim.var("_px"))
sim.hold(1, 0x04, 0.9)              # Q nordeste (-y)
check("Q anda p/ nordeste", sim.var("_py") <= y0 - 8,
      "py %d -> %d" % (y0, sim.var("_py")))
low = sim.var("_py")
sim.hold(1, 0x01, 1.0)              # A sudoeste (+y)
check("A anda p/ sudoeste", sim.var("_py") >= low + 8,
      "py -> %d" % sim.var("_py"))

# pulo
poke_hold(sim, {"_invuln": 500, "_px": 64, "_py": 104, "_pz": 0}, 0.2)
peak_z = [0]
sim.pressed[5] = 0x02               # M pula
sim.run(0.5, sample=lambda s: peak_z.__setitem__(
    0, max(peak_z[0], s.var("_pz"))))
sim.pressed[5] = 0
check("M pula acima de um bloco", peak_z[0] >= 13 and
      sim.var("_jumps") >= 1, "pz max=%d" % peak_z[0])
check("pousa de volta no chao",
      wait_for(sim, lambda s: s.var("_pz") == 0, 3))

# empurrar bloco: sala inicial tem empurravel em (4,3)
poke_hold(sim, {"_invuln": 500, "_px": 52, "_py": 56, "_pz": 0}, 0.2)
sim.hold(0, 0x04, 1.4)              # P empurra p/ sudeste
check("empurra o bloco", sim.var("_pushes") >= 1
      and sim.var("_dbg_block_tx") >= 5,
      "pushes=%d bloco=(%d,%d)" % (sim.var("_pushes"),
      sim.var("_dbg_block_tx"), sim.var("_dbg_block_ty")))

# subir no bloco pulando sobre ele
btx, bty = sim.var("_dbg_block_tx"), sim.var("_dbg_block_ty")
poke_hold(sim, {"_invuln": 500, "_px": btx * 16 - 12,
                "_py": bty * 16 + 8, "_pz": 0}, 0.2)
sim.pressed[0] = 0x04               # P
sim.pressed[5] = 0x02               # M
seen_top = wait_for(sim, lambda s: s.var("_pz") == 12, 5)
sim.pressed[0] = 0
sim.pressed[5] = 0
check("pula e fica sobre o bloco (pz=12)", seen_top,
      "pz=%d px=%d" % (sim.var("_pz"), sim.var("_px")))

# porta leste: sala vizinha com inimigo
poke_hold(sim, {"_invuln": 500, "_px": 108, "_py": 64, "_pz": 0}, 0.2)
sim.hold(0, 0x04, 1.2)
check("porta leste troca de sala",
      sim.var("_room_id") == START_ROOM + 1
      and sim.var("_transitions") >= 1,
      "sala=%d transicoes=%d" % (sim.var("_room_id"),
      sim.var("_transitions")))
check("inimigo presente na sala vizinha",
      wait_for(sim, lambda s: s.var("_dbg_enemy_x") >= 0, 4,
               hold={"_invuln": 500}),
      "inimigo=(%d,%d)" % (sim.var("_dbg_enemy_x"),
      sim.var("_dbg_enemy_y")))

# contato com inimigo mata e renasce
for _ in range(40):
    if sim.var("_game_state") == 4:
        break
    ex, ey = sim.var("_dbg_enemy_x"), sim.var("_dbg_enemy_y")
    if ex < 0:
        sim.run(0.2)
        continue
    poke_hold(sim, {"_invuln": 0, "_px": ex, "_py": ey, "_pz": 0},
              0.15)
check("contato com inimigo mata", sim.var("_game_state") == 4
      and sim.var("_deaths") >= 1, "estado=%d" % sim.var("_game_state"))
check("renasce com uma vida a menos",
      wait_for(sim, lambda s: s.var("_game_state") == 1, 6)
      and sim.var("_lives") == 4,
      "vidas=%d" % sim.var("_lives"))

# pegar objeto (calice na sala 0, tile 5,1) e entregar no caldeirao
sim.poke("_room_id", 0)
sim.poke("_room_dirty", 1)
sim.poke("_carrying", -1)
check("pega o objeto encostando",
      wait_for(sim, lambda s: s.var("_carrying") == 0, 8,
               hold={"_invuln": 500, "_px": 88, "_py": 24, "_pz": 0}),
      "carrying=%d" % sim.var("_carrying"))
sim.poke("_room_id", CAULDRON_ROOM)
sim.poke("_room_dirty", 1)
check("entrega no caldeirao e pontua",
      wait_for(sim, lambda s: s.var("_delivered") == 1, 8,
               hold={"_invuln": 500, "_px": 40, "_py": 64, "_pz": 0})
      and sim.var("_carrying") == -1
      and sim.var("_score") >= 250,
      "entregues=%d pontos=%d" % (sim.var("_delivered"),
      sim.var("_score")))

# noite: vira lobo; amanhecer: volta e perde um dia
sim.poke("_cycle_t", 1340)
check("a noite vira lobo",
      wait_for(sim, lambda s: s.var("_is_wolf") == 1, 4,
               hold={"_invuln": 500}))
sim.run(3.0)                        # fim da transformacao
poke_hold(sim, {"_invuln": 500, "_px": 32, "_py": 104, "_pz": 0}, 0.3)
x0 = sim.var("_px")
sim.hold(0, 0x04, 0.8)
check("lobo anda", sim.var("_px") != x0,
      "px %d -> %d" % (x0, sim.var("_px")))
sim.poke("_cycle_t", 2690)
check("amanhece: volta a ser homem e perde um dia",
      wait_for(sim, lambda s: s.var("_is_wolf") == 0, 4,
               hold={"_invuln": 500})
      and sim.var("_days_left") == 39,
      "dias=%d" % sim.var("_days_left"))

# 14o objeto: vitoria
sim.poke("_delivered", 13)
sim.poke("_carrying", 1)
sim.poke("_room_id", CAULDRON_ROOM)
sim.poke("_room_dirty", 1)
check("14 objetos: vitoria",
      wait_for(sim, lambda s: s.var("_game_state") == 6, 8,
               hold={"_invuln": 500, "_px": 40, "_py": 64, "_pz": 0})
      and sim.var("_delivered") == 14,
      "estado=%d pontos=%d" % (sim.var("_game_state"),
      sim.var("_score")))
sim.run(1.0)
check("tela de vitoria desenhada", sim.nonbg(52, 136) > 400,
      str(sim.nonbg(52, 136)))
press_until(sim, 5, 0x02, lambda s: s.var("_game_state") == 0)
sim.run(2.0)
check("fogo volta ao titulo", sim.nonbg() > 2500
      and sim.var("_game_state") == 0, "pixels=%d" % sim.nonbg())
check("sem violacao de direcao do AY no jogo",
      sim.direction_violations == 0, str(sim.direction_violations))
check("reg7 reescrito nas varreduras", sim.reg7_writes > 100,
      str(sim.reg7_writes))

# ---------- previa do caldeirao: porta norte da sala inicial
sim4 = Sim()
sim4.run(2.5)
press_until(sim4, 5, 0x02, lambda s: s.var("_game_state") == 1)
wait_for(sim4, lambda s: s.var("_room_dirty") == 0, 6)
sim4.hold(1, 0x04, 6.0)             # Q nordeste ate a porta norte
check("porta norte leva a sala do caldeirao",
      sim4.var("_room_id") == CAULDRON_ROOM,
      "sala=%d" % sim4.var("_room_id"))
wait_for(sim4, lambda s: s.var("_room_dirty") == 0, 6)
poke_hold(sim4, {"_invuln": 500, "_px": 88, "_py": 104, "_pz": 0}, 0.5)
capture_best(sim4, "preview-cauldron-rg6.png", 40, 140)
check("mago e caldeirao desenhados", sim4.nonbg(50, 130) > 1200,
      str(sim4.nonbg(50, 130)))

# ---------- cenario 2: fogo do joystick comeca
sim2 = Sim()
sim2.run(2.5)
press_until(sim2, 1, 0x20, lambda s: s.var("_game_state") == 1)
sim2.run(0.5)
check("fogo comeca no modo joystick",
      sim2.var("_control_joystick_mode") == 1
      and sim2.var("_game_state") == 1)
wait_for(sim2, lambda s: s.var("_room_dirty") == 0, 6)
sim2.run(0.5)
x0, y0 = sim2.var("_px"), sim2.var("_py")
sim2.hold(1, 0x10, 0.6)             # joystick direita = sudeste
check("joystick direita anda", sim2.var("_px") >= x0 + 6,
      "px %d -> %d" % (x0, sim2.var("_px")))
sim2.hold(1, 0x02, 0.6)             # joystick cima = nordeste
check("joystick cima anda", sim2.var("_py") <= y0 - 6,
      "py %d -> %d" % (y0, sim2.var("_py")))
peak_z = [0]
sim2.pressed[1] = 0x20              # fogo pula
sim2.run(0.5, sample=lambda s: peak_z.__setitem__(
    0, max(peak_z[0], s.var("_pz"))))
sim2.pressed[1] = 0
check("fogo do joystick pula", peak_z[0] >= 13,
      "pz max=%d" % peak_z[0])
check("nao travou (halted=False)", not sim2.m.halted)

# ---------- cenario 3: fim dos 40 dias
sim3 = Sim()
sim3.run(2.5)
press_until(sim3, 5, 0x02, lambda s: s.var("_game_state") == 1)
sim3.run(0.5)
sim3.poke("_days_left", 1)
sim3.poke("_cycle_t", 2690)
check("ultimo dia acaba: fim de jogo",
      wait_for(sim3, lambda s: s.var("_game_state") == 5, 5,
               hold={"_invuln": 500}),
      "estado=%d dias=%d" % (sim3.var("_game_state"),
      sim3.var("_days_left")))
sim3.run(1.0)
check("painel de fim de jogo desenhado", sim3.nonbg(52, 136) > 300,
      str(sim3.nonbg(52, 136)))
press_until(sim3, 5, 0x02, lambda s: s.var("_game_state") == 0)
sim3.run(2.0)
check("fogo volta ao titulo (fim de jogo)",
      sim3.var("_game_state") == 0 and sim3.nonbg() > 2500,
      "pixels=%d" % sim3.nonbg())

ok = all(checks)
print("SMOKE TEST RG6/PL48:", "OK" if ok else "FALHOU",
      "(%d/%d verificacoes)" % (sum(checks), len(checks)))
sys.exit(0 if ok else 1)
